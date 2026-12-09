#include <ESP_I2S.h>
#include <Wire.h>
I2SClass i2s;
int32_t in[256], out[256];

const int D = 11200;                  // 0,7 s a 16 kHz
int32_t buffer[D];
int index_buffer = 0;
float a = 0.0, a_obj = 0.0;          // ganancia del eco (suavizada)
const int SHIFT = 2;                 // atenúa el micrófono

bool usarMic = true;                 // BOOT alterna micrófono / impulso
int prevBtn = HIGH;
long c = 0;
int nb = 0;

int16_t leerADS() {                  // registro de conversión, A0 contra GND
  Wire.beginTransmission(0x48);
  Wire.write(0x00);
  Wire.endTransmission();
  Wire.requestFrom(0x48, 2);
  if (Wire.available() < 2) return 0;
  uint8_t hi = Wire.read();
  uint8_t lo = Wire.read();
  return (int16_t)((hi << 8) | lo);
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  Wire.begin(8, 9);
  Wire.setClock(400000);
  Wire.beginTransmission(0x48);      // continuo, A0, ±4,096 V, 128 SPS
  Wire.write(0x01); Wire.write(0x42); Wire.write(0x83);
  if (Wire.endTransmission() != 0) Serial.println("ADS1115 no responde");

  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  for (int i = 0; i < D; i++) buffer[i] = 0;
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int16_t raw = leerADS();                     // 0 a ~26400 con 3,3 V
  a_obj = constrain(raw / 26400.0f, 0.0f, 1.0f) * 0.9f;
  a += 0.1f * (a_obj - a);                     // suaviza para evitar clics

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) {
    usarMic = !usarMic;
    for (int i = 0; i < D; i++) buffer[i] = 0;
    c = 0;
  }
  prevBtn = b;

  for (int k = 0; k < frames; k++) {
       int32_t s;
    if (usarMic) {
      s = in[2 * k] >> SHIFT;
    } else {
      int t = c++ % 32000;                     // un tic cada 2 s
      s = (t < 320) ? (int32_t)(900000000.0f * sinf(2 * PI * 1000.0f * t / 16000.0f)
                                * (1.0f - t / 320.0f)) : 0;   // beep de 20 ms
    }
    int32_t delayed_s = buffer[index_buffer];
    int32_t y = s + (int32_t)(a * delayed_s);  // y[n] = x[n] + a·x[n-D]
    buffer[index_buffer] = s;
    index_buffer = (index_buffer + 1) % D;
    out[2 * k] = y;
    out[2 * k + 1] = y;
  }
  i2s.write((uint8_t*)out, frames * 8);

  if (++nb % 25 == 0) Serial.printf("a:%.2f\n", a);
}