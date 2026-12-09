#include <ESP_I2S.h>
I2SClass i2s;

const int N = 160;                       // tramas por bloque (10 ms)
const int32_t A = 3000000000;            // amplitud del impulso (~93 % de escala)
const int SHIFT = 0;                     // sistema: salida = entrada >> SHIFT (0 = ganancia 1, 2 = ganancia 0,25)
int32_t buf[2 * N];
long contador = 0;

void setup() {
  Serial.begin(115200);
  i2s.setPins(4, 5, 7, 6);               // BCLK, WS, DOUT, DIN
  i2s.begin(I2S_MODE_STD, 16000, I2S_DATA_BIT_WIDTH_32BIT,
            I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH);
}

void loop() {
  for (int k = 0; k < N; k++) {
    int32_t entrada = (contador % 16000 == 0) ? A : 0;   // impulso cada 16000 muestras (1 s)
    int32_t salida = entrada >> SHIFT;                   // sistema LTI: ganancia
    buf[2 * k] = salida;                                 // canal izquierdo
    buf[2 * k + 1] = salida;                             // canal derecho
    if (contador % 16000 < 8)                            // imprime h[n] para n = 0..7
      Serial.println((float)salida / A, 4);
    contador++;
  }
  i2s.write((uint8_t*)buf, sizeof(buf));
}