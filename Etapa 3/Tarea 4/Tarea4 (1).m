% Etapa 3 - Tarea 4: Validacion de atenuacion medida vs. especificada
delete(serialportfind);
s = serialport("COM3", 115200); configureTerminator(s, "LF"); flush(s);

Fs = 16000;
freqs = [500 1000 1500 2000 2500 3000];   % paso, corte y rechazo (Hz)
fs2 = 44100; dur = 2.0; t = (0:1/fs2:dur)';

g_fir_med = nan(size(freqs));
g_iir_med = nan(size(freqs));

for i = 1:numel(freqs)
    f0 = freqs(i);
    fprintf('Probando tono %.0f Hz...\n', f0);
    y = 0.5 * sin(2*pi*f0*t) .* min(1, min(t/0.05, (dur-t)/0.05));
    flush(s); sound(y, fs2); t0 = tic; M = [];
    while toc(t0) < dur
        v = str2double(split(readline(s), ","));
        if numel(v) == 4 && ~any(isnan(v))
            if toc(t0) > 0.5 && toc(t0) < dur - 0.2 && abs(v(1) - f0) < 60
                M(end+1, :) = v(2:3);
            end
        end
    end
    if ~isempty(M)
        g_fir_med(i) = median(M(:,1));
        g_iir_med(i) = median(M(:,2));
    end
    pause(0.4);
end
clear s

% Respuestas teoricas
n = 0:50; wc = 2*pi*1500/Fs;
hd = sin(wc*(n-25))./(pi*(n-25)); hd(26) = wc/pi;
h = hd .* (0.5 - 0.5*cos(2*pi*n/50)); h = h / sum(h);

[N_iir, Wc] = buttord(tan(pi*1000/Fs), tan(pi*2000/Fs), 1, 30, 's');
[C, D] = butter(N_iir, Wc, 's');
[B, A] = bilinear(C, D, 0.5);

[Hf, f] = freqz(h, 1, 2048, Fs);
[Hi, ~] = freqz(B, A, 2048, Fs);
gf_teo = 20*log10(abs(freqz(h, 1, freqs, Fs)) + eps);
gi_teo = 20*log10(abs(freqz(B, A, freqs, Fs)) + eps);

% Tabla comparativa
spec = ["<= 1 dB"; "<= 1 dB"; "transicion"; ">= 30 dB"; ">= 30 dB"; ">= 30 dB"];
T = table(freqs', -gf_teo', -g_fir_med', -gi_teo', -g_iir_med', spec, ...
    'VariableNames', {'f_Hz','FIR_teo_dB','FIR_med_dB','IIR_teo_dB','IIR_med_dB','Espec'});
disp(T)

% Grafico comparativo
figure;
plot(f, 20*log10(abs(Hf)+eps), 'LineWidth', 1.5); hold on;
plot(f, 20*log10(abs(Hi)+eps), 'LineWidth', 1.5);
plot(freqs, g_fir_med, 'o', 'MarkerSize', 8, 'LineWidth', 1.8);
plot(freqs, g_iir_med, 's', 'MarkerSize', 8, 'LineWidth', 1.8);
xline(1000, '--k'); xline(2000, '--k');
yline(-1, ':r'); yline(-30, ':r');
xlim([0 4000]); ylim([-70 5]); grid on;
xlabel('f (Hz)'); ylabel('|H(f)| (dB)');
legend('FIR teorico', 'IIR teorico', 'FIR medido', 'IIR medido', 'Location', 'southwest');
title('Validacion en vivo: atenuacion medida vs. teorica y especificada');