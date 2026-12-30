"""Draws the Yuukii brand from one grid: the SVG and PNG files, the icon and ../../brand.blood.

Run in the project root: python docs/brand/make.py
"""
import io, struct, zlib

INK, SNOW, ACCENT = '#101114', '#E8E9ED', '#7AA2F7'

# The mark is 24 by 26 dots. Strokes are (x0, x1, y0, y1), ends included.
STROKES = [
    (4, 19, 0, 1),                                    # top bar
    (11, 12, 2, 13),                                  # centre stroke of the rain
    (1, 22, 4, 5), (1, 2, 6, 7), (21, 22, 6, 7),      # the cover and its two ends
    (4, 19, 16, 17), (5, 19, 20, 21), (4, 19, 24, 25), (18, 19, 18, 23),  # the broom below
]
# The four drops of the rain are the four flakes: top left corner of each.
FLAKES = [(5, 8), (5, 11), (15, 8), (15, 11)]

mark = {(x, y) for x0, x1, y0, y1 in STROKES for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)}


def flake_cells(fall=0):
    return {(x + dx, y + dy + fall) for x, y in FLAKES for dx, dy in ((0, 0), (1, 0), (2, 1), (3, 1))}


# The wordmark: dot letters on 10 rows (ascender 0-1, body 2-7, descender 8-9).
GLYPHS = {
    'y': (2, ['#...#', '#...#', '#...#', '#...#', '#...#', '.####', '....#', '.###.']),
    'u': (2, ['#...#', '#...#', '#...#', '#...#', '#...#', '.####']),
    'k': (0, ['#....', '#....', '#....', '#..#.', '#.#..', '##...', '#.#..', '#..#.']),
    'i': (2, ['#', '#', '#', '#', '#', '#']),
}


def word():
    ink, flakes, x = set(), set(), 0
    for c in 'yuukii':
        top, rows = GLYPHS[c]
        for r, row in enumerate(rows):
            ink |= {(x + i, top + r) for i, p in enumerate(row) if p == '#'}
        if c == 'i':
            flakes.add((x, 0))  # the dot of each i is a flake
        x += len(rows[0]) + 2
    return ink, flakes, x - 2


# The splash builds the mark as falling pieces, listed from the lowest one. A piece is one or more rectangles.
PIECES = [
    [(4, 11, 24, 25)], [(12, 19, 24, 25)],
    [(18, 19, 20, 23), (14, 17, 20, 21)], [(5, 13, 20, 21)],
    [(18, 19, 18, 19), (12, 19, 16, 17)], [(4, 11, 16, 17)],
    [(11, 12, 6, 13)],
] + [[(x, x + 1, y, y), (x + 2, x + 3, y + 1, y + 1)] for x, y in sorted(FLAKES, key=lambda f: -f[1])] + [
    [(1, 6, 4, 5), (1, 2, 6, 7)], [(17, 22, 4, 5), (21, 22, 6, 7)], [(7, 16, 4, 5)],
    [(4, 10, 0, 1)], [(11, 19, 0, 1), (11, 12, 2, 3)],
]


def splash_data():
    cells = [(x, y) for p in PIECES for x0, x1, y0, y1 in p for x in range(x0, x1 + 1) for y in range(y0, y1 + 1)]
    assert len(cells) == len(set(cells)) and set(cells) == mark | flake_cells(), 'the pieces are not the mark'
    rects = [(x0, x1, y0, y1, n) for n, p in enumerate(PIECES) for x0, x1, y0, y1 in p]
    ink, flakes, width = word()
    rows = [''.join('#' if (x, y) in ink else 'o' if (x, y) in flakes else '.' for x in range(width)) for y in range(10)]
    out = ['', '/// The pieces of the splash, lowest first: (left, right, top, bottom, piece). Pieces 7 to 10 are the flakes.',
           f'pub const RECTS: u64 = {len(rects)}u64', '', 'fn piece_rect(i: u64) -> (u64, u64, u64, u64, u64) {', '    match i {']
    out += [f'        {i}u64 => ({a}u64, {b}u64, {c}u64, {d}u64, {n}u64),' for i, (a, b, c, d, n) in enumerate(rects[:-1])]
    a, b, c, d, n = rects[-1]
    out += [f'        _ => ({a}u64, {b}u64, {c}u64, {d}u64, {n}u64),', '    }', '}', '',
            f'/// The name in dot letters, {width} wide: `#` ink, `o` flake.',
            f'pub const WORD_W: u64 = {width}u64', '', 'fn word_row(i: u64) -> str {', '    match i {']
    out += [f'        {i}u64 => "{r}",' for i, r in enumerate(rows[:-1])]
    out += [f'        _ => "{rows[-1]}",', '    }', '}', '']
    return out


def layers(at_x, at_y, scale, cells, color):
    return [(at_x + x * scale, at_y + y * scale, scale, color) for x, y in sorted(cells)]


def mark_at(x, y, s, ink=SNOW, flake=ACCENT):
    return layers(x, y, s, mark, ink) + layers(x, y, s, flake_cells(), flake)


def bold(cells):
    """Each pixel of a letter as 2 by 2 dots: the letters get the stroke weight of the mark."""
    return {(2 * x + dx, 2 * y + dy) for x, y in cells for dx in (0, 1) for dy in (0, 1)}


