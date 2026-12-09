% Etapa 3 - Tarea 3: Diseno y verificacion de filtro IIR Butterworth
Fs = 16000;
fp = 1000; fs = 2000;
Ap = 1;    As = 30;

wp = 2 * pi * fp / Fs;         % 0.125*pi rad/muestra
ws = 2 * pi * fs / Fs;         % 0.25*pi rad/muestra

% 1 y 2. Prewarping con Td = 2
Td = 2;
Omegap = (2 / Td) * tan(wp / 2);
Omegas = (2 / Td) * tan(ws / 2);

% 3. Prototipo analogo Butterworth Hc(s)
[N, Omegac] = buttord(Omegap, Omegas, Ap, As, 's');
[C, D] = butter(N, Omegac, 's');

% 4. Transformada bilineal H(z) = B(z)/A(z)
[B, A] = bilinear(C, D, 1 / Td);

% Descomposicion en secciones de segundo orden (SOS) con ganancia repartida
[sos, g] = tf2sos(B, A);
nSec = size(sos, 1);
sos(:, 1:3) = sos(:, 1:3) * g^(1 / nSec);

% Respuesta en frecuencia y verificacion de especificaciones
[H, f] = freqz(B, A, 2048, Fs);
mag_dB = 20 * log10(abs(H) + eps);
Ap_real = max(abs(mag_dB(f <= fp)));
As_real = -max(mag_dB(f >= fs));

% Verificacion de estabilidad (polos dentro del circulo unitario)
polos = roots(A);
r_max = max(abs(polos));

fprintf('Orden N = %d (%d secciones biquad), Omegac = %.4f rad/s\n', N, nSec, Omegac);
fprintf('Rizado banda de paso (0-%d Hz): %.3f dB (spec <= 1 dB)\n', fp, Ap_real);
fprintf('Atenuacion banda de rechazo (%d-8000 Hz): %.2f dB (spec >= 30 dB)\n', fs, As_real);
fprintf('Radio maximo de polos |p|_max = %.5f (< 1 -> Estable: %d)\n\n', r_max, r_max < 1);

disp('Coeficientes B:'); disp(B);
disp('Coeficientes A:'); disp(A);

% Imprime la matriz SOS para ino
fprintf('const float SOS[%d][6] = {\n', nSec);
for i = 1:nSec
    fprintf('  {%.8ff, %.8ff, %.8ff, %.8ff, %.8ff, %.8ff}%s\n', ...
        sos(i,1), sos(i,2), sos(i,3), sos(i,4), sos(i,5), sos(i,6), ...
        ternary(i < nSec, ',', ''));
end
fprintf('};\n');

% Graficos: |H(f)| y diagrama de polos y ceros
figure;
subplot(1,2,1);
plot(f, mag_dB, 'LineWidth', 1.5); grid on; hold on;
xline(fp, '--k'); xline(fs, '--k');
yline(-1, ':r'); yline(-30, ':r');
xlim([0 8000]); ylim([-80 5]);
xlabel('f (Hz)'); ylabel('|H(f)| (dB)');
title(sprintf('IIR Butterworth (N = %d) - A_s = %.1f dB', N, As_real));

subplot(1,2,2);
zplane(B, A); grid on;
title(sprintf('Polos y ceros (|p|_{max} = %.4f < 1)', r_max));

function out = ternary(cond, a, b)
if cond, out = a; else, out = b; end
end