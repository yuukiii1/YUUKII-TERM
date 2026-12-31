"""Generates animated GitHub README SVGs directly from docs/brand/make.py.
Exact Yuukii palette: Ink #101114, Panel #181A1F, Line #262932, Snow #E8E9ED,
Frost #9A9FAA, Flake #7AA2F7, Added #5FD38D, Removed #F7768E.
"""
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import make as brand  # noqa: E402

INK = "#101114"
PANEL = "#181A1F"
LINE = "#262932"
SNOW = "#E8E9ED"
FROST = "#9A9FAA"
FLAKE = "#7AA2F7"
ADDED = "#5FD38D"
REMOVED = "#F7768E"
WARN = "#E5C07B"


def build_hero():
    W, H = 960, 260
    step, dot = 5, 4
    ox, oy = 68, 66
    stroke_rects = []
    for (x, y) in sorted(brand.mark):
        stroke_rects.append(
            f'<rect x="{ox + x*step}" y="{oy + y*step}" width="{dot}" height="{dot}" fill="{SNOW}"/>'
        )
    flake_rects = []
    for i, (fx, fy) in enumerate(brand.FLAKES):
        delay = f"{i * 0.18:.2f}s"
        cells = []
        for dx, dy in ((0, 0), (1, 0), (2, 1), (3, 1)):
            cells.append(
                f'<rect x="{ox + (fx + dx)*step}" y="{oy + (fy + dy)*step}" width="{dot}" height="{dot}" fill="{FLAKE}"/>'
            )
        flake_rects.append(f'<g class="flake" style="animation-delay:{delay}">{"".join(cells)}</g>')

    # Wordmark in square dots (step 7, dot 6)
    ink_w, flakes_w, _ = brand.word()
    wox, woy, ws, wd = 250, 74, 8, 6
    wm = []
    for (x, y) in sorted(ink_w):
        wm.append(f'<rect x="{wox + x*ws}" y="{woy + y*ws}" width="{wd}" height="{wd}" fill="{SNOW}"/>')
    for (x, y) in sorted(flakes_w):
        wm.append(f'<rect x="{wox + x*ws}" y="{woy + y*ws}" width="{wd}" height="{wd}" fill="{FLAKE}" class="pulse"/>')

    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}" role="img" aria-label="yuukii - cleared for takeoff. no TERMINAL delay.">
  <style>
    .mono {{ font-family: "Cascadia Mono", "JetBrains Mono", ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; }}
    .flake {{ animation: fall 2.4s steps(3, end) infinite; }}
    .pulse {{ animation: twinkle 2.4s ease-in-out infinite; }}
    .cursor {{ animation: blink 1.1s steps(1, end) infinite; }}
    @keyframes fall {{
      0%   {{ transform: translateY(0px); opacity: 1; }}
      65%  {{ transform: translateY(10px); opacity: 0.92; }}
      100% {{ transform: translateY(0px); opacity: 1; }}
    }}
    @keyframes twinkle {{
      0%, 100% {{ opacity: 1; }}
      50% {{ opacity: 0.45; }}
    }}
    @keyframes blink {{
      0%, 49% {{ opacity: 1; }}
      50%, 100% {{ opacity: 0; }}
    }}
  </style>
  <rect width="{W}" height="{H}" fill="{INK}"/>
  <rect x="0.5" y="0.5" width="{W-1}" height="{H-1}" fill="none" stroke="{LINE}"/>
  <rect x="0" y="0" width="{W}" height="2" fill="{FLAKE}"/>

  <!-- Top chrome strip -->
  <rect x="1" y="2" width="{W-2}" height="30" fill="{PANEL}"/>
  <line x1="0" y1="32" x2="{W}" y2="32" stroke="{LINE}"/>
  <text x="20" y="21" class="mono" font-size="12" fill="{SNOW}">yuukii</text>
  <text x="80" y="21" class="mono" font-size="12" fill="{FROST}">0.1.4  ·  windows 11  ·  macOS coming soon</text>
  <text x="{W-92}" y="21" class="mono" font-size="12" fill="{WARN}">─</text>
  <text x="{W-62}" y="21" class="mono" font-size="12" fill="{ADDED}">□</text>
  <text x="{W-32}" y="21" class="mono" font-size="12" fill="{REMOVED}">×</text>

  <!-- Animated mark & dot wordmark -->
  <g>{"".join(stroke_rects)}</g>
  <g>{"".join(flake_rects)}</g>
  <g>{"".join(wm)}</g>

  <!-- Tagline -->
  <text x="250" y="186" class="mono" font-size="16" fill="{SNOW}">cleared for takeoff. no <tspan fill="{FLAKE}" font-weight="700">TERMINAL</tspan> delay.</text>
  <text x="250" y="210" class="mono" font-size="13" fill="{FROST}" opacity="0.86">native windows terminal · splits, live diff, ssh, snippets, optional ai hud.</text>
  <rect x="852" y="198" width="8" height="14" fill="{FLAKE}" class="cursor"/>

  <!-- Bottom status bar -->
  <rect x="1" y="{H-29}" width="{W-2}" height="28" fill="{PANEL}"/>
  <line x1="0" y1="{H-29}" x2="{W}" y2="{H-29}" stroke="{LINE}"/>
  <text x="20" y="{H-11}" class="mono" font-size="11.5" fill="{ADDED}">■</text>
  <text x="34" y="{H-11}" class="mono" font-size="11.5" fill="{SNOW}">pwsh</text>
  <text x="80" y="{H-11}" class="mono" font-size="11.5" fill="{FLAKE}">⌘</text>
  <text x="94" y="{H-11}" class="mono" font-size="11.5" fill="{SNOW}">ssh</text>
  <text x="130" y="{H-11}" class="mono" font-size="11.5" fill="{WARN}">◆</text>
  <text x="144" y="{H-11}" class="mono" font-size="11.5" fill="{SNOW}">ls/lsi</text>
  <text x="{W-220}" y="{H-11}" class="mono" font-size="11.5" fill="{ADDED}">+42</text>
  <text x="{W-182}" y="{H-11}" class="mono" font-size="11.5" fill="{REMOVED}">-9</text>
  <text x="{W-148}" y="{H-11}" class="mono" font-size="11.5" fill="{LINE}">│</text>
  <text x="{W-132}" y="{H-11}" class="mono" font-size="11.5" fill="{FROST}">ctrl+shift+p</text>
</svg>
'''
    out = HERE / "readme-hero.svg"
    out.write_text(svg, encoding="utf-8")
    print(f"Wrote {out} ({out.stat().st_size} bytes)")


def build_divider():
    W, H = 960, 18
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">
  <line x1="0" y1="9" x2="{W}" y2="9" stroke="{LINE}" stroke-width="1"/>
  <rect x="{W//2 - 22}" y="7" width="4" height="4" fill="{SNOW}"/>
  <rect x="{W//2 - 10}" y="7" width="4" height="4" fill="{FLAKE}"/>
  <rect x="{W//2 + 6}" y="7" width="4" height="4" fill="{FLAKE}"/>
  <rect x="{W//2 + 18}" y="7" width="4" height="4" fill="{SNOW}"/>
</svg>
'''
    out = HERE / "readme-divider.svg"
    out.write_text(svg, encoding="utf-8")
    print(f"Wrote {out} ({out.stat().st_size} bytes)")


if __name__ == "__main__":
    build_hero()
    build_divider()
