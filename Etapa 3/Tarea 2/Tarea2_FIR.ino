#include <ESP_I2S.h>
I2SClass i2s;

const int M = 50;                // orden del filtro FIR (Tipo I)
const int L = M + 1;             // 51 coeficientes
const float FS = 16000.0f;
const float FC = 1500.0f;
const int SHIFT = 2;             // atenúa el micrófono (evita acople)

int32_t in[256], out[256];       // 128 tramas estéreo
float h[L];                      // coeficientes del filtro
float buf[L];                    // buffer circular de entrada
int head = 0;

bool filtrar = true;             // BOOT alterna filtro ON / OFF
int prevBtn = HIGH;

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  i2s.setPins(4, 5, 7, 6);       
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);

  // Diseño FIR pasa-bajos con ventana de Hann
  float wc = 2.0f * PI * FC / FS;
  float alpha = M / 2.0f;
  float suma = 0.0f;
  for (int n = 0; n < L; n++) {
    float k = n - alpha;
    float hd = (n == M / 2) ? (wc / PI) : (sinf(wc * k) / (PI * k));
    float w = 0.5f - 0.5f * cosf(2.0f * PI * n / M);
    h[n] = hd * w;
    suma += h[n];
    buf[n] = 0.0f;
  }
  for (int n = 0; n < L; n++) h[n] /= suma;

  Serial.println("Filtro FIR: ON (BOOT alterna ON/OFF)");
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) {
    filtrar = !filtrar;
    Serial.println(filtrar ? "Filtro FIR: ON" : "Filtro FIR: OFF (bypass)");
  }
  prevBtn = b;

  for (int k = 0; k < frames; k++) {
    float x = (float)(in[2 * k] >> SHIFT);
    buf[head] = x;

    float y = x;
    if (filtrar) {
      y = 0.0f;
      int idx = head;
      for (int i = 0; i < L; i++) {
        y += h[i] * buf[idx];
        if (--idx < 0) idx = L - 1;
      }
    }

    if (++head >= L) head = 0;

    int32_t s = (int32_t)y;
    out[2 * k] = s;
    out[2 * k + 1] = s;
  }

  i2s.write((uint8_t*)out, frames * 8);
}