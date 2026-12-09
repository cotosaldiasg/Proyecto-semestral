#include <ESP_I2S.h>
#include "esp_dsp.h"
I2SClass i2s;

const int N = 1024;
const float FS = 16000.0f;

// Filtro FIR (Hann, M = 50, fc = 1500 Hz)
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

// Buffers de audio y FFT
int32_t in[256], out[256];
float bx[N], by[N], wh[N];
float y_cf[2 * N] __attribute__((aligned(16)));
uint8_t txX[259], txY[259];
int cnt = 0;
bool enviarY = false;

int modo = 1;            // 0: Bypass, 1: FIR, 2: IIR (cambia con BOOT)
int prevBtn = HIGH;

void llenarEspectro(float* sig, uint8_t tipo, uint8_t* tx) {
  for (int i = 0; i < N; i++) { y_cf[2 * i] = sig[i] * wh[i]; y_cf[2 * i + 1] = 0; }
  dsps_fft2r_fc32(y_cf, N);
  dsps_bit_rev_fc32(y_cf, N);
  tx[0] = 255;           // byte de sincronia
  tx[1] = tipo;          // 0: entrada, 1: salida
  tx[2] = (uint8_t)modo; // 0: Bypass, 1: FIR, 2: IIR
  for (int k = 0; k < 256; k++) {
    float re = y_cf[2 * k], im = y_cf[2 * k + 1];
    float db = 20.0f * log10f(sqrtf(re * re + im * im) + 1e-6f);
    int v = (int)((db + 40.0f) * 254.0f / 80.0f);
    if (v < 0) v = 0; if (v > 254) v = 254;
    tx[3 + k] = (uint8_t)v;
  }
}

void setup() {
  Serial.begin(921600);
  pinMode(0, INPUT_PULLUP);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  dsps_fft2r_init_fc32(NULL, N);

  // Coeficientes FIR (ventana de Hann)
  float wc = 2.0f * PI * FC / FS, alpha = M / 2.0f, suma = 0;
  for (int n = 0; n < L; n++) {
    float d = n - alpha;
    float hd = (n == M / 2) ? (wc / PI) : (sinf(wc * d) / (PI * d));
    h[n] = hd * (0.5f - 0.5f * cosf(2.0f * PI * n / M));
    suma += h[n];
  }
  for (int n = 0; n < L; n++) h[n] /= suma;

  // Ventana de Hann normalizada para la FFT
  float sw = 0;
  for (int i = 0; i < N; i++) {
    wh[i] = 0.5f - 0.5f * cosf(2.0f * PI * i / (N - 1));
    sw += wh[i];
  }
  for (int i = 0; i < N; i++) wh[i] *= N / sw;
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) {
    modo = (modo + 1) % 3;
    for (int i = 0; i < NSEC; i++) { v1[i] = 0; v2[i] = 0; }
  }
  prevBtn = b;

  // Envia la salida en el ciclo siguiente para no bloquear el audio
  if (enviarY) {
    Serial.write(txY, 259);
    enviarY = false;
  }

  for (int k = 0; k < frames; k++) {
    // 1. Captura (24 bits a [-1, 1))
    float x = (float)(in[2 * k] >> 8) / 8388608.0f;

    // 2. Filtrado segun modo activo
    float y = x;
    if (modo == 1) {                     // FIR
      fir_buf[fir_head] = x;
      y = 0;
      int idx = fir_head;
      for (int i = 0; i < L; i++) {
        y += h[i] * fir_buf[idx];
        if (--idx < 0) idx = L - 1;
      }
      if (++fir_head >= L) fir_head = 0;
    } else if (modo == 2) {              // IIR (3 biquads)
      for (int i = 0; i < NSEC; i++) {
        float b0 = SOS[i][0], b1 = SOS[i][1], b2 = SOS[i][2];
        float a1 = SOS[i][4], a2 = SOS[i][5];
        float ys = b0 * y + v1[i];
        v1[i] = b1 * y - a1 * ys + v2[i];
        v2[i] = b2 * y - a2 * ys;
        y = ys;
      }
    }

    // 3. Acumula bloque para analisis FFT (entrada y salida)
    bx[cnt] = x;
    by[cnt] = y;
    if (++cnt >= N) {
      cnt = 0;
      llenarEspectro(bx, 0, txX);
      llenarEspectro(by, 1, txY);
      Serial.write(txX, 259);
      enviarY = true;
    }

    // 4. Salida al parlante (con limite para evitar saturacion)
    if (y > 1.0f) y = 1.0f;
    if (y < -1.0f) y = -1.0f;
    int32_t s = (int32_t)(y * 536870912.0f);
    out[2 * k] = s;
    out[2 * k + 1] = s;
  }

  i2s.write((uint8_t*)out, frames * 8);
}