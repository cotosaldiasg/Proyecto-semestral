delete(serialportfind);
s = serialport("COM3", 921600); flush(s);
fs = 16000; N = 1024; H = 256; W = 640;
f = (0:255) * fs / N; t = (-W+1:0) * H / fs;
S = zeros(256, W);
img = imagesc(t, f, S, [0 254]); axis xy; colormap(jet);
c = colorbar; c.Ticks = [0 127 254]; c.TickLabels = {'-40','0','40'}; c.Label.String = 'dB';
xlabel('t (s)'); ylabel('f (Hz)');
title(sprintf('STFT: N = %d, hop = %d, \\Deltaf = %.3f Hz, \\Deltat = %.0f ms', N, H, fs/N, 1000*H/fs));
fs2 = 44100; tc = 0:1/fs2:10;
sound(0.5 * chirp(tc, 200, 10, 3800, 'linear'), fs2);
t0 = tic;
buf = uint8([]);
while ishandle(img) && toc(t0) < 10
  n = s.NumBytesAvailable;
  if n > 0
    buf = [buf read(s, n, "uint8")];
    while numel(buf) >= 257
      if buf(1) ~= 255
        buf(1) = [];
      else
        S = [S(:,2:end) double(buf(2:257))'];
        buf(1:257) = [];
      end
    end
    set(img, 'CData', S); drawnow limitrate
  end
  pause(0.01)
end
clear s