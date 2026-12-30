// What Blood does not give Yuukii: own window buttons, file drop, image paste, custom shaders.
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <commdlg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "shaders_inc.h"

extern void *blood_win_hwnd_for_host(uint64_t host);
extern uint32_t blood_win_set_titlebar(void *hwnd, float height_pt, uint32_t flags, const float *rects, uint32_t n);
extern uint64_t blood_ui_reload_shaders(uint64_t host, const uint8_t *src, uint64_t len);

#define BTN_W 46.0f
static float g_left_pt, g_bar_pt;
static HWND g_hwnd;
static char g_drop[8192];
static size_t g_drop_len;

static float pt_scale(HWND h) { UINT d = GetDpiForWindow(h); return (d >= 48 ? d : 96) / 96.0f; }

// Adds `"path" ` to the text that goes to the shell.
static void add_path(const wchar_t *w) {
    char u[2048];
    int n = WideCharToMultiByte(CP_UTF8, 0, w, -1, u, sizeof u, NULL, NULL);
    if (n <= 1 || g_drop_len + (size_t)n + 4 >= sizeof g_drop) return;
    g_drop_len += (size_t)snprintf(g_drop + g_drop_len, sizeof g_drop - g_drop_len, "\"%s\" ", u);
}

static void add_drop(HDROP d) {
    UINT n = DragQueryFileW(d, 0xFFFFFFFFu, NULL, 0);
    for (UINT i = 0; i < n; i++) {
        wchar_t w[1024];
        if (DragQueryFileW(d, i, w, 1024)) add_path(w);
    }
}

static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR ref) {
    (void)id; (void)ref;
    if (msg == WM_DROPFILES) {
        add_drop((HDROP)wp);
        DragFinish((HDROP)wp);
        SetForegroundWindow(h);
        return 0;
    }
    // While the button is down the window keeps the mouse, so that a tab let go outside of it is seen.
    if (msg == WM_LBUTTONDOWN) SetCapture(h);
    LRESULT r = DefSubclassProc(h, msg, wp, lp);
    if (msg == WM_LBUTTONUP && GetCapture() == h) ReleaseCapture();
    if (msg == WM_NCHITTEST && (r == HTCAPTION || r == HTMINBUTTON || r == HTMAXBUTTON || r == HTCLOSE)) {
        POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
        RECT c;
        ScreenToClient(h, &p);
        GetClientRect(h, &c);
        float s = pt_scale(h);
        // Yuukii draws the three buttons and the left part of its bar: clicks there are its own.
        if (r != HTCAPTION || p.x < g_left_pt * s || (p.x >= c.right - 3.0f * BTN_W * s && p.y < g_bar_pt * s)) return HTCLIENT;
    }
    return r;
}

// Call after each change of the bar. `left_pt` is the width of the clickable part on the left.
uint32_t yk_attach(uint64_t host, float left_pt, float bar_pt) {
    HWND h = (HWND)blood_win_hwnd_for_host(host);
    if (!h) return 0;
    g_left_pt = left_pt;
    g_bar_pt = bar_pt;
    if (g_hwnd != h) {
        g_hwnd = h;
        SetWindowSubclass(h, proc, 1, 0);
        DragAcceptFiles(h, TRUE);
        // 1 is BLOOD_WIN_TITLEBAR_CUSTOM_BUTTONS: the host draws no buttons of its own.
        blood_win_set_titlebar(h, bar_pt, 1u, NULL, 0u);
    }
    return 1;
}

// 0 minimize, 1 maximize or restore, 2 close.
uint32_t yk_window(uint64_t host, uint32_t cmd) {
    HWND h = (HWND)blood_win_hwnd_for_host(host);
    if (!h) return 0;
    if (cmd == 2) PostMessageW(h, WM_CLOSE, 0, 0);
    else PostMessageW(h, WM_SYSCOMMAND, cmd == 0 ? SC_MINIMIZE : IsZoomed(h) ? SC_RESTORE : SC_MAXIMIZE, 0);
    return 1;
}

// One more Yuukii window with one shell of type `shell` in `dir`. No command line shell reads the folder name.
uint32_t yk_new(const uint8_t *dir, size_t len, uint32_t shell) {
    wchar_t exe[1024], wdir[1024], line[2200];
    int n = len ? MultiByteToWideChar(CP_UTF8, 0, (const char *)dir, (int)len, wdir, 1022) : 0;
    if (!GetModuleFileNameW(NULL, exe, 1024)) return 0;
    // A backslash before the closing quote would escape it.
    if (n > 0 && wdir[n - 1] == L'\\') wdir[n++] = L'\\';
    wdir[n] = 0;
    swprintf(line, 2200, L"\"%ls\" --shell %u --dir \"%ls\"", exe, shell, wdir);
    STARTUPINFOW si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe, line, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return 0;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
}

