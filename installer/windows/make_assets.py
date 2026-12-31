"""Generates exact square-dot BMP assets for the Inno Setup wizard from docs/brand/make.py."""
import pathlib
import struct
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "docs" / "brand"))
import make as brand  # noqa: E402

# Exact Yuukii palette (docs/brand/BRAND.md & theme.blood OPTION_B)
INK = (0x10, 0x11, 0x14)     # #101114 background
PANEL = (0x18, 0x1A, 0x1F)   # #181A1F surface
LINE = (0x26, 0x29, 0x32)    # #262932 1px divider
SNOW = (0xE8, 0xE9, 0xED)    # #E8E9ED mark strokes & letters
FLAKE = (0x7A, 0xA2, 0xF7)   # #7AA2F7 flakes & accent

def make_canvas(w, h, bg):
    return [bytearray(bg) * w for _ in range(h)]

def fill_rect(img, x0, y0, x1, y1, color):
    h = len(img)
    w = len(img[0]) // 3
    r, g, b = color
    for y in range(max(0, y0), min(h, y1)):
        row = img[y]
        for x in range(max(0, x0), min(w, x1)):
            i = x * 3
            row[i] = r
            row[i + 1] = g
            row[i + 2] = b

def write_bmp(path, img):
    h = len(img)
    w = len(img[0]) // 3
    row_stride = (w * 3 + 3) & ~3
    pad = b"\x00" * (row_stride - w * 3)
    pixel_data = bytearray()
    # BMP is bottom-up, BGR order
    for y in range(h - 1, -1, -1):
        src = img[y]
        bgr = bytearray(w * 3)
        bgr[0::3] = src[2::3]
        bgr[1::3] = src[1::3]
        bgr[2::3] = src[0::3]
        pixel_data.extend(bgr)
        pixel_data.extend(pad)
    file_size = 54 + len(pixel_data)
    header = struct.pack("<2sIHHI", b"BM", file_size, 0, 0, 54)
    dib = struct.pack(
        "<IIIHHIIIIII",
        40, w, h, 1, 24, 0, len(pixel_data), 2835, 2835, 0, 0,
    )
    pathlib.Path(path).write_bytes(header + dib + pixel_data)

def draw_mark(img, ox, oy, step, dot):
    for (x, y) in brand.mark:
        fill_rect(img, ox + x * step, oy + y * step, ox + x * step + dot, oy + y * step + dot, SNOW)
    for (x, y) in brand.flake_cells():
        fill_rect(img, ox + x * step, oy + y * step, ox + x * step + dot, oy + y * step + dot, FLAKE)

def draw_wordmark(img, ox, oy, step, dot):
    ink, flakes, width = brand.word()
    for (x, y) in ink:
        fill_rect(img, ox + x * step, oy + y * step, ox + x * step + dot, oy + y * step + dot, SNOW)
    for (x, y) in flakes:
        fill_rect(img, ox + x * step, oy + y * step, ox + x * step + dot, oy + y * step + dot, FLAKE)
    return width

def build_sidebar():
    w, h = 164, 314
    img = make_canvas(w, h, INK)
    # Right 1px divider line matching Yuukii's 1px grid
    fill_rect(img, w - 1, 0, w, h, LINE)
    # Subtle 2px Flake top rule
    fill_rect(img, 0, 0, w - 1, 2, FLAKE)
    # Mark: 24x26 grid -> step 4, dot 3 (96x104 px)
    step, dot = 4, 3
    mark_w, mark_h = 24 * step, 26 * step
    ox = (w - 1 - mark_w) // 2
    oy = 76
    draw_mark(img, ox, oy, step, dot)
    # Wordmark underneath, square dots (step 3, dot 2)
    _, _, wm_cols = brand.word()
    wm_step, wm_dot = 3, 2
    wm_w = wm_cols * wm_step
    wox = (w - 1 - wm_w) // 2
    woy = oy + mark_h + 28
    draw_wordmark(img, wox, woy, wm_step, wm_dot)
    # Subtle 1px bottom line
    fill_rect(img, 24, h - 42, w - 25, h - 41, LINE)
    out = pathlib.Path(__file__).parent / "wizard-sidebar.bmp"
    write_bmp(out, img)
    print(f"Wrote {out} ({out.stat().st_size} bytes)")

def build_small():
    w, h = 55, 55
    img = make_canvas(w, h, PANEL)
    # Bottom 1px border line
    fill_rect(img, 0, h - 1, w, h, LINE)
    # Mark: 24x26 grid -> step 2, dot 2 (48x52 px, no gap per BRAND.md)
    step, dot = 2, 2
    ox = (w - 24 * step) // 2
    oy = (h - 1 - 26 * step) // 2
    draw_mark(img, ox, oy, step, dot)
    out = pathlib.Path(__file__).parent / "wizard-small.bmp"
    write_bmp(out, img)
    print(f"Wrote {out} ({out.stat().st_size} bytes)")

if __name__ == "__main__":
    build_sidebar()
    build_small()
