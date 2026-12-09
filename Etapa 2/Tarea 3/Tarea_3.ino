#include <ESP_I2S.h>
#include "esp_dsp.h"
I2SClass i2s;

const int N = 1024;
const float FS = 16000.0;
int32_t in[256], out[256];
float x[N];
float y_cf[2 * N] __attribute__((aligned(16)));
float mag[N / 2 + 1];
char tx[3000];

void setup() {
  Serial.begin(921600);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  if (dsps_fft2r_init_fc32(NULL, N) != ESP_OK) Serial.println("Error al iniciar la FFT");
  memset(out, 0, sizeof(out));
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
  for (int i = 0; i < N; i++) { y_cf[2 * i] = x[i]; y_cf[2 * i + 1] = 0; }
  dsps_fft2r_fc32(y_cf, N);
  dsps_bit_rev_fc32(y_cf, N);

  int kp = 2; float mp = 0;
  for (int k = 0; k <= N / 2; k++) {
    float re = y_cf[2 * k], im = y_cf[2 * k + 1];
    mag[k] = sqrtf(re * re + im * im);
    if (k >= 2 && k < N / 2 && mag[k] > mp) { mp = mag[k]; kp = k; }
  }
  int n = snprintf(tx, sizeof(tx), "%.2f,%.4f", kp * FS / N, mp);
  for (int k = 0; k < 256; k++) n += snprintf(tx + n, sizeof(tx) - n, ",%.3f", mag[k]);
  tx[n++] = '\n';
  Serial.write((uint8_t*)tx, n);
}