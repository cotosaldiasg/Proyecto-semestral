#include <ESP_I2S.h>
#include "esp_dsp.h"
I2SClass i2s;

const int N = 1024;
const float FS = 16000.0;
const float UMBRAL = 8.0;
int32_t in[256], out[256];
float x[N], wh[N];
float y_cf[2 * N] __attribute__((aligned(16)));
float mag[N / 2 + 1];

void setup() {
  Serial.begin(921600);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  if (dsps_fft2r_init_fc32(NULL, N) != ESP_OK) Serial.println("Error al iniciar la FFT");
  memset(out, 0, sizeof(out));
  float s = 0;
  for (int i = 0; i < N; i++) {
    wh[i] = 0.5f - 0.5f * cosf(2 * PI * i / (N - 1));
    s += wh[i];
  }
  for (int i = 0; i < N; i++) wh[i] *= N / s;
}

void capturar() {
  int n = 0;
  while (n < N) {
    size_t b = i2s.readBytes((char*)in, sizeof(in));
    int frames = b / 8;
    for (int k = 0; k < frames && n < N; k++)
      x[n++] = (float)(in[2 * k] >> 8) / 8388608.0f;
    i2s.write((uint8_t*)out, frames * 8);
  }
}

void loop() {
  capturar();
  for (int i = 0; i < N; i++) { y_cf[2 * i] = x[i] * wh[i]; y_cf[2 * i + 1] = 0; }
  dsps_fft2r_fc32(y_cf, N);
  dsps_bit_rev_fc32(y_cf, N);

  int kp = 10; float mp = 0;
  for (int k = 9; k <= 71; k++) {
    float re = y_cf[2 * k], im = y_cf[2 * k + 1];
    mag[k] = sqrtf(re * re + im * im);
    if (k >= 10 && k <= 70 && mag[k] > mp) { mp = mag[k]; kp = k; }
  }
  int midi = -1; float f = 0, cents = 0;
  if (mp >= UMBRAL) {
    float a = logf(mag[kp - 1] + 1e-9f), b = logf(mag[kp] + 1e-9f), c = logf(mag[kp + 1] + 1e-9f);
    float den = a - 2 * b + c;
    float d = (den < 0) ? 0.5f * (a - c) / den : 0;
    f = (kp + d) * FS / N;
    float nn = 12.0f * log2f(f / 440.0f) + 69.0f;
    midi = (int)roundf(nn);
    cents = 100.0f * (nn - midi);
  }
  Serial.printf("%d,%.2f,%.1f,%.2f\n", midi, f, cents, mp);
}