def word_at(x, y, s):
    ink, flakes, _ = word()
    ink, flakes = bold(ink), bold(flakes)
    return layers(x, y, s, ink, SNOW) + layers(x, y, s, flakes, ACCENT)


def svg(path, w, h, squares, gap):
    out = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img" aria-label="Yuukii">',
           f'<rect width="{w}" height="{h}" fill="{INK}"/>']
    out += [f'<rect x="{x}" y="{y}" width="{s * (1 - gap):g}" height="{s * (1 - gap):g}" fill="{c}"/>' for x, y, s, c in squares]
    io.open(path, 'w', encoding='utf-8', newline='\n').write('\n'.join(out + ['</svg>', '']))


def rgb(c):
    return bytes.fromhex(c[1:])


def png_bytes(w, h, squares, gap):
    px = [bytearray(rgb(INK) * w) for _ in range(h)]
    for x, y, s, c in squares:
        d = max(1, round(s * (1 - gap)))
        for j in range(round(y), min(h, round(y) + d)):
            for i in range(round(x), min(w, round(x) + d)):
                px[j][3 * i:3 * i + 3] = rgb(c)

    def chunk(t, data):
        return struct.pack('>I', len(data)) + t + data + struct.pack('>I', zlib.crc32(t + data))

    raw = b''.join(b'\x00' + bytes(r) for r in px)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
            + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def save(name, w, h, squares, gap=0.18):
    svg(f'docs/brand/{name}.svg', w, h, squares, gap)
    io.open(f'docs/brand/{name}.png', 'wb').write(png_bytes(w, h, squares, gap))


def icon(path):
    """Solid squares for small sizes: at 16 to 64 px a gap only makes grey."""
    images = [(n, png_bytes(n, n, mark_at((n - 24 * (n // 28)) // 2, (n - 26 * (n // 28)) // 2, n // 28), 0))
              for n in (32, 48, 64, 128, 256)]
    head, body, at = struct.pack('<HHH', 0, 1, len(images)), b'', 6 + 16 * len(images)
    for n, data in images:
        head += struct.pack('<BBBBHHII', n % 256, n % 256, 0, 0, 1, 24, len(data), at)
        at += len(data)
        body += data
    io.open(path, 'wb').write(head + body)


def braille(cells, w=24, h=28):
    """Cells of 2 by 4 dots as braille characters."""
    bits = {(0, 0): 1, (0, 1): 2, (0, 2): 4, (1, 0): 8, (1, 1): 16, (1, 2): 32, (0, 3): 64, (1, 3): 128}
    return [''.join(chr(0x2800 + sum(b for (dx, dy), b in bits.items() if (x + dx, y + dy) in cells))
                    for x in range(0, w, 2)) for y in range(0, h, 4)]


def blood():
    rows = braille(mark)
    falls = [braille(flake_cells(f)) for f in range(3)]
    out = ['namespace yuukii', '',
           '// Made by docs/brand/make.py. Change the grid there.', '',
           '/// The Yuukii mark in braille dots: the kanji for snow, 12 by 7 characters. The flakes are a second layer.',
           'pub const SNOW_ROWS: u64 = 7u64', '',
           'fn snow_row(i: u64) -> str {', '    match i {']
    out += [f'        {i}u64 => "{r}",' for i, r in enumerate(rows[:-1])]
    out += [f'        _ => "{rows[-1]}",', '    }', '}', '',
            '/// Row `i` of the flakes at `fall` 0, 1 or 2 dots below their place.',
            'fn flake_row(i: u64, fall: u64) -> str {', '    match fall * SNOW_ROWS + i {']
    n = 0
    for f in falls:
        for r in f:
            if n < 20:
                out.append(f'        {n}u64 => "{r}",')
            n += 1
    out += [f'        _ => "{falls[2][-1]}",', '    }', '}', '']
    io.open('brand.blood', 'w', encoding='utf-8', newline='\n').write('\n'.join(out + splash_data()))


if __name__ == '__main__':
    assert not mark & flake_cells(2), 'a falling flake hits a stroke'
    # A character holds one color: no braille cell may hold both a stroke and a flake.
    assert not {(x // 2, y // 4) for x, y in mark} & {(x // 2, y // 4) for f in range(3) for x, y in flake_cells(f)}
    ww = word()[2]
    save('mark', 320, 320, mark_at(40, 30, 10))
    save('lockup', 380 + ww * 20, 360, mark_at(40, 40, 10) + word_at(340, 140, 10))
    save('lockup-stacked', 440, 470, mark_at(100, 40, 10) + word_at((440 - ww * 10) // 2, 340, 5))
    save('wordmark', ww * 20 + 80, 280, word_at(40, 40, 10))
    save('social', 1280, 640, mark_at((1280 - 940) // 2, 190, 10) + word_at((1280 - 940) // 2 + 300, 290, 10))
    save('avatar', 512, 512, mark_at(112, 100, 12))
    # The construction grid: 4 dots of clear space, then every cell of the 24 by 26 field.
    field = {(x, y) for x in range(32) for y in range(34)}
    inner = {(x, y) for x in range(4, 28) for y in range(4, 30)}
    save('grid', 384, 408, layers(0, 0, 12, field - inner, '#181A1F') + layers(0, 0, 12, inner, '#2A2D35')
         + mark_at(48, 48, 12))
    icon('docs/brand/yuukii.ico')
    blood()
    print('ok')
