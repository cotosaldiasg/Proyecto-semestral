delete(serialportfind);
s = serialport("COM3", 921600); configureTerminator(s, "LF"); flush(s);
fs = 16000; N = 1024; f = (0:255) * fs / N;
nom = {'Rectangular', 'Hann', 'Hamming'};
for m = 1:3, h(m) = plot(f, nan(1,256), 'LineWidth', 1.5); hold on; end
ylim([-60 50]); grid on; legend(nom); xlabel('f (Hz)'); ylabel('|X[k]| (dB)');
while ishandle(h(1))
  v = str2double(split(readline(s), ","));
  if numel(v) == 259 && ~any(isnan(v))
    m = v(1) + 1;
    set(h(m), 'YData', 20*log10(v(4:end) + eps));
    title(sprintf('%s: f_{pico} = %.1f Hz', nom{m}, v(2)));
    drawnow limitrate
  end
end
clear s