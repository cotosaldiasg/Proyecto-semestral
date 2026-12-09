delete(serialportfind);
s = serialport("COM3", 921600); configureTerminator(s, "LF"); flush(s);
nom = {'C','C#','D','D#','E','F','F#','G','G#','A','A#','B'};
nn = @(m) sprintf('%s%d', nom{mod(m,12)+1}, floor(m/12)-1);
mid = [60 62 64 65 67 69 71 72];
R = 3; seq = repmat(mid, 1, R); seq = seq(randperm(numel(seq)));
fs2 = 44100; dur = 1.5; t = (0:1/fs2:dur)';
det = zeros(size(seq)); ferr = zeros(size(seq)); cerr = zeros(size(seq));
figure; axis off; ht = text(0.5, 0.5, '', 'FontSize', 28, 'HorizontalAlignment', 'center');
xlim([0 1]); ylim([0 1]);
for i = 1:numel(seq)
  f0 = 440 * 2^((seq(i)-69)/12);
  y = 0.5 * sin(2*pi*f0*t) .* min(1, min(t/0.05, (dur-t)/0.05));
  flush(s); sound(y, fs2); t0 = tic; M = [];
  while toc(t0) < dur
    v = str2double(split(readline(s), ","));
    if numel(v) == 4 && ~any(isnan(v))
      if v(1) >= 0, det_txt = sprintf('%s (%+.0f cents)', nn(v(1)), v(3)); else, det_txt = '--'; end
      ht.String = sprintf('Esperada: %s\nDetectada: %s', nn(seq(i)), det_txt);
      drawnow limitrate
      if toc(t0) > 0.5 && toc(t0) < dur - 0.2, M(end+1,:) = v; end
    end
  end
  M = M(M(:,1) >= 0, :);
  if isempty(M), det(i) = -1;
  else
    det(i) = mode(M(:,1)); sel = M(:,1) == det(i);
    ferr(i) = median(M(sel,2)) - f0;
    cerr(i) = 1200 * log2(median(M(sel,2)) / f0);
  end
  pause(0.5);
end
ok = det == seq;
fprintf('\nExactitud: %d/%d = %.1f %%\n', sum(ok), numel(seq), 100*mean(ok));
fprintf('Error medio de frecuencia (solo aciertos): %.2f Hz, %.1f cents\n', mean(abs(ferr(ok))), mean(abs(cerr(ok))));
T = table((1:numel(seq))', arrayfun(nn, seq)', arrayfun(@(m) string(nn(max(m,0))), det)', ok', ...
  'VariableNames', {'n','esperada','detectada','ok'}); disp(T)
figure; plot(seq, 'o', 'MarkerSize', 9); hold on; plot(det, 'x', 'MarkerSize', 9, 'LineWidth', 1.5);
grid on; xlabel('prueba'); ylabel('nota MIDI'); legend('esperada', 'detectada');
title(sprintf('Exactitud %.1f %%', 100*mean(ok)));
clear s