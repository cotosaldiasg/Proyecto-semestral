const int B = 128;               // muestras por bloque I2S (8 ms a 16 kHz)
const int R = 1000;              // corridas para promediar
const float FS = 16000.0f;

// FIR (Hann, M = 50, L = 51) 
const int M = 50, L = M + 1;
const float FC = 1500.0f;
float h[L], fir_buf[L] = {0};
int fir_head = 0;

// IIR (Butterworth, N = 6, 3 biquads)
const int NSEC = 3;
const float SOS[NSEC][6] = {
  {0.04027810f, 0.08059728f, 0.04027723f, 1.00000000f, -1.25738558f, 0.40168019f},
  {0.04027810f, 0.08183481f, 0.04159931f, 1.00000000f, -1.36696067f, 0.52382987f},
  {0.04027810f, 0.07923653f, 0.03899971f, 1.00000000f, -1.60996924f, 0.79472553f}
};
float v1[NSEC] = {0}, v2[NSEC] = {0};

float x[B];
volatile float sink = 0;         // evita que el compilador optimice el lazo

void setup() {
  Serial.begin(115200);
  delay(1500);

  // Señal de prueba y coeficientes FIR
  for (int k = 0; k < B; k++) x[k] = sinf(2.0f * PI * 1000.0f * k / FS);

  float wc = 2.0f * PI * FC / FS, alpha = M / 2.0f, suma = 0;
  for (int n = 0; n < L; n++) {
    float d = n - alpha;
    float hd = (n == M / 2) ? (wc / PI) : (sinf(wc * d) / (PI * d));
    h[n] = hd * (0.5f - 0.5f * cosf(2.0f * PI * n / M));
    suma += h[n];
  }
  for (int n = 0; n < L; n++) h[n] /= suma;

  // Benchmark FIR
  float acc_f = 0;
  uint32_t t0 = micros();
  for (int r = 0; r < R; r++) {
    for (int k = 0; k < B; k++) {
      fir_buf[fir_head] = x[k];
      float yf = 0;
      int idx = fir_head;
      for (int i = 0; i < L; i++) {
        yf += h[i] * fir_buf[idx];
        if (--idx < 0) idx = L - 1;
      }
      if (++fir_head >= L) fir_head = 0;
      acc_f += yf;
    }
  }
  uint32_t tf = micros() - t0;
  sink = acc_f;

  // Benchmark IIR
  float acc_i = 0;
  t0 = micros();
  for (int r = 0; r < R; r++) {
    for (int k = 0; k < B; k++) {
      float yi = x[k];
      for (int i = 0; i < NSEC; i++) {
        float b0 = SOS[i][0], b1 = SOS[i][1], b2 = SOS[i][2];
        float a1 = SOS[i][4], a2 = SOS[i][5];
        float ys = b0 * yi + v1[i];
        v1[i] = b1 * yi - a1 * ys + v2[i];
        v2[i] = b2 * yi - a2 * ys;
        yi = ys;
      }
      acc_i += yi;
    }
  }
  uint32_t ti = micros() - t0;
  sink = acc_i;

  float tf_blk = tf / (float)R, ti_blk = ti / (float)R;
  float tf_smp = tf_blk / B,    ti_smp = ti_blk / B;

  Serial.println("filtro,t_bloque_us,t_muestra_us,uso_CPU_pct");
  Serial.printf("FIR,%.2f,%.3f,%.2f\n", tf_blk, tf_smp, 100.0f * tf_blk / 8000.0f);
  Serial.printf("IIR,%.2f,%.3f,%.2f\n", ti_blk, ti_smp, 100.0f * ti_blk / 8000.0f);
  Serial.printf("relacion_FIR_vs_IIR,%.2fx\n", tf_blk / ti_blk);
}

void loop() {}