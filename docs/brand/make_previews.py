#!/usr/bin/env python3
"""Generates 12 crisp animated feature preview SVGs for Yuukii's README.

Uses Yuukii's exact 60-30-10 brand palette:
  ink    #101114 (60% bg)
  panel  #181A1F (30% surface)
  flake  #7AA2F7 (10% accent)
  snow   #E8E9ED (primary text)
  frost  #9A9FAA (one consistent grey for muted text)
  ok     #3FD07A
  warn   #FF9F43
  err    #FF5F57
"""
import html
import os

OUT = os.path.dirname(os.path.abspath(__file__))

INK = "#101114"
PANEL = "#181A1F"
LINE = "#252933"
SNOW = "#E8E9ED"
FROST = "#9A9FAA"
FLAKE = "#7AA2F7"
OK = "#3FD07A"
WARN = "#FF9F43"
ERR = "#FF5F57"
FONT = "Cascadia Mono, Consolas, ui-monospace, monospace"

BASE_CSS = f"""
  text {{ font-family: {FONT}; font-size: 13px; fill: {SNOW}; font-variant-numeric: slashed-zero; }}
  .m {{ fill: {FROST}; }}
  .a {{ fill: {FLAKE}; }}
  .ok {{ fill: {OK}; }}
  .w {{ fill: {WARN}; }}
  .e {{ fill: {ERR}; }}
  .b {{ font-weight: 700; }}
  .sm {{ font-size: 11px; }}
  .xs {{ font-size: 10px; }}
  @media (prefers-reduced-motion: reduce) {{
    * {{ animation: none !important; transition: none !important; }}
  }}
"""


def frame(title: str, subtitle: str, body: str, extra_css: str = "", h: int = 230) -> str:
    safe_aria = html.escape(title, quote=True)
    safe_title = html.escape(title)
    safe_sub = html.escape(subtitle)
    return f"""<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 820 {h}" width="820" height="{h}" role="img" aria-label="{safe_aria}">
<defs>
  <linearGradient id="glow" x1="0" y1="0" x2="1" y2="0">
    <stop offset="0%" stop-color="{FLAKE}" stop-opacity="0.0"/>
    <stop offset="50%" stop-color="{FLAKE}" stop-opacity="0.85"/>
    <stop offset="100%" stop-color="{FLAKE}" stop-opacity="0.0"/>
  </linearGradient>
  <linearGradient id="soft" x1="0" y1="0" x2="0" y2="1">
    <stop offset="0%" stop-color="{PANEL}" stop-opacity="1"/>
    <stop offset="100%" stop-color="{INK}" stop-opacity="1"/>
  </linearGradient>
  <filter id="sh" x="-10%" y="-10%" width="120%" height="120%">
    <feDropShadow dx="0" dy="6" stdDeviation="8" flood-color="{FLAKE}" flood-opacity="0.12"/>
  </filter>
</defs>
<style>
{BASE_CSS}
{extra_css}
</style>
<rect x="0" y="0" width="820" height="{h}" fill="{INK}" rx="4"/>
<rect x="1" y="1" width="818" height="{h-2}" fill="none" stroke="{LINE}" rx="4"/>
<rect x="1" y="1" width="818" height="30" fill="{PANEL}" rx="4"/>
<rect x="1" y="29" width="818" height="2" fill="url(#glow)"/>
<text x="16" y="20" class="a b">yuukii</text>
<text x="78" y="20" class="m sm">/ {safe_title}</text>
<text x="804" y="20" text-anchor="end" class="m xs">{safe_sub}</text>
{body}
</svg>
"""


def write(name: str, svg: str):
    path = os.path.join(OUT, name)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(svg)
    print(f"wrote {name} ({len(svg)} B)")


