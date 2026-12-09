% Etapa 3 - Tarea 2: Diseno y verificacion de filtro FIR (ventana de Hann)
Fs = 16000;
fp = 1000; fs = 2000;
fc = (fp + fs) / 2;            % 1500 Hz
wc = 2 * pi * fc / Fs;         % 0.1875*pi rad/muestra

M = 50;                        % orden par (FIR Tipo I)
L = M + 1;                     % 51 coeficientes
n = 0:M;
alpha = M / 2;                 % retardo de grupo: 25 muestras

% Respuesta al impulso ideal y ventana de Hann
hd = sin(wc * (n - alpha)) ./ (pi * (n - alpha));
hd(alpha + 1) = wc / pi;
w = 0.5 - 0.5 * cos(2 * pi * n / M);
h = hd .* w;
h = h / sum(h);                % ganancia unitaria en DC

% Respuesta en frecuencia
[H, f] = freqz(h, 1, 2048, Fs);
mag_dB = 20 * log10(abs(H) + eps);
fase = unwrap(angle(H));

% Verificacion de especificaciones y simetria
Ap_real = max(abs(mag_dB(f <= fp)));
As_real = -max(mag_dB(f >= fs));
err_sim = max(abs(h - fliplr(h)));

fprintf('Orden M = %d (L = %d coeficientes), retardo = %d muestras (%.2f ms)\n', ...
    M, L, alpha, 1000 * alpha / Fs);
fprintf('Rizado banda de paso (0-%d Hz): %.3f dB (spec <= 1 dB)\n', fp, Ap_real);
fprintf('Atenuacion banda de rechazo (%d-8000 Hz): %.2f dB (spec >= 30 dB)\n', fs, As_real);
fprintf('Error max de simetria |h[n] - h[M-n]|: %.2e\n', err_sim);

% Imprimir coeficientes 
disp('Coeficientes h[0..50]:');
disp(h');

% Graficos
figure;
subplot(3,1,1);
plot(f, mag_dB, 'LineWidth', 1.5); grid on; hold on;
xline(fp, '--k'); xline(fs, '--k');
yline(-1, ':r'); yline(-30, ':r');
xlim([0 8000]); ylim([-80 5]);
xlabel('f (Hz)'); ylabel('|H(f)| (dB)');
title(sprintf('Filtro FIR Hann (M = %d) - A_s = %.1f dB', M, As_real));

subplot(3,1,2);
idx_p = f <= fc;
plot(f(idx_p), fase(idx_p), 'LineWidth', 1.5); grid on; hold on;
plot(f(idx_p), -alpha * 2 * pi * f(idx_p) / Fs, '--', 'LineWidth', 1.5);
xlabel('f (Hz)'); ylabel('Fase (rad)');
legend('Fase del filtro', 'Recta teorica -(M/2)\omega');
title('Verificacion de fase lineal en la banda de paso');

subplot(3,1,3);
stem(n, h, 'filled'); grid on;
xlabel('n'); ylabel('h[n]');
title('Respuesta al impulso h[n] (simetria par)');