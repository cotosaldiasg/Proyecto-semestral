#include <ESP_I2S.h>
I2SClass i2s;
int32_t in[256], out[256];

const int D = 4000;                  // 4000/16000 = 0,25 s
const float a = 0.6;                 // ganancia del eco
const float FA = 1000.0;              // tono interno (Hz)
const float AMP = 200000000.0;
const int SHIFT = 4;                 // atenúa el micrófono
const float K = 2.0;                 // constante de homogeneidad

float b1[D], b2[D], b3[D], b4[D];    // buffers de entrada, uno por camino
int idx = 0, modo = 0, prevBtn = HIGH;
long c = 0;
float ph = 0;

float T(float* buf, float x) {       // y[n] = x[n] + a·x[n-D]
  float y = x + a * buf[idx];
  buf[idx] = x;
  return y;
}

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  i2s.setPins(4, 5, 7, 6);
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) modo = (modo + 1) % 3;   // 0: suma, 1: solo A, 2: solo B
  prevBtn = b;

  for (int k = 0; k < frames; k++) {
    float x1 = AMP * sinf(ph);
    ph += 2 * PI * FA / 16000.0;
    if (ph > 2 * PI) ph -= 2 * PI;
    float x2 = (float)(in[2 * k] >> SHIFT);

    float y1 = T(b1, x1);            // T{x1}
    float y2 = T(b2, x2);            // T{x2}
    float ys = T(b3, x1 + x2);       // T{x1 + x2}
    float yk = T(b4, K * x1);        // T{K·x1}
    idx = (idx + 1) % D;

    float y = (modo == 0) ? ys : (modo == 1) ? y1 : y2;
    out[2 * k] = (int32_t)y;
    out[2 * k + 1] = (int32_t)y;

    if (++c % 321 == 0) {
      Serial.printf("T_suma:%.3f,T1_mas_T2:%.3f,err_aditividad:%.6f,err_homogeneidad:%.6f\n",
                    ys / AMP, (y1 + y2) / AMP, (ys - (y1 + y2)) / AMP, (yk - K * y1) / AMP);
    }
  }
  i2s.write((uint8_t*)out, frames * 8);
}