# Procesamiento de audio en tiempo real sobre ESP32-S3

Proyecto del curso 549350 Procesamiento Digital de Señales, Universidad de Concepción, 2026-2. Prof. Daniel Sbarbaro.

Grupo 9: José Pablo Augusto Saldías Grau, Sofía Trinidad Chandía Quiroga, Martina Antonia Vásquez Besnier.

El sistema captura audio con un micrófono INMP441, lo procesa en una ESP32-S3 (eco, FFT, filtros FIR e IIR) y lo reproduce con un amplificador MAX98357A. Los resultados se envían por el puerto serie a MATLAB, que los grafica y compara con la teoría. El informe técnico explica el diseño, las decisiones y los resultados.

## Hardware

| Componente | Función | Interfaz |
|---|---|---|
| YD-ESP32-23 (ESP32-S3-WROOM-1) | Maestro I2S, procesamiento en float, serie al PC | USB-C «COM» |
| INMP441 | Micrófono MEMS, 24 bits, canal izquierdo (L/R a GND) | I2S |
| MAX98357A | Amplificador clase D, canal izquierdo (SD a Vin), ganancia 6 dB (GAIN a Vin) | I2S |
| ADS1115 | ADC de 16 bits para el potenciómetro (A0, ±4,096 V) | I2C, 0x48 (ADDR a GND) |
| Potenciómetro B10K, parlante | Control de la ganancia del eco; salida de audio | Analógico |

Todos los módulos se alimentan con 3,3 V. El pin 5V de la placa no se usa.

### Pines

| ESP32-S3 | Señal | Conexión |
|---|---|---|
| GPIO4 | BCLK | INMP441 SCK y MAX98357A BCLK |
| GPIO5 | WS | INMP441 WS y MAX98357A LRC |
| GPIO6 | DIN | INMP441 SD |
| GPIO7 | DOUT | MAX98357A DIN |
| GPIO8 | SDA | ADS1115 SDA |
| GPIO9 | SCL | ADS1115 SCL |
| GPIO0 | Botón BOOT | Cambio de modo en varios sketches |

## Software

- Arduino IDE 2.3.10 con el core esp32 de Espressif 3.3.12. Placa: «ESP32S3 Dev Module».
- Biblioteca `ESP_I2S` (incluida en el core) y biblioteca esp-dsp (`esp_dsp.h`) para la FFT.
- MATLAB, sin toolboxes adicionales. Los scripts usan `serialport` en COM3; cambia el puerto si el tuyo es otro.

Configuración I2S común a todos los sketches: modo estándar, Fs = 16 kHz, 32 bits por ranura, estéreo, bloques de 128 tramas (8 ms).

## Estructura

```
Etapa_1/
  Tarea_2/Tarea_2.ino      Loopback micrófono a parlante
  Tarea_3/Tarea_3.ino      Aliasing por decimación (M = 4, BOOT alterna 4 y 16 kHz)
  Tarea_4/Tarea_4.ino      Respuesta al impulso de un sistema de ganancia
  Tarea_5/Tarea_5.ino      Eco y[n] = x[n] + 0,6·x[n − 8000] (BOOT: micrófono o impulso)
  Tarea_6/Tarea_6.ino      Prueba de linealidad (aditividad y homogeneidad)
  Tarea_7/Tarea_7.ino      Ganancia del eco con potenciómetro y ADS1115
Etapa_2/
  Tarea_1/Tarea_1.ino      Captura de un bloque y FFT (BOOT captura)
  Tarea_1/Validacion_de_la_FFT.m, fft_bloque.txt
  Tarea_3/Tarea_3.ino      Analizador de espectro en tiempo real
  Tarea_3/Analizador_tiempo_real.m
  Tarea_4/Tarea_4.ino      Ventanas rectangular, Hann y Hamming (BOOT alterna)
  Tarea_4/Analizador_ventanas.m
  Tarea_5/Tarea_5.ino      Espectrograma STFT (N = 1024, salto 256)
  Tarea_5/Espectrograma.m
  Tarea_6/Espectrograma_tarea_6.m   Espectrograma de voz y silbido (usa Tarea_5.ino)
  Tarea_7/Tarea_7.ino      Detector de notas musicales
  Tarea_7/Deteccion_notas.m
  Tarea_8/Tarea_8.ino      Tiempos de la FFT y del cuadro del espectrograma
Etapa_3/
  Filtros_FIR_IIR/Filtros_FIR_IIR.ino     FIR Hann M = 50 e IIR Butterworth N = 6 en vivo
  Benchmark_FIR_IIR/Benchmark_FIR_IIR.ino Tiempo por bloque de cada filtro
  Atenuacion_filtros.m                    Atenuación medida contra teórica
Informe/
  Informe_Tecnico_PDS_Grupo9.docx
```

El Arduino IDE exige que cada `.ino` esté en una carpeta con su mismo nombre.

## Uso

1. Abre el `.ino` de la tarea, selecciona «ESP32S3 Dev Module» y el puerto, y cárgalo.
2. Si la tarea tiene script de MATLAB, cierra el Monitor Serie antes de ejecutarlo. Si MATLAB dice que el puerto está ocupado, ejecuta `delete(serialportfind)`.
3. Velocidad del puerto serie:
   - 115200 baudios: Etapa 1 (tareas 4, 6 y 7), Etapa 2 (tareas 1 y 8) y Etapa 3.
   - 921600 baudios: Etapa 2 (tareas 3, 4, 5 y 7).

Notas por tarea:
- **Etapa 1, tarea 6:** abre el Serial Plotter para ver `T_suma`, `T1_mas_T2` y los dos errores.
- **Etapa 2, tarea 1:** presiona BOOT, copia la salida del Monitor Serie entre `#BLOQUE` y `#FIN` en `fft_bloque.txt` y ejecuta `Validacion_de_la_FFT.m`.
- **Etapa 3, filtros:** BOOT alterna entre bypass, FIR e IIR. Por serie se imprime `f_pico, g_fir, g_iir` por bloque; `Atenuacion_filtros.m` reproduce los tonos de prueba y arma la tabla. Si hay realimentación acústica, baja la ganancia de salida en el sketch.

## Resultados principales

| Medida | Valor |
|---|---|
| Linealidad del eco | Errores de aditividad y homogeneidad bajo 5·10⁻⁷ |
| Aliasing con Fs' = 4 kHz | Un tono de 3000 Hz se oye como 1000 Hz |
| FFT de la ESP32 contra MATLAB | Error relativo máximo 2,8·10⁻⁷ |
| Tiempo de FFT, N = 1024 | 533,7 µs (0,83 % del bloque de 64 ms) |
| Cuadro de espectrograma | 993,5 µs (6,2 % del salto de 16 ms) |
| Detector de notas | 24 de 24 notas correctas, 0,8 cents de error medio |
| Atenuación a 2 kHz (meta 30 dB) | FIR 44,11 dB, IIR 30,01 dB |
| Pérdida a 1 kHz (máximo 1 dB) | FIR 0,05 dB, IIR 0,61 dB |
| Error medido contra teórico | FIR 0,09 dB, IIR 0,01 dB |
| Tiempo por bloque de 128 muestras | FIR 201,6 µs (2,52 %), IIR 65,5 µs (0,82 %) |
