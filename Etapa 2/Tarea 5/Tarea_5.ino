#include <ESP_I2S.h>
#include "esp_dsp.h"
I2SClass i2s;

const int N = 1024;
const int H = 256;
const float FS = 16000.0;
int32_t in[256], out[256];
float ring[N];
float wh[N];
float y_cf[2 * N] __attribute__((aligned(16)));
uint8_t tx[257];
int head = 0, cnt = 0;

void setup() {
  Serial.begin(921600);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  if (dsps_fft2r_init_fc32(NULL, N) != ESP_OK) Serial.println("Error al iniciar la FFT");
  memset(out, 0, sizeof(out));
  memset(ring, 0, sizeof(ring));
  float s = 0;
  for (int i = 0; i < N; i++) {
    wh[i] = 0.5f - 0.5f * cosf(2 * PI * i / (N - 1));
    s += wh[i];
  }
  for (int i = 0; i < N; i++) wh[i] *= N / s;
}

void procesar() {
  for (int i = 0; i < N; i++) {
    y_cf[2 * i] = ring[(head + i) & (N - 1)] * wh[i];
    y_cf[2 * i + 1] = 0;
  }
  dsps_fft2r_fc32(y_cf, N);
  dsps_bit_rev_fc32(y_cf, N);
  tx[0] = 255;
  for (int k = 0; k < 256; k++) {
    float re = y_cf[2 * k], im = y_cf[2 * k + 1];
    float db = 20.0f * log10f(sqrtf(re * re + im * im) + 1e-6f);
    int v = (int)((db + 40.0f) * 254.0f / 80.0f);
    if (v < 0) v = 0; if (v > 254) v = 254;
    tx[1 + k] = (uint8_t)v;
  }
  Serial.write(tx, 257);
}

void loop() {
  size_t b = i2s.readBytes((char*)in, sizeof(in));
  int frames = b / 8;
  for (int k = 0; k < frames; k++) {
    ring[head] = (float)(in[2 * k] >> 8) / 8388608.0f;
    head = (head + 1) & (N - 1);
    if (++cnt >= H) { cnt = 0; procesar(); }
  }
  i2s.write((uint8_t*)out, frames * 8);
}