"""Writes fetch.blood: the script that shows the mark of snow, turning in 3D, beside the fastfetch text.
Run after make.py when the grid changes."""
import math
import pathlib
import re

root = pathlib.Path(__file__).resolve().parents[2]
text = (root / 'brand.blood').read_text(encoding='utf-8')
rects = [tuple(map(int, m)) for m in re.findall(r'=> \((\d+)u64, (\d+)u64, (\d+)u64, (\d+)u64, \d+u64\)', text)]
assert len(rects) == 25, 'the grid in brand.blood changed'

WIDE, HIGH = 24, 26          # units of the grid
COLS, ROWS, FRAMES = 34, 18, 32
DEEP = 4.0                   # thickness of the slab
STEP = 0.25


def filled(x, y):
    return any(l <= x < r + 1 and t <= y < b + 1 for l, r, t, b in rects)


def frame(turn):
    c, s = math.cos(turn), math.sin(turn)
    face = '@' if abs(c) > 0.85 else '#' if abs(c) > 0.5 else '%'
    reach = math.hypot(WIDE, DEEP) / 2
    rows = [[' '] * COLS for _ in range(ROWS)]
    for col in range(COLS):
        sx = ((col + 0.5) / COLS - 0.5) * WIDE * 1.04
        # A turn about the upright axis: each column is one ray through the slab, the same for all rows.
        ray, outside = [], True
        d = -reach
        while d <= reach:
            x, z = sx * c - d * s, sx * s + d * c
            inside = abs(z) <= DEEP / 2 and abs(x) <= WIDE / 2
            if inside:
                ray.append((x + WIDE / 2, outside))
            outside = abs(z) > DEEP / 2
            d += STEP
        for row in range(ROWS):
            ys = [(row + k) * HIGH / ROWS for k in (0.3, 0.7)]
            for x, front in ray:
                if any(filled(x, y) for y in ys):
                    rows[row][col] = face if front else ':'
                    break
    return '\n'.join(''.join(r) for r in rows)


frames = [frame(2 * math.pi * i / FRAMES) for i in range(FRAMES)]
assert set(frames[0]) <= set(' @\n'), 'the front view must be flat'
assert any(':' in f for f in frames), 'a turned view must show a side'
assert not any("'" in f for f in frames)

script = r'''param([switch]$Still)
$e = [char]27
$frames = @'
@FRAMES@
'@ -split '\r?\n~\r?\n'
$info = if (Get-Command fastfetch -ErrorAction SilentlyContinue) { @(fastfetch --logo none --pipe false) } else { @('fastfetch is not installed: winget install fastfetch') }
$size = $Host.UI.RawUI.WindowSize
$rows = [Math]::Max(@ROWS@, $info.Count)
if ($size.Width -lt 72) { $info; return }
# Side faces are darker than the front, so that the depth shows.
function Get-Logo($i) { @($frames[$i] -split '\r?\n' | ForEach-Object { "$e[94m" + ($_ -replace '(:+)', "$e[34m`$1$e[94m") + "$e[0m" }) }
$logo = Get-Logo 0
Write-Host -NoNewline "$e[?7l"
for ($r = 0; $r -lt $rows; $r++) {
  $left = if ($r -lt @ROWS@) { $logo[$r] } else { '' }
  Write-Host "$left$e[@TEXT@G$($info[$r])"
}
Write-Host -NoNewline "$e[?7h"
# It turns until a key is pressed (the key stays for the prompt) or for 20 seconds. Not when the lines do not fit.
if ($Still -or $rows -ge $size.Height -or [Console]::IsInputRedirected) { return }
$views = @(0..(@COUNT@ - 1) | ForEach-Object { (Get-Logo $_) -join "`r`n" })
try {
  Write-Host -NoNewline "$e[?25l$e[$($rows)A"
  $clock = [Diagnostics.Stopwatch]::StartNew()
  while (-not [Console]::KeyAvailable -and $clock.Elapsed.TotalSeconds -lt 20) {
    $i = [int][Math]::Floor($clock.Elapsed.TotalMilliseconds / 90) % @COUNT@
    Write-Host -NoNewline "$($views[$i])`r$e[@BACK@A"
    Start-Sleep -Milliseconds 45
  }
} finally {
  Write-Host -NoNewline "$($views[0])`r$e[@DOWN@$e[?25h"
  if ($rows -le @ROWS@) { Write-Host }
}
'''
script = (script.replace('@FRAMES@', '\n~\n'.join(frames)).replace('@COUNT@', str(FRAMES)).replace('@TEXT@', str(COLS + 4))
          .replace('@BACK@', str(ROWS - 1)))
# Back to the line below the whole block.
script = script.replace('$e[@DOWN@', "$(if ($rows -gt @ROWS@) { \"$e[$($rows - @ROWS@ + 1)B\" })").replace('@ROWS@', str(ROWS))
assert '"#' not in script
out = 'namespace yuukii\n\n// Made by docs/brand/spin.py. Change it there.\n\n/// The PowerShell script of fast fetch: the mark turns in 3D beside the `fastfetch` text.\npub const FETCH_PS1: str = r#"' + script + '"#\n'
(root / 'fetch.blood').write_text(out, encoding='utf-8', newline='\n')
print(frames[0]); print(frames[5]); print(len(script), 'characters')
