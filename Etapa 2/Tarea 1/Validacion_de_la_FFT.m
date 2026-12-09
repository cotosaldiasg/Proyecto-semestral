% Validación de la FFT de la ESP32-S3 contra fft() de MATLAB
txt = fileread('fft_bloque.txt');
xs = regexp(txt, '^x,(\d+),([-\d.]+)', 'tokens', 'lineanchors');
Xs = regexp(txt, '^X,(\d+),([-\d.]+)', 'tokens', 'lineanchors');
x  = cellfun(@(c) str2double(c{2}), xs);   % bloque crudo
Xe = cellfun(@(c) str2double(c{2}), Xs);   % |X[k]| calculado en la ESP32
N = numel(x); fs = 16000;
Xm = abs(fft(x)); Xm = Xm(1:N/2+1);        % referencia
f = (0:N/2)*fs/N;                          % frecuencia de cada bin (Hz)
err = max(abs(Xm - Xe)) / max(Xm);
[~, kp] = max(Xe(2:end));                  % pico sin contar DC
fprintf('N = %d, df = %.3f Hz, error relativo max = %.2e\n', N, fs/N, err);
fprintf('Pico en k = %d, f = %.1f Hz\n', kp, f(kp+1));
plot(f, 20*log10(Xm+eps), 'LineWidth', 2); hold on
plot(f, 20*log10(Xe+eps), '--', 'LineWidth', 1.5); grid on
xlabel('f (Hz)'); ylabel('|X[k]| (dB)');
legend('MATLAB fft()', 'ESP32-S3 (esp-dsp)');
title(sprintf('Validacion FFT, N = %d, error relativo max = %.1e', N, err));