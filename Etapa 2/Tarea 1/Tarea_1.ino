#include <ESP_I2S.h>
#include "esp_dsp.h"
I2SClass i2s;

const int N = 1024;                          // puntos de la FFT
const float FS = 16000.0;
int32_t in[256], out[256];                   // 128 tramas estéreo
float x[N];                                  // bloque en el tiempo
float y_cf[2 * N] __attribute__((aligned(16)));  // complejo intercalado: re, im
int prevBtn = HIGH;

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  if (dsps_fft2r_init_fc32(NULL, N) != ESP_OK) Serial.println("Error al iniciar la FFT");
  memset(out, 0, sizeof(out));
  Serial.println("Listo: presiona BOOT para capturar un bloque");
}

void capturar() {
  int n = 0;
  while (n < N) {
    size_t b = i2s.readBytes((char*)in, sizeof(in));
    int frames = b / 8;
    for (int k = 0; k < frames && n < N; k++)
      x[n++] = (float)(in[2 * k] >> 8) / 8388608.0f;   // 24 bits a [-1, 1)
    i2s.write((uint8_t*)out, frames * 8);              // parlante en silencio
  }
}

void loop() {
  size_t b = i2s.readBytes((char*)in, sizeof(in));
  i2s.write((uint8_t*)out, (b / 8) * 8);

  int btn = digitalRead(0);
  if (prevBtn == HIGH && btn == LOW) {
    capturar();
    for (int i = 0; i < N; i++) { y_cf[2 * i] = x[i]; y_cf[2 * i + 1] = 0; }

    uint32_t t0 = micros();
    dsps_fft2r_fc32(y_cf, N);                // FFT radix-2
    dsps_bit_rev_fc32(y_cf, N);              // reordena a k = 0..N-1
    uint32_t t1 = micros();

    Serial.println("#BLOQUE");
    for (int i = 0; i < N; i++) Serial.printf("x,%d,%.7f\n", i, x[i]);
    for (int k = 0; k <= N / 2; k++) {
      float re = y_cf[2 * k], im = y_cf[2 * k + 1];
      Serial.printf("X,%d,%.6f\n", k, sqrtf(re * re + im * im));
    }
    Serial.printf("#FIN,N=%d,fs=%.0f,df=%.3f Hz,t_fft=%lu us\n",
                  N, FS, FS / N, (unsigned long)(t1 - t0));
  }
  prevBtn = btn;
}