s = serialport("COM3", 921600); configureTerminator(s, "LF"); flush(s);
fs = 16000; N = 1024; f = (0:255) * fs / N;
h = plot(f, zeros(1,256), 'LineWidth', 1.5); ylim([0 300]); grid on
xlabel('f (Hz)'); ylabel('|X[k]|');
while ishandle(h)
  v = str2double(split(readline(s), ","));
  if numel(v) == 258 && ~any(isnan(v))
    set(h, 'YData', v(3:end));
    title(sprintf('f_{pico} = %.1f Hz   (\\Delta f = %.3f Hz)', v(1), fs/N));
    drawnow limitrate
  end
end
clear s