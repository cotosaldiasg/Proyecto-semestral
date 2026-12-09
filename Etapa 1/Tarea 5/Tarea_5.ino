#include <ESP_I2S.h>
I2SClass i2s;
int32_t in[256], out[256];

const int D = 8000;              // retardo: 8000/16000 = 0,5 s
int32_t buffer[D];
int index_buffer = 0;
float a = 0.6;                   // ganancia del eco
const int SHIFT = 2;             // atenúa el micrófono (evita realimentación)

bool usarMic = true;             // true: micrófono, false: impulso sin micrófono
int prevBtn = HIGH;
long c = 0;

void setup() {
  pinMode(0, INPUT_PULLUP);      // botón BOOT
  i2s.setPins(4, 5, 7, 6);       // BCLK, WS, DOUT, DIN
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  for (int i = 0; i < D; i++) buffer[i] = 0;
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) {       // BOOT alterna el modo
    usarMic = !usarMic;
    for (int i = 0; i < D; i++) buffer[i] = 0;
    c = 0;
  }
  prevBtn = b;

  for (int k = 0; k < frames; k++) {
    int32_t s = usarMic ? (in[2 * k] >> SHIFT)
                        : ((c++ % 32000 == 0) ? 700000000 : 0);   // impulso cada 2 s
    int32_t delayed_s = buffer[index_buffer];
    int32_t y = s + (int32_t)(a * delayed_s);    // y[n] = x[n] + a·x[n-D]
    buffer[index_buffer] = s;
    index_buffer++;
    if (index_buffer >= D) index_buffer = 0;
    out[2 * k] = y;
    out[2 * k + 1] = y;
  }
  i2s.write((uint8_t*)out, frames * 8);
}