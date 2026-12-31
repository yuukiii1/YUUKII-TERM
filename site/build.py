"""Builds site/ for deploy:
- Extracts the exact 32-frame 3D ASCII fastfetch logo from fetch.blood -> site/frames.js
- Renders site/docs.html from docs/GUIDE.md
- Copies brand SVGs, fresh screenshots, portable zip, and custom native installer
Run in the project root after release.py: python site/build.py
"""
import glob
import html
import json
import pathlib
import re
import shutil

ROOT = pathlib.Path(__file__).resolve().parent.parent
SITE = ROOT / "site"


def inline(text):
    text = html.escape(text, quote=False)
    text = re.sub(r"`([^`]+)`", r"<code>\1</code>", text)
    text = re.sub(r"\*\*([^*]+)\*\*", r"<b>\1</b>", text)
    return re.sub(r"\[([^\]]+)\]\((https?://[^)]+)\)", r'<a href="\2">\1</a>', text)


def slug(text):
    return re.sub(r"[^a-z0-9]+", "-", text.lower()).strip("-")


def convert(md):
    out, lines, i = [], md.split("\n"), 0
    while i < len(lines):
        line = lines[i]
        if line.startswith("```"):
            j = lines.index("```", i + 1)
            out.append("<pre>" + html.escape("\n".join(lines[i + 1 : j])) + "</pre>")
            i = j + 1
        elif line.startswith("#"):
            n = len(line) - len(line.lstrip("#"))
            text = line[n:].strip()
            out.append(f'<h{n} id="{slug(text)}">{inline(text)}</h{n}>')
            i += 1
        elif line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip() for c in lines[i].strip("|").split("|")])
                i += 1
            head = "".join(f"<th>{inline(c)}</th>" for c in rows[0])
            body = "".join(
                "<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>"
                for r in rows[2:]
            )
            out.append(f'<div class="scroll"><table><tr>{head}</tr>{body}</table></div>')
        elif re.match(r"(- |\d+\. )", line):
            tag = "ul" if line.startswith("- ") else "ol"
            items = []
            while i < len(lines) and re.match(r"(- |\d+\. )", lines[i]):
                items.append("<li>" + inline(re.sub(r"^(- |\d+\. )", "", lines[i])) + "</li>")
                i += 1
            out.append(f'<{tag}>{"".join(items)}</{tag}>')
        elif line.strip():
            out.append(f"<p>{inline(line)}</p>")
            i += 1
        else:
            i += 1
    return "\n".join(out)


def extract_frames():
    src = (ROOT / "fetch.blood").read_text(encoding="utf-8")
    m = re.search(r"\$frames = @'\r?\n(.*?)\r?\n'@", src, re.S)
    assert m, "Could not find $frames in fetch.blood"
    raw_frames = [f for f in m.group(1).split("\n~\n") if f.strip()]
    js = "window.YUUKII_FRAMES = " + json.dumps(raw_frames) + ";\n"
    (SITE / "frames.js").write_text(js, encoding="utf-8")
    print(f"Extracted {len(raw_frames)} ASCII frames -> site/frames.js")


def extract_splash():
    import sys
    brand_dir = str(ROOT / "docs" / "brand")
    if brand_dir not in sys.path:
        sys.path.insert(0, brand_dir)
    import make as brand  # noqa: E402
    rects = [
        [x0, x1, y0, y1, piece_idx]
        for piece_idx, piece in enumerate(brand.PIECES)
        for x0, x1, y0, y1 in piece
    ]
    ink, flakes, width = brand.word()
    word_rows = [
        "".join("#" if (x, y) in ink else "o" if (x, y) in flakes else "." for x in range(width))
        for y in range(10)
    ]
    js = "window.YUUKII_SPLASH = " + json.dumps({"rects": rects, "word": word_rows, "wordW": width}) + ";\n"
    (SITE / "splash-data.js").write_text(js, encoding="utf-8")
    print(f"Extracted {len(rects)} splash rects + {len(word_rows)} word rows -> site/splash-data.js")


def run():
    extract_frames()
    extract_splash()
    md = (ROOT / "docs" / "GUIDE.md").read_text(encoding="utf-8")
    toc = "".join(
        f'<a href="#{slug(t)}">{html.escape(t)}</a>'
        for t in re.findall(r"^## (.+)$", md, re.M)
    )
    page = f"""<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>yuukii guide</title><meta name="description" content="Keys, settings and agent features of the yuukii terminal.">
<link rel="icon" href="mark.svg"><link rel="stylesheet" href="style.css"><script defer src="/_vercel/insights/script.js"></script></head>
<body class="docs"><header class="bar"><a class="name" href="./">yuukii</a><span>guide</span><span class="end"><a href="./">back to terminal</a></span></header>
<nav aria-label="Sections">{toc}</nav>
<main>{convert(md)}</main></body></html>
"""
    (SITE / "docs.html").write_text(page, encoding="utf-8")
    for f in [
        ROOT / "docs/brand/mark.svg",
        ROOT / "docs/brand/social.png",
        *(ROOT / "docs/shots").glob("*.png"),
    ]:
        shutil.copy(f, SITE / f.name)
    zips = sorted(glob.glob(str(ROOT / "dist" / "*.zip")))
    if zips:
        shutil.copy(zips[-1], SITE / "yuukii-win64.zip")
    installers = sorted(glob.glob(str(ROOT / "dist" / "*installer*.exe")))
    if installers:
        shutil.copy(installers[-1], SITE / "yuukii-installer-win64.exe")
    assert '<h2 id="keys">' in page and "<table>" in page


if __name__ == "__main__":
    run()
    print("site/ is ready")
