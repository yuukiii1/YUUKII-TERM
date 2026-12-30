"""Fills site/ for a deploy: docs.html from docs/GUIDE.md, the pictures and the release zip.
Run in the project root after release.py: python site/build.py"""
import glob, html, pathlib, re, shutil

ROOT = pathlib.Path(__file__).resolve().parent.parent
SITE = ROOT / 'site'


def inline(text):
    text = html.escape(text, quote=False)
    text = re.sub(r'`([^`]+)`', r'<code>\1</code>', text)
    text = re.sub(r'\*\*([^*]+)\*\*', r'<b>\1</b>', text)
    return re.sub(r'\[([^\]]+)\]\((https?://[^)]+)\)', r'<a href="\2">\1</a>', text)


def slug(text):
    return re.sub(r'[^a-z0-9]+', '-', text.lower()).strip('-')


def convert(md):
    """The part of Markdown that the guide uses: headings, lists, tables, code blocks, paragraphs."""
    out, lines, i = [], md.split('\n'), 0
    while i < len(lines):
        line = lines[i]
        if line.startswith('```'):
            j = lines.index('```', i + 1)
            out.append('<pre>' + html.escape('\n'.join(lines[i + 1:j])) + '</pre>')
            i = j + 1
        elif line.startswith('#'):
            n = len(line) - len(line.lstrip('#'))
            text = line[n:].strip()
            out.append(f'<h{n} id="{slug(text)}">{inline(text)}</h{n}>')
            i += 1
        elif line.startswith('|'):
            rows = []
            while i < len(lines) and lines[i].startswith('|'):
                rows.append([c.strip() for c in lines[i].strip('|').split('|')])
                i += 1
            head = ''.join(f'<th>{inline(c)}</th>' for c in rows[0])
            body = ''.join('<tr>' + ''.join(f'<td>{inline(c)}</td>' for c in r) + '</tr>' for r in rows[2:])
            out.append(f'<div class="scroll"><table><tr>{head}</tr>{body}</table></div>')
        elif re.match(r'(- |\d+\. )', line):
            tag = 'ul' if line.startswith('- ') else 'ol'
            items = []
            while i < len(lines) and re.match(r'(- |\d+\. )', lines[i]):
                items.append('<li>' + inline(re.sub(r'^(- |\d+\. )', '', lines[i])) + '</li>')
                i += 1
            out.append(f'<{tag}>{"".join(items)}</{tag}>')
        elif line.strip():
            out.append(f'<p>{inline(line)}</p>')
            i += 1
        else:
            i += 1
    return '\n'.join(out)


def run():
    md = (ROOT / 'docs' / 'GUIDE.md').read_text(encoding='utf-8')
    toc = ''.join(f'<a href="#{slug(t)}">{html.escape(t)}</a>' for t in re.findall(r'^## (.+)$', md, re.M))
    page = f'''<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>yuukii guide</title><meta name="description" content="Keys, settings and agent features of the yuukii terminal.">
<link rel="icon" href="mark.svg"><link rel="stylesheet" href="style.css"></head>
<body class="docs"><header class="bar"><a class="name" href="./">yuukii</a><span>guide</span></header>
<nav aria-label="Sections">{toc}</nav>
<main>{convert(md)}</main></body></html>
'''
    (SITE / 'docs.html').write_text(page, encoding='utf-8')
    for f in [ROOT / 'docs/brand/mark.svg', ROOT / 'docs/brand/social.png', *(ROOT / 'docs/shots').glob('*.png')]:
        shutil.copy(f, SITE / f.name)
    zips = glob.glob(str(ROOT / 'dist' / '*.zip'))
    assert zips, 'run release.py first'
    shutil.copy(zips[0], SITE / 'yuukii-win64.zip')
    assert '<h2 id="keys">' in page and '<table>' in page


if __name__ == '__main__':
    run()
    print('site/ is ready')
