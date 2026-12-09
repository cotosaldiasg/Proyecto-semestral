#include <ESP_I2S.h>
#include "esp_dsp.h"
I2SClass i2s;

const int N = 1024;
const float FS = 16000.0f;

//  Filtro FIR (Hann, M = 50) 
const int M = 50, L = M + 1;
const float FC = 1500.0f;
float h[L], fir_buf[L] = {0};
int fir_head = 0;

// Filtro IIR (Butterworth, N = 6, 3 biquads)
const int NSEC = 3;
const float SOS[NSEC][6] = {
  {0.04027810f, 0.08059728f, 0.04027723f, 1.00000000f, -1.25738558f, 0.40168019f},
  {0.04027810f, 0.08183481f, 0.04159931f, 1.00000000f, -1.36696067f, 0.52382987f},
  {0.04027810f, 0.07923653f, 0.03899971f, 1.00000000f, -1.60996924f, 0.79472553f}
};
float v1[NSEC] = {0}, v2[NSEC] = {0};

// Buffers de audio y medicion FFT
int32_t in[256], out[256];
float bx[N], bf[N], bi[N], wh[N];
float y_cf[2 * N] __attribute__((aligned(16)));
int cnt = 0;

int modo = 1;            // 0: Bypass, 1: FIR, 2: IIR (cambia con BOOT)
int prevBtn = HIGH;

float magEnBin(float* sig, int k) {
  for (int i = 0; i < N; i++) { y_cf[2 * i] = sig[i] * wh[i]; y_cf[2 * i + 1] = 0; }
  dsps_fft2r_fc32(y_cf, N);
  dsps_bit_rev_fc32(y_cf, N);
  float re = y_cf[2 * k], im = y_cf[2 * k + 1];
  return sqrtf(re * re + im * im);
}

void medirBloque() {
  for (int i = 0; i < N; i++) { y_cf[2 * i] = bx[i] * wh[i]; y_cf[2 * i + 1] = 0; }
  dsps_fft2r_fc32(y_cf, N);
  dsps_bit_rev_fc32(y_cf, N);

  int kp = 10; float mx = 0;
  for (int k = 10; k < 256; k++) {          // busca el tono entre 156 Hz y 4000 Hz
    float re = y_cf[2 * k], im = y_cf[2 * k + 1];
    float m = sqrtf(re * re + im * im);
    if (m > mx) { mx = m; kp = k; }
  }
  float mf = magEnBin(bf, kp);
  float mi = magEnBin(bi, kp);

  float g_fir = 20.0f * log10f((mf + 1e-9f) / (mx + 1e-9f));
  float g_iir = 20.0f * log10f((mi + 1e-9f) / (mx + 1e-9f));
  Serial.printf("%.1f,%.2f,%.2f,%.2f\n", kp * FS / N, g_fir, g_iir, mx);
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  dsps_fft2r_init_fc32(NULL, N);

  // Coeficientes FIR (ventana de Hann)
  float wc = 2.0f * PI * FC / FS, alpha = M / 2.0f, suma = 0;
  for (int n = 0; n < L; n++) {
    float k = n - alpha;
    float hd = (n == M / 2) ? (wc / PI) : (sinf(wc * k) / (PI * k));
    h[n] = hd * (0.5f - 0.5f * cosf(2.0f * PI * n / M));
    suma += h[n];
  }
  for (int n = 0; n < L; n++) h[n] /= suma;

  // Ventana de Hann para la FFT
  for (int i = 0; i < N; i++) wh[i] = 0.5f - 0.5f * cosf(2.0f * PI * i / (N - 1));
  Serial.println("Modo: FIR (BOOT alterna Bypass / FIR / IIR)");
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) {
    modo = (modo + 1) % 3;
    const char* nom[3] = {"Bypass", "FIR", "IIR"};
    Serial.printf("Modo: %s\n", nom[modo]);
  }
  prevBtn = b;

  for (int k = 0; k < frames; k++) {
    float x = (float)(in[2 * k] >> 8) / 8388608.0f;

    // 1. FIR en vivo
    fir_buf[fir_head] = x;
    float yf = 0;
    int idx = fir_head;
    for (int i = 0; i < L; i++) {
      yf += h[i] * fir_buf[idx];
      if (--idx < 0) idx = L - 1;
    }
    if (++fir_head >= L) fir_head = 0;

    // 2. IIR en vivo (3 biquads)
    float yi = x;
    for (int i = 0; i < NSEC; i++) {
      float b0 = SOS[i][0], b1 = SOS[i][1], b2 = SOS[i][2];
      float a1 = SOS[i][4], a2 = SOS[i][5];
      float ys = b0 * yi + v1[i];
      v1[i] = b1 * yi - a1 * ys + v2[i];
      v2[i] = b2 * yi - a2 * ys;
      yi = ys;
    }

    // Guarda el bloque para medir atenuacion
    bx[cnt] = x; bf[cnt] = yf; bi[cnt] = yi;
    if (++cnt >= N) { cnt = 0; medirBloque(); }

    // Salida al parlante segun modo elegido con BOOT
    float y_out = (modo == 0) ? x : (modo == 1 ? yf : yi);
    int32_t s = (int32_t)(y_out * 536870912.0f);
    out[2 * k] = s;
    out[2 * k + 1] = s;
  }

  i2s.write((uint8_t*)out, frames * 8);
}