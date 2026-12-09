#include <ESP_I2S.h>
I2SClass i2s;
int32_t in[256], out[256];  // 128 tramas estéreo
void setup() {
  i2s.setPins(4, 5, 7, 6);  // BCLK, WS, DOUT, DIN
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
}
void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;
  for (int k = 0; k < frames; k++) {
    int32_t s = in[2 * k] >> 2;  // canal izquierdo (L/R a GND)
    out[2 * k] = s;
    out[2 * k + 1] = s;
  }
  i2s.write((uint8_t*)out, frames * 8);
}