def make_all():
    # 1. Vertical sidebar <-> Top bar tabs
    write("preview-tabs.svg", frame(
        "vertical & top bar tabs",
        "tabs_top toggle · animated switch",
        f"""
        <g class="side-mode">
          <rect x="14" y="42" width="190" height="174" fill="{PANEL}" stroke="{LINE}"/>
          <text x="26" y="64" class="a b sm">SIDEBAR MODE</text>
          <rect x="20" y="74" width="178" height="26" fill="{INK}" stroke="{FLAKE}"/>
          <rect x="22" y="83" width="6" height="6" fill="{OK}"/>
          <text x="36" y="91" class="sm">pwsh · yuukii</text>
          <rect x="20" y="106" width="178" height="26" fill="{PANEL}"/>
          <rect x="22" y="115" width="6" height="6" fill="{WARN}"/>
          <text x="36" y="123" class="m sm">bash · api</text>
          <rect x="20" y="138" width="178" height="26" fill="{PANEL}"/>
          <rect x="22" y="147" width="6" height="6" fill="{OK}"/>
          <text x="36" y="155" class="m sm">wsl · infra</text>
          <text x="26" y="198" class="m xs">+ new shell  ·  drag edge</text>
          <rect x="214" y="42" width="592" height="174" fill="{INK}" stroke="{LINE}"/>
          <text x="232" y="72" class="a">pwsh&gt; </text><text x="282" y="72">git status -sb</text>
          <text x="232" y="96" class="ok">## main...origin/main</text>
          <text x="232" y="120" class="m">vertical list gives full names &amp; per-tab RAM</text>
        </g>
        <g class="top-mode">
          <rect x="14" y="42" width="792" height="28" fill="{PANEL}" stroke="{LINE}"/>
          <rect x="16" y="44" width="154" height="24" fill="{INK}" stroke="{FLAKE}"/>
          <text x="26" y="60" class="sm"><tspan class="ok">■</tspan> pwsh · yuukii ×</text>
          <rect x="176" y="44" width="134" height="24" fill="{PANEL}"/>
          <text x="186" y="60" class="m sm"><tspan class="w">◆</tspan> bash · api</text>
          <rect x="316" y="44" width="134" height="24" fill="{PANEL}"/>
          <text x="326" y="60" class="m sm"><tspan class="ok">■</tspan> wsl · infra</text>
          <text x="466" y="60" class="a sm">+</text>
          <rect x="14" y="76" width="792" height="140" fill="{INK}" stroke="{LINE}"/>
          <text x="32" y="108" class="a">pwsh&gt; </text><text x="82" y="108">git status -sb</text>
          <text x="32" y="132" class="ok">## main...origin/main</text>
          <text x="32" y="156" class="m">top bar mode gives 100% horizontal terminal width</text>
        </g>
        """,
        extra_css="""
          .side-mode { animation: swapA 6s cubic-bezier(0.22,1,0.36,1) infinite; }
          .top-mode  { animation: swapB 6s cubic-bezier(0.22,1,0.36,1) infinite; }
          @keyframes swapA { 0%,44% { opacity:1; transform:translateX(0); } 50%,94% { opacity:0; transform:translateX(-12px); } 100% { opacity:1; transform:translateX(0); } }
          @keyframes swapB { 0%,44% { opacity:0; transform:translateY(-8px); } 50%,94% { opacity:1; transform:translateY(0); } 100% { opacity:0; transform:translateY(-8px); } }
        """
    ))

    # 2. AI Agent HUD & Limits
    write("preview-ai-hud.svg", frame(
        "ai agent hud & limits",
        "claude · codex · agy · live quotas",
        f"""
        <rect x="14" y="42" width="792" height="140" fill="{INK}" stroke="{LINE}"/>
        <rect x="14" y="42" width="792" height="24" fill="{PANEL}"/>
        <text x="26" y="58" class="a sm">✻ Claude Code — refactor auth middleware</text>
        <text x="794" y="58" text-anchor="end" class="w sm pulse">◆ WAITS</text>
        <text x="28" y="92" class="m">&gt; updated auth.ts and added unit tests</text>
        <text x="28" y="116" class="ok">✓ 48/48 tests passed</text>
        <text x="28" y="140" class="w">? apply migration to local dev db? [y/N]</text>
        <rect x="14" y="188" width="792" height="28" fill="{PANEL}" stroke="{LINE}"/>
        <text x="26" y="206" class="m sm">5h</text>
        <rect x="48" y="198" width="90" height="8" fill="{LINE}"/>
        <rect x="48" y="198" width="38" height="8" fill="{OK}" class="bar5"/>
        <text x="146" y="206" class="sm">42% <tspan class="m">(1h27m)</tspan></text>
        <text x="242" y="206" class="m sm">week</text>
        <rect x="280" y="198" width="90" height="8" fill="{LINE}"/>
        <rect x="280" y="198" width="66" height="8" fill="{WARN}"/>
        <text x="378" y="206" class="sm">74% <tspan class="m">(2d11h)</tspan></text>
        <text x="478" y="206" class="m sm">ctx</text>
        <rect x="506" y="198" width="70" height="8" fill="{LINE}"/>
        <rect x="506" y="198" width="24" height="8" fill="{FLAKE}"/>
        <text x="584" y="206" class="sm">34%</text>
        <text x="794" y="206" text-anchor="end" class="a sm">claude  │  account  │  ssh  │  settings</text>
        """,
        extra_css="""
          .pulse { animation: pl 1.8s ease-in-out infinite; }
          .bar5 { animation: grow 3.6s cubic-bezier(0.22,1,0.36,1) infinite alternate; }
          @keyframes pl { 0%,100% { opacity:1; } 50% { opacity:0.45; } }
          @keyframes grow { from { width:26px; } to { width:58px; } }
        """
    ))

    # 3. Live Diff & Ctrl+click Code Panel
    write("preview-diff.svg", frame(
        "live diff & ctrl+click code panel",
        "auto-diff · 8,000 rows · .txt viewer",
        f"""
        <rect x="14" y="42" width="440" height="174" fill="{INK}" stroke="{LINE}"/>
        <text x="28" y="72" class="a">pwsh&gt; </text><text x="78" y="72">git diff --stat</text>
        <text x="28" y="98" class="m">Ctrl+click → <tspan class="a" text-decoration="underline">src/main.blood</tspan></text>
        <text x="28" y="128" class="ok">+ 24  </text><text x="80" y="128" class="e">- 6</text>
        <text x="28" y="160" class="m sm">opens immediately in the right panel</text>
        <text x="28" y="182" class="m sm">no context switch to VS Code</text>
        <g class="panel-in">
          <rect x="466" y="42" width="340" height="174" fill="{PANEL}" stroke="{FLAKE}" filter="url(#sh)"/>
          <text x="480" y="62" class="a sm b">src/main.blood</text>
          <text x="794" y="62" text-anchor="end" class="ok sm">+24 <tspan class="e">-6</tspan></text>
          <rect x="466" y="70" width="340" height="1" fill="{LINE}"/>
          <text x="480" y="92" class="m sm">18</text><text x="506" y="92" class="sm">let cap = 65536u64</text>
          <rect x="472" y="100" width="328" height="20" fill="{OK}" fill-opacity="0.14"/>
          <text x="480" y="114" class="ok sm">19 + if frame_bytes &gt;= cap &#123;</text>
          <rect x="472" y="122" width="328" height="20" fill="{OK}" fill-opacity="0.14"/>
          <text x="480" y="136" class="ok sm">20 +   app.panes[k].streaming = true</text>
          <rect x="472" y="144" width="328" height="20" fill="{ERR}" fill-opacity="0.14"/>
          <text x="480" y="158" class="e sm">21 -   drain_unbounded(rx)</text>
          <text x="480" y="182" class="m sm">22 &#125;</text>
        </g>
        """,
        extra_css="""
          .panel-in { animation: slideIn 4.8s cubic-bezier(0.22,1,0.36,1) infinite; }
          @keyframes slideIn { 0%,10% { opacity:0; transform:translateX(28px); } 22%,84% { opacity:1; transform:translateX(0); } 96%,100% { opacity:0; transform:translateX(20px); } }
        """
    ))

    # 4. Cross-shell ls / lsi navigator
    write("preview-ls.svg", frame(
        "cross-shell ls / lsi navigator",
        "pwsh · cmd · bash · wsl",
        f"""
        <rect x="14" y="42" width="792" height="174" fill="{INK}" stroke="{LINE}"/>
        <text x="28" y="64" class="a b">D:\\Code\\yuukii</text>
        <text x="28" y="84" class="m xs">↑/↓ move  ·  Enter/→ open  ·  Shift+Enter select / run / open .txt in code panel  ·  q exit</text>
        <text x="28" y="114" class="a">  docs/</text>
        <text x="28" y="138" class="a">  sync/</text>
        <rect x="24" y="148" width="420" height="22" fill="{FLAKE}" class="row-move"/>
        <text x="28" y="164" fill="{INK}" class="b row-label">▸ notes.txt   →  Shift+Enter opens in code panel</text>
        <text x="28" y="190" class="m">  yuukii.exe  →  Shift+Enter runs app</text>
        <rect x="468" y="48" width="326" height="162" fill="{PANEL}" stroke="{LINE}" class="txt-prev"/>
        <text x="482" y="68" class="a sm b">notes.txt (code panel)</text>
        <text x="482" y="96" class="m sm">1  release checklist v0.1.4</text>
        <text x="482" y="118" class="ok sm">2  - 63/63 tests passing</text>
        <text x="482" y="140" class="ok sm">3  - ssh &amp; tunnels tab live</text>
        <text x="482" y="162" class="sm">4  - cross-shell ls/lsi done</text>
        """,
        extra_css="""
          .row-move { animation: selRow 4.2s ease-in-out infinite; }
          .txt-prev { animation: revealTxt 4.2s cubic-bezier(0.22,1,0.36,1) infinite; }
          @keyframes selRow { 0%,25% { opacity:0.85; } 50%,85% { opacity:1; } 100% { opacity:0.85; } }
          @keyframes revealTxt { 0%,28% { opacity:0; transform:translateX(14px); } 40%,86% { opacity:1; transform:translateX(0); } 100% { opacity:0; transform:translateX(10px); } }
        """
    ))

    # 5. Dedicated SSH & Tunnels Tab
    write("preview-ssh.svg", frame(
        "dedicated ssh & tunnels tab",
        "~/.ssh/config · tunnels.json · mstsc · cloudflared",
        f"""
        <rect x="14" y="42" width="388" height="142" fill="{PANEL}" stroke="{LINE}"/>
        <text x="28" y="64" class="m sm">ssh servers  (~/.ssh/config)</text>
        <rect x="22" y="76" width="372" height="24" fill="{INK}" stroke="{FLAKE}" class="st1"/>
        <text x="34" y="92" class="sm">⌥ prod-api</text><text x="382" y="92" text-anchor="end" class="ok xs">connect →</text>
        <rect x="22" y="106" width="372" height="24" fill="{INK}" class="st2"/>
        <text x="34" y="122" class="sm">⌥ staging-db</text><text x="382" y="122" text-anchor="end" class="m xs">connect →</text>
        <rect x="22" y="136" width="372" height="24" fill="{INK}" class="st3"/>
        <text x="34" y="152" class="sm">⌥ dev-box</text><text x="382" y="152" text-anchor="end" class="m xs">connect →</text>

        <rect x="418" y="42" width="388" height="142" fill="{PANEL}" stroke="{LINE}"/>
        <text x="432" y="64" class="m sm">rdp &amp; nat tunnels  (tunnels.json)</text>
        <rect x="426" y="76" width="372" height="24" fill="{INK}" class="st1"/>
        <text x="438" y="92" class="sm">↗ office workstation</text><text x="786" y="92" text-anchor="end" class="a xs">rdp</text>
        <rect x="426" y="106" width="372" height="24" fill="{INK}" class="st2"/>
        <text x="438" y="122" class="sm">↗ local forward :8080</text><text x="786" y="122" text-anchor="end" class="a xs">ssh-local</text>
        <rect x="426" y="136" width="372" height="24" fill="{INK}" class="st3"/>
        <text x="438" y="152" class="sm">↗ preview app :3000</text><text x="786" y="152" text-anchor="end" class="a xs">cloudflared</text>

        <rect x="14" y="190" width="792" height="26" fill="{PANEL}" stroke="{LINE}"/>
        <text x="615" y="207" class="m sm">account</text>
        <rect x="678" y="190" width="46" height="26" fill="{FLAKE}"/>
        <text x="701" y="207" text-anchor="middle" fill="{INK}" class="sm b">ssh</text>
        <text x="742" y="207" class="m sm">settings</text>
        """,
        extra_css="""
          .st1 { animation: stg 3.5s ease-out infinite; }
          .st2 { animation: stg 3.5s 0.08s ease-out infinite; }
          .st3 { animation: stg 3.5s 0.16s ease-out infinite; }
          @keyframes stg { 0% { opacity:0.25; transform:translateY(4px); } 16%,90% { opacity:1; transform:translateY(0); } 100% { opacity:0.25; } }
        """
    ))

    # 6. Broadcast Input
    write("preview-broadcast.svg", frame(
        "broadcast input to split panes",
        "Ctrl+Shift+Y · mirror keystrokes",
        f"""
        <rect x="14" y="42" width="254" height="174" fill="{INK}" stroke="{FLAKE}"/>
        <rect x="14" y="42" width="254" height="22" fill="{PANEL}"/>
        <text x="24" y="57" class="a xs b">[BROADCAST] node-1</text>
        <text x="24" y="92" class="sm">$ <tspan class="cmd">git pull --rebase</tspan><tspan class="cur">▋</tspan></text>
        <text x="24" y="118" class="ok sm res">Already up to date.</text>

        <rect x="282" y="42" width="254" height="174" fill="{INK}" stroke="{LINE}"/>
        <rect x="282" y="42" width="254" height="22" fill="{PANEL}"/>
        <text x="292" y="57" class="m xs">node-2</text>
        <text x="292" y="92" class="sm">$ <tspan class="cmd">git pull --rebase</tspan></text>
        <text x="292" y="118" class="ok sm res">Already up to date.</text>

        <rect x="550" y="42" width="256" height="174" fill="{INK}" stroke="{LINE}"/>
        <rect x="550" y="42" width="256" height="22" fill="{PANEL}"/>
        <text x="560" y="57" class="m xs">node-3</text>
        <text x="560" y="92" class="sm">$ <tspan class="cmd">git pull --rebase</tspan></text>
        <text x="560" y="118" class="ok sm res">Already up to date.</text>
        """,
        extra_css="""
          .cur { animation: bl 1s steps(2) infinite; fill:{FLAKE}; }
          .res { animation: rfade 3.6s ease-out infinite; }
          @keyframes bl { 0%,49% { opacity:1; } 50%,100% { opacity:0; } }
          @keyframes rfade { 0%,35% { opacity:0; } 50%,90% { opacity:1; } 100% { opacity:0; } }
        """
    ))

    # 7. Command Palette & Snippets
    write("preview-palette.svg", frame(
        "command palette & snippets",
        "Ctrl+Shift+P · snippets.json · {dir} {branch}",
        f"""
        <rect x="130" y="44" width="560" height="170" fill="{PANEL}" stroke="{FLAKE}" filter="url(#sh)" class="pop"/>
        <rect x="130" y="44" width="560" height="2" fill="{FLAKE}"/>
        <text x="150" y="70" class="a sm b">command palette</text>
        <rect x="148" y="80" width="524" height="28" fill="{INK}" stroke="{LINE}"/>
        <text x="160" y="99" class="sm">&gt; snippet: <tspan class="a">git</tspan>_</text>
        <rect x="148" y="116" width="524" height="26" fill="{FLAKE}"/>
        <text x="160" y="133" fill="{INK}" class="sm b">snippet: git status short</text>
        <text x="660" y="133" text-anchor="end" fill="{INK}" class="xs">run</text>
        <rect x="148" y="146" width="524" height="26" fill="{INK}"/>
        <text x="160" y="163" class="sm">snippet: git log graph</text>
        <text x="660" y="163" text-anchor="end" class="m xs">run</text>
        <rect x="148" y="176" width="524" height="26" fill="{INK}"/>
        <text x="160" y="193" class="sm">ssh: prod-api</text>
        <text x="660" y="193" text-anchor="end" class="m xs">connect</text>
        """,
        extra_css="""
          .pop { transform-origin: 410px 44px; animation: popIn 4s cubic-bezier(0.22,1,0.36,1) infinite; }
          @keyframes popIn { 0%,8% { opacity:0; transform:scale(0.95); } 18%,86% { opacity:1; transform:scale(1); } 98%,100% { opacity:0; transform:scale(0.97); } }
        """
    ))

    # 8. Security: OSC 8 Link Confirm & ClickFix Paste Check
    write("preview-security.svg", frame(
        "osc 8 link confirm & clickfix guard",
        "safe links · suspicious paste warning",
        f"""
        <rect x="34" y="54" width="366" height="150" fill="{PANEL}" stroke="{WARN}" filter="url(#sh)"/>
        <text x="52" y="80" class="w sm b">OSC 8 LINK CHECK</text>
        <text x="52" y="110" class="sm">Open link?</text>
        <text x="52" y="134" class="a sm">https://github.com/yuukiii1/YUUKII-TERM</text>
        <rect x="52" y="156" width="120" height="28" fill="{INK}" stroke="{LINE}"/>
        <text x="112" y="174" text-anchor="middle" class="sm">Open (Enter)</text>
        <rect x="184" y="156" width="120" height="28" fill="{FLAKE}"/>
        <text x="244" y="174" text-anchor="middle" fill="{INK}" class="sm b">Cancel (Esc)</text>

        <rect x="420" y="54" width="366" height="150" fill="{PANEL}" stroke="{ERR}" filter="url(#sh)" class="pulse2"/>
        <text x="438" y="80" class="e sm b">CLICKFIX PASTE GUARD</text>
        <text x="438" y="110" class="sm">Suspicious paste detected:</text>
        <text x="438" y="134" class="e sm">powershell -enc JABj... | iex</text>
        <rect x="438" y="156" width="120" height="28" fill="{INK}" stroke="{ERR}"/>
        <text x="498" y="174" text-anchor="middle" class="e sm">Paste (Enter)</text>
        <rect x="570" y="156" width="120" height="28" fill="{OK}"/>
        <text x="630" y="174" text-anchor="middle" fill="{INK}" class="sm b">Cancel (Esc)</text>
        """,
        extra_css="""
          .pulse2 { animation: warnP 2.4s ease-in-out infinite; }
          @keyframes warnP { 0%,100% { stroke-opacity:1; } 50% { stroke-opacity:0.45; } }
        """
    ))

    # 9. HLSL Shaders, Sliders, 2-tone Snow
    write("preview-fx.svg", frame(
        "hlsl shaders, sliders & motion",
        "12% knob stretch · 0.97 press · 20 fps snow",
        f"""
        <rect x="14" y="42" width="388" height="174" fill="{INK}" stroke="{LINE}"/>
        <rect x="28" y="58" width="4" height="4" fill="{SNOW}" class="fl1"/>
        <rect x="112" y="70" width="3" height="3" fill="{FLAKE}" class="fl2"/>
        <rect x="206" y="54" width="4" height="4" fill="{SNOW}" class="fl3"/>
        <rect x="294" y="66" width="3" height="3" fill="{FLAKE}" class="fl1"/>
        <rect x="358" y="60" width="4" height="4" fill="{SNOW}" class="fl2"/>
        <text x="28" y="114" class="a">gliding cursor</text>
        <rect x="150" y="100" width="44" height="18" fill="{FLAKE}" fill-opacity="0.18"/>
        <rect x="184" y="100" width="10" height="18" fill="{FLAKE}" class="cg"/>
        <text x="28" y="152" class="m sm">red/green command fade · soft blink · crt · spotlight</text>
        <text x="28" y="176" class="m sm">auto-off seasonal snow (Dec 1 – Jan 15)</text>

        <rect x="418" y="42" width="388" height="174" fill="{PANEL}" stroke="{LINE}"/>
        <text x="438" y="72" class="m sm">fade intensity</text>
        <rect x="438" y="88" width="260" height="8" fill="{LINE}"/>
        <rect x="438" y="88" width="180" height="8" fill="{FLAKE}" class="sl-fill"/>
        <rect x="614" y="83" width="12" height="18" fill="{SNOW}" stroke="{FLAKE}" class="knob"/>
        <text x="724" y="96" class="sm">70%</text>

        <rect x="438" y="132" width="348" height="34" fill="{FLAKE}" class="pbtn"/>
        <text x="612" y="154" text-anchor="middle" fill="{INK}" class="sm b">↑ update &amp; install (0.97 press)</text>
        """,
        extra_css="""
          .cg { animation: glide 2.6s cubic-bezier(0.22,1,0.36,1) infinite alternate; }
          .knob { animation: kn 2.8s ease-in-out infinite alternate; }
          .pbtn { transform-origin: 612px 149px; animation: pr 3s ease-out infinite; }
          .fl1 { animation: fall 4s linear infinite; }
          .fl2 { animation: fall 4.8s linear infinite; }
          .fl3 { animation: fall 3.6s linear infinite; }
          @keyframes glide { from { transform:translateX(-40px); } to { transform:translateX(30px); } }
          @keyframes kn { from { transform:translateX(-30px) scaleX(1.12); } to { transform:translateX(20px) scaleX(1); } }
          @keyframes pr { 0%,75%,100% { transform:scale(1); } 82% { transform:scale(0.97); } }
          @keyframes fall { from { transform:translateY(0); opacity:0.8; } to { transform:translateY(52px); opacity:0; } }
        """
    ))

    # 10. Spiral Splits, Zoom & Worktrees
    write("preview-splits.svg", frame(
        "spiral splits, zoom & git worktrees",
        "Ctrl+Shift+D · Ctrl+Shift+Enter · Ctrl+Shift+N",
        f"""
        <rect x="14" y="42" width="446" height="174" fill="{INK}" stroke="{FLAKE}"/>
        <rect x="14" y="42" width="446" height="22" fill="{PANEL}"/>
        <text x="26" y="57" class="a xs b">[ZOOM] main · repo-wt1 (yuukii/wt1)</text>
        <text x="28" y="96" class="ok">pwsh&gt; claude</text>
        <text x="28" y="122" class="m sm">isolated branch &amp; folder per agent</text>
        <text x="28" y="148" class="m sm">zero merge collisions</text>

        <rect x="470" y="42" width="336" height="82" fill="{INK}" stroke="{LINE}"/>
        <text x="484" y="68" class="m sm">pane 2 · dev server</text>
        <text x="484" y="94" class="ok sm">listening on :3000</text>

        <rect x="470" y="134" width="336" height="82" fill="{INK}" stroke="{LINE}"/>
        <text x="484" y="160" class="m sm">pane 3 · tests</text>
        <text x="484" y="186" class="ok sm">63/63 passed</text>
        """
    ))

    # 11. E2EE Sync & Mobile/Linux Web Remote
    write("preview-sync.svg", frame(
        "e2ee sync & mobile / linux remote",
        "sync/server.py · AES-256-CBC · port 8788",
        f"""
        <rect x="20" y="52" width="220" height="150" fill="{PANEL}" stroke="{LINE}"/>
        <text x="36" y="78" class="a sm b">Windows (Yuukii)</text>
        <text x="36" y="106" class="m xs">settings.json</text>
        <text x="36" y="126" class="m xs">snippets.json</text>
        <text x="36" y="146" class="m xs">tunnels.json</text>
        <text x="36" y="176" class="ok xs">AES-256-CBC encrypt</text>

        <text x="282" y="128" text-anchor="middle" class="a">⇄</text>

        <rect x="320" y="52" width="180" height="150" fill="{INK}" stroke="{FLAKE}"/>
        <text x="410" y="78" text-anchor="middle" class="a sm b">sync/server.py</text>
        <text x="410" y="114" text-anchor="middle" class="m xs">Docker self-host</text>
        <text x="410" y="142" text-anchor="middle" class="ok xs">ciphertext only</text>
        <text x="410" y="170" text-anchor="middle" class="m xs">zero telemetry</text>

        <text x="538" y="128" text-anchor="middle" class="a">⇄</text>

        <rect x="576" y="52" width="224" height="150" fill="{PANEL}" stroke="{LINE}"/>
        <text x="592" y="78" class="a sm b">iOS / Android / Linux</text>
        <text x="592" y="106" class="m xs">mobile-remote.py :8788</text>
        <text x="592" y="134" class="sm">$ git status</text>
        <text x="592" y="160" class="ok xs">token-gated web UI</text>
        <text x="592" y="182" class="m xs">native macOS: coming soon</text>
        """
    ))

    # 12. 41 Themes, Oh My Posh & Bundled Fastfetch
    write("preview-themes.svg", frame(
        "41 wcag themes, oh my posh & fastfetch",
        "bundled zero-install tools · live switch",
        f"""
        <rect x="20" y="50" width="150" height="66" fill="#101114" stroke="{FLAKE}"/>
        <text x="34" y="78" class="a sm b">yuukii</text><text x="34" y="98" class="m xs">contrast ≥ 4.5</text>

        <rect x="180" y="50" width="150" height="66" fill="#1a1b26" stroke="#7aa2f7"/>
        <text x="194" y="78" fill="#7aa2f7" class="sm b">tokyo night</text><text x="194" y="98" fill="#9aa5ce" class="xs">bundled</text>

        <rect x="340" y="50" width="150" height="66" fill="#1e1e2e" stroke="#cba6f7"/>
        <text x="354" y="78" fill="#cba6f7" class="sm b">catppuccin</text><text x="354" y="98" fill="#a6adc8" class="xs">bundled</text>

        <rect x="500" y="50" width="150" height="66" fill="#282828" stroke="#fabd2f"/>
        <text x="514" y="78" fill="#fabd2f" class="sm b">gruvbox</text><text x="514" y="98" fill="#d5c4a1" class="xs">bundled</text>

        <rect x="660" y="50" width="140" height="66" fill="#f6f8fa" stroke="#0969da"/>
        <text x="674" y="78" fill="#0969da" class="sm b">github light</text><text x="674" y="98" fill="#57606a" class="xs">OS sync</text>

        <rect x="20" y="130" width="780" height="82" fill="{PANEL}" stroke="{LINE}"/>
        <text x="36" y="158" class="a sm b">bundled in installer &amp; zip:</text>
        <text x="36" y="184" class="sm"><tspan class="ok">✓</tspan> fastfetch.exe   <tspan class="ok">✓</tspan> oh-my-posh.exe   <tspan class="ok">✓</tspan> lua55.dll   <tspan class="ok">✓</tspan> omp-cache.ps1 (~5 ms prompt init)</text>
        """
    ))


if __name__ == "__main__":
    make_all()