// Gives the paths of the dropped files, once.
uint64_t yk_drop(uint8_t *out, size_t cap) {
    size_t n = g_drop_len < cap ? g_drop_len : cap;
    memcpy(out, g_drop, n);
    g_drop_len = 0;
    return n;
}

typedef struct { uint32_t v; void *cb; BOOL thread, codecs; } GdipStart;
int __stdcall GdiplusStartup(ULONG_PTR *token, const GdipStart *in, void *out);
int __stdcall GdipCreateBitmapFromHBITMAP(HBITMAP hb, HPALETTE pal, void **bmp);
int __stdcall GdipSaveImageToFile(void *image, const wchar_t *file, const CLSID *enc, const void *params);
int __stdcall GdipDisposeImage(void *image);
int __stdcall GdipCreateBitmapFromFile(const wchar_t *file, void **bmp);
int __stdcall GdipCreateBitmapFromScan0(INT w, INT h, INT stride, INT format, BYTE *scan0, void **bmp);
int __stdcall GdipGetImageWidth(void *image, UINT *w);
int __stdcall GdipGetImageHeight(void *image, UINT *h);
int __stdcall GdipGetImageGraphicsContext(void *image, void **g);
int __stdcall GdipDrawImageRectI(void *g, void *image, INT x, INT y, INT w, INT h);
int __stdcall GdipDeleteGraphics(void *g);

static int gdip(void) {
    static ULONG_PTR token;
    GdipStart in = { 1, NULL, FALSE, FALSE };
    return token || GdiplusStartup(&token, &in, NULL) == 0;
}

#define BG_SIDE 1600
#define BG_ALPHA 20
#define BG_FRAMES 300
#define BG_BYTES (96u * 1024u * 1024u)

typedef struct { ULONG id, length; WORD type; void *value; } Prop;
int __stdcall GdipImageGetFrameCount(void *image, const GUID *dimension, UINT *count);
int __stdcall GdipImageSelectActiveFrame(void *image, const GUID *dimension, UINT index);
int __stdcall GdipGetPropertyItemSize(void *image, ULONG id, UINT *size);
int __stdcall GdipGetPropertyItem(void *image, ULONG id, UINT size, Prop *item);

// The frames of the picture, each g_w x g_h RGBA. A still picture has one.
static uint8_t *g_px;
static UINT g_w, g_h, g_frames, g_end_ms[BG_FRAMES];

// Draws the frame that is selected in `src`, faint, as RGBA.
static int draw_frame(void *src, uint8_t *out) {
    void *dst = NULL, *g = NULL;
    // 0x26200A is 32 bits ARGB: B, G, R, A in memory.
    int ok = GdipCreateBitmapFromScan0((INT)g_w, (INT)g_h, (INT)g_w * 4, 0x26200A, out, &dst) == 0
        && GdipGetImageGraphicsContext(dst, &g) == 0 && GdipDrawImageRectI(g, src, 0, 0, (INT)g_w, (INT)g_h) == 0;
    if (g) GdipDeleteGraphics(g);
    if (dst) GdipDisposeImage(dst);
    for (size_t i = 0; ok && i < (size_t)g_w * g_h * 4; i += 4) {
        uint8_t b = out[i];
        out[i] = out[i + 2];
        out[i + 2] = b;
        out[i + 3] = (uint8_t)(out[i + 3] * BG_ALPHA / 255);
    }
    return ok;
}

