#include <ESP_I2S.h>
I2SClass i2s;

const int NSEC = 3;              // 3 secciones biquad (orden N = 6)
const int SHIFT = 2;             // atenúa el micrófono (evita acople)

// Coeficientes SOS del IIR Butterworth N = 6 (Fs = 16 kHz, fp = 1 kHz, fs = 2 kHz)
const float SOS[NSEC][6] = {
  {0.04027810f, 0.08059728f, 0.04027723f, 1.00000000f, -1.25738558f, 0.40168019f},
  {0.04027810f, 0.08183481f, 0.04159931f, 1.00000000f, -1.36696067f, 0.52382987f},
  {0.04027810f, 0.07923653f, 0.03899971f, 1.00000000f, -1.60996924f, 0.79472553f}
};

float v1[NSEC] = {0}, v2[NSEC] = {0};   // estados
int32_t in[256], out[256];              // 128 tramas estéreo

bool filtrar = true;                    // BOOT alterna filtro ON / OFF
int prevBtn = HIGH;

void setup() {
  Serial.begin(115200);
  pinMode(0, INPUT_PULLUP);
  i2s.setPins(4, 5, 7, 6);              
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
  Serial.println("Filtro IIR: ON (BOOT alterna ON/OFF)");
}

void loop() {
  size_t n = i2s.readBytes((char*)in, sizeof(in));
  int frames = n / 8;

  int b = digitalRead(0);
  if (prevBtn == HIGH && b == LOW) {
    filtrar = !filtrar;
    for (int i = 0; i < NSEC; i++) { v1[i] = 0; v2[i] = 0; }
    Serial.println(filtrar ? "Filtro IIR: ON" : "Filtro IIR: OFF (bypass)");
  }
  prevBtn = b;

  for (int k = 0; k < frames; k++) {
    float y = (float)(in[2 * k] >> SHIFT);

    if (filtrar) {
      for (int i = 0; i < NSEC; i++) {
        float b0 = SOS[i][0], b1 = SOS[i][1], b2 = SOS[i][2];
        float a1 = SOS[i][4], a2 = SOS[i][5];
        float y_sec = b0 * y + v1[i];
        v1[i] = b1 * y - a1 * y_sec + v2[i];
        v2[i] = b2 * y - a2 * y_sec;
        y = y_sec;
      }
    }

    int32_t s = (int32_t)y;
    out[2 * k] = s;
    out[2 * k + 1] = s;
  }

  i2s.write((uint8_t*)out, frames * 8);
}