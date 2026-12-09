#include "esp_dsp.h"

const int NMAX = 2048;
const int R = 200;
float x[NMAX], w[NMAX];
float y_cf[2 * NMAX] __attribute__((aligned(16)));
float mag[256];

void bench(int N) {
  dsps_fft2r_init_fc32(NULL, N);
  for (int i = 0; i < N; i++) x[i] = sinf(2 * PI * 0.0625f * i);
  uint32_t t = 0;
  for (int r = 0; r < R; r++) {
    for (int i = 0; i < N; i++) { y_cf[2 * i] = x[i]; y_cf[2 * i + 1] = 0; }
    uint32_t t0 = micros();
    dsps_fft2r_fc32(y_cf, N);
    dsps_bit_rev_fc32(y_cf, N);
    t += micros() - t0;
  }
  float us = t / (float)R;
  Serial.printf("%d,%.1f,%.0f\n", N, us, 1e6f / us);
  dsps_fft2r_deinit_fc32();
}

void pipeline() {
  const int N = 1024;
  dsps_fft2r_init_fc32(NULL, N);
  for (int i = 0; i < N; i++) {
    x[i] = sinf(2 * PI * 0.0625f * i);
    w[i] = 0.5f - 0.5f * cosf(2 * PI * i / (N - 1));
  }
  uint32_t tv = 0, tf = 0, tm = 0;
  for (int r = 0; r < R; r++) {
    uint32_t t0 = micros();
    for (int i = 0; i < N; i++) { y_cf[2 * i] = x[i] * w[i]; y_cf[2 * i + 1] = 0; }
    uint32_t t1 = micros();
    dsps_fft2r_fc32(y_cf, N);
    dsps_bit_rev_fc32(y_cf, N);
    uint32_t t2 = micros();
    for (int k = 0; k < 256; k++) {
      float re = y_cf[2 * k], im = y_cf[2 * k + 1];
      mag[k] = 20.0f * log10f(sqrtf(re * re + im * im) + 1e-6f);
    }
    uint32_t t3 = micros();
    tv += t1 - t0; tf += t2 - t1; tm += t3 - t2;
  }
  float v = tv / (float)R, f = tf / (float)R, m = tm / (float)R, tot = v + f + m;
  Serial.printf("ventana_us,%.1f\nfft_us,%.1f\nmagnitud_dB_us,%.1f\ntotal_us,%.1f\n", v, f, m, tot);
  Serial.printf("cuadros_por_s_max,%.0f\n", 1e6f / tot);
  Serial.printf("carga_con_hop256_pct,%.1f\n", 100.0f * tot / 16000.0f);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println("N,t_fft_us,fft_por_s");
  bench(256); bench(512); bench(1024); bench(2048);
  pipeline();
  Serial.println("fin");
}

void loop() {}