// Reads a picture or GIF. Returns frames << 48 | width << 24 | height, or 0.
uint64_t yk_image(const uint8_t *path, size_t n) {
    static const GUID by_time = { 0x6aedbd6d, 0x3fb5, 0x418a, { 0x83, 0xa6, 0x7f, 0x45, 0x22, 0x9d, 0xc8, 0x72 } };
    wchar_t w[1024];
    int len = MultiByteToWideChar(CP_UTF8, 0, (const char *)path, (int)n, w, 1023);
    void *src = NULL;
    UINT iw = 0, ih = 0, count = 0;
    free(g_px);
    g_px = NULL;
    g_frames = 0;
    if (len <= 0 || !gdip()) return 0;
    w[len] = 0;
    if (GdipCreateBitmapFromFile(w, &src) != 0) return 0;
    GdipGetImageWidth(src, &iw);
    GdipGetImageHeight(src, &ih);
    // A picture without frames in time gives an error and stays a still one.
    if (GdipImageGetFrameCount(src, &by_time, &count) != 0 || count < 1) count = 1;
    if (count > BG_FRAMES) count = BG_FRAMES;
    UINT big = iw > ih ? iw : ih;
    UINT side = big > BG_SIDE ? BG_SIDE : big;
    // All frames stay in memory: a long GIF gets smaller.
    for (;;) {
        g_w = big ? (UINT)((uint64_t)iw * side / big) : 0;
        g_h = big ? (UINT)((uint64_t)ih * side / big) : 0;
        if ((uint64_t)g_w * g_h * 4 * count <= BG_BYTES) break;
        side = side * 3 / 4;
    }
    if (g_w && g_h && (g_px = calloc(count, (size_t)g_w * g_h * 4))) {
        // GIF delays are in hundredths of a second.
        UINT size = 0, total = 0;
        Prop *delay = NULL;
        if (count > 1 && GdipGetPropertyItemSize(src, 0x5100, &size) == 0 && (delay = malloc(size)) && GdipGetPropertyItem(src, 0x5100, size, delay) != 0) {
            free(delay);
            delay = NULL;
        }
        for (UINT i = 0; i < count; i++) {
            if (count > 1 && GdipImageSelectActiveFrame(src, &by_time, i) != 0) break;
            if (!draw_frame(src, g_px + (size_t)i * g_w * g_h * 4)) break;
            UINT cs = delay && (i + 1) * 4 <= delay->length ? ((UINT *)delay->value)[i] : 10;
            // Like a browser: a delay under 2 means "not set".
            total += (cs < 2 ? 10 : cs) * 10;
            g_end_ms[i] = total;
            g_frames = i + 1;
        }
        free(delay);
    }
    GdipDisposeImage(src);
    return g_frames ? (uint64_t)g_frames << 48 | (uint64_t)g_w << 24 | g_h : 0;
}

// The frame that shows `ms` after the start.
uint32_t yk_frame_at(uint64_t ms) {
    if (g_frames < 2) return 0;
    UINT at = (UINT)(ms % g_end_ms[g_frames - 1]), i = 0;
    while (i + 1 < g_frames && at >= g_end_ms[i]) i++;
    return i;
}

// The pixels of frame `i`.
uint32_t yk_frame(uint32_t i, uint8_t *out, size_t cap) {
    size_t bytes = (size_t)g_w * g_h * 4;
    if (i >= g_frames || bytes > cap) return 0;
    memcpy(out, g_px + i * bytes, bytes);
    return 1;
}

// The Windows dialog to choose a picture. Gives the path, or nothing.
uint64_t yk_pick(uint64_t host, uint8_t *out, size_t cap) {
    wchar_t file[1024] = L"";
    OPENFILENAMEW o = { sizeof o };
    o.hwndOwner = (HWND)blood_win_hwnd_for_host(host);
    o.lpstrFilter = L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.gif\0";
    o.lpstrFile = file;
    o.nMaxFile = 1024;
    // Without OFN_NOCHANGEDIR the dialog moves the folder of the program.
    o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (!GetOpenFileNameW(&o)) return 0;
    int len = WideCharToMultiByte(CP_UTF8, 0, file, -1, (char *)out, (int)cap, NULL, NULL);
    return len > 1 ? (uint64_t)(len - 1) : 0;
}

// For a clipboard without text: a picture is saved to a PNG file, copied files give their paths.
uint64_t yk_clip(uint8_t *out, size_t cap) {
    if (!OpenClipboard(NULL)) return 0;
    HDROP files = (HDROP)GetClipboardData(CF_HDROP);
    HBITMAP hb = files ? NULL : (HBITMAP)GetClipboardData(CF_BITMAP);
    if (files) add_drop(files);
    if (hb) {
        static const CLSID png = { 0x557cf406, 0x1a04, 0x11d3, { 0x9a, 0x73, 0x00, 0x00, 0xf8, 0x1e, 0xf3, 0x2e } };
        wchar_t dir[MAX_PATH], file[MAX_PATH];
        void *bmp = NULL;
        if (gdip() && GetTempPathW(MAX_PATH, dir)
            && GdipCreateBitmapFromHBITMAP(hb, NULL, &bmp) == 0) {
            _snwprintf(file, MAX_PATH, L"%syuukii-%llu.png", dir, (unsigned long long)GetTickCount64());
            if (GdipSaveImageToFile(bmp, file, &png, NULL) == 0) add_path(file);
            GdipDisposeImage(bmp);
        }
    }
    CloseClipboard();
    return yk_drop(out, cap);
}

uint32_t yk_shaders(uint64_t host) {
    return (uint32_t)blood_ui_reload_shaders(host, yk_hlsl, sizeof yk_hlsl);
}
