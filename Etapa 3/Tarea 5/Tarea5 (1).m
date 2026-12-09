% Etapa 3 - Tarea 5: Comparacion FIR vs IIR (magnitud, fase y retardo de grupo)
Fs = 16000;
fp = 1000; fs = 2000;

% FIR (Hann, M = 50)
M = 50; n = 0:M; wc = 2*pi*1500/Fs;
hd = sin(wc*(n - M/2)) ./ (pi*(n - M/2)); hd(M/2 + 1) = wc/pi;
h = hd .* (0.5 - 0.5*cos(2*pi*n/M));
h = h / sum(h);

% IIR (Butterworth, N = 6, bilineal)
[N, Wc] = buttord(tan(pi*fp/Fs), tan(pi*fs/Fs), 1, 30, 's');
[C, D] = butter(N, Wc, 's');
[B, A] = bilinear(C, D, 0.5);

% Respuesta en frecuencia y retardo de grupo
[Hf, f] = freqz(h, 1, 2048, Fs);
[Hi, ~] = freqz(B, A, 2048, Fs);
[gdf, ~] = grpdelay(h, 1, 2048, Fs);
[gdi, ~] = grpdelay(B, A, 2048, Fs);

idx_p = f <= fp;
fprintf('FIR: retardo de grupo constante = %.1f muestras (%.2f ms)\n', ...
    mean(gdf(idx_p)), 1000*mean(gdf(idx_p))/Fs);
fprintf('IIR: retardo de grupo en banda de paso (0-%d Hz) = %.2f a %.2f muestras (%.2f a %.2f ms)\n', ...
    fp, min(gdi(idx_p)), max(gdi(idx_p)), 1000*min(gdi(idx_p))/Fs, 1000*max(gdi(idx_p))/Fs);

% Grafico comparativo
figure;
subplot(3,1,1);
plot(f, 20*log10(abs(Hf)+eps), 'LineWidth', 1.5); hold on;
plot(f, 20*log10(abs(Hi)+eps), 'LineWidth', 1.5);
xline(fp, '--k'); xline(fs, '--k'); yline(-30, ':r');
xlim([0 4000]); ylim([-70 5]); grid on;
xlabel('f (Hz)'); ylabel('|H(f)| (dB)');
legend('FIR Hann (M=50)', 'IIR Butterworth (N=6)');
title('Comparacion de respuesta en magnitud');

subplot(3,1,2);
idx_v = f <= 1500;
plot(f(idx_v), unwrap(angle(Hf(idx_v))), 'LineWidth', 1.5); hold on;
plot(f(idx_v), unwrap(angle(Hi(idx_v))), 'LineWidth', 1.5);
xline(fp, '--k'); grid on;
xlabel('f (Hz)'); ylabel('Fase (rad)');
legend('FIR (fase lineal)', 'IIR (fase no lineal)');
title('Comparacion de fase en la banda de paso');

subplot(3,1,3);
plot(f(idx_v), gdf(idx_v), 'LineWidth', 1.5); hold on;
plot(f(idx_v), gdi(idx_v), 'LineWidth', 1.5);
xline(fp, '--k'); grid on;
xlabel('f (Hz)'); ylabel('\tau_g (muestras)');
legend('FIR (constante = 25)', 'IIR (variable)');
title('Retardo de grupo en la banda de paso');