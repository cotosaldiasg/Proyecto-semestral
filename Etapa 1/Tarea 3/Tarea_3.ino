#include <ESP_I2S.h>
I2SClass i2s;
int M = 4;                          // fs' = 16000/M
int32_t in[256], out[256];
int32_t hold = 0; int cnt = 0; int prevBtn = HIGH;
void setup() {
  pinMode(0, INPUT_PULLUP);         // botón BOOT
  i2s.setPins(4, 5, 7, 6);          // BCLK, WS, DOUT, DIN
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
}
void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;
  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) M = (M == 4) ? 1 : 4;   // BOOT: alterna 4 kHz / 16 kHz
  prevBtn = b;
  for (int k = 0; k < frames; k++) {
    if (cnt == 0) hold = in[2 * k] >> 2;   // conserva 1 de cada M muestras
    cnt = (cnt + 1) % M;
    out[2 * k] = hold; out[2 * k + 1] = hold;
  }
  i2s.write((uint8_t*)out, frames * 8);
}