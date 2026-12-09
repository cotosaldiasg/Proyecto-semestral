% Etapa 3 - Tarea 6: Analizador en vivo del sistema integrado (entrada vs. salida)
delete(serialportfind);
s = serialport("COM3", 921600); flush(s);

fs = 16000; N = 1024; f = (0:255) * fs / N;
nom = {'Bypass (sin filtro)', 'FIR Hann (M = 50)', 'IIR Butterworth (N = 6)'};

figure;
h_in  = plot(f, nan(1,256), 'LineWidth', 1.3); hold on;
h_out = plot(f, nan(1,256), 'LineWidth', 1.6);
xline(1000, '--k'); xline(2000, '--k');
xlim([0 4000]); ylim([-40 40]); grid on;
xlabel('f (Hz)'); ylabel('Magnitud (dB)');
legend('Entrada (mic)', 'Salida (parlante)', 'Location', 'northeast');

buf = uint8([]);
while ishandle(h_in)
    n = s.NumBytesAvailable;
    if n > 0
        buf = [buf read(s, n, "uint8")];
        while numel(buf) >= 259
            if buf(1) ~= 255
                buf(1) = [];
            else
                tipo = buf(2);
                modo = buf(3);
                if tipo <= 1 && modo <= 2
                    db = double(buf(4:259)) * 80 / 254 - 40;
                    if tipo == 0, set(h_in, 'YData', db);
                    else,         set(h_out, 'YData', db); end
                    title(sprintf('Sistema integrado — Modo: %s', nom{modo + 1}));
                end
                buf(1:259) = [];
            end
        end
        drawnow limitrate
    end
    pause(0.01)
end
clear s