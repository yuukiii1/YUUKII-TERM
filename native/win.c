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
#define YK_HOTKEY_ID 77
static float g_left_pt, g_bar_pt;
static HWND g_hwnd;
static char g_drop[8192];
static size_t g_drop_len;
static int g_hotkey_hit;
static int g_dropdown_on;
static RECT g_saved_rect;
static int g_has_saved;
static HWND g_ghost;
static char g_ghost_label[128];
static int g_ghost_dock;
static char g_recv_tab[2048];
static size_t g_recv_len;
#define YK_COPYDATA_TAB 0x59554B31u
#define YK_PROP L"YuukiiTerminalWindow"

// Walks up to the top-level HWND under the cursor and checks if it's another Yuukii window.
static HWND find_other_yuukii(POINT pt) {
    HWND w = WindowFromPoint(pt);
    if (!w) return NULL;
    HWND top = GetAncestor(w, GA_ROOT);
    if (!top || top == g_hwnd || top == g_ghost) return NULL;
    if (GetPropW(top, YK_PROP)) return top;
    return NULL;
}

static LRESULT CALLBACK ghost_proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        RECT rc;
        GetClientRect(h, &rc);
        HBRUSH bg = CreateSolidBrush(RGB(24, 26, 31));
        HBRUSH br = CreateSolidBrush(g_ghost_dock ? RGB(95, 211, 141) : RGB(122, 162, 247));
        FillRect(dc, &rc, bg);
        FrameRect(dc, &rc, br);
        // Header strip mimic like a dragged window
        RECT hdr = { rc.left + 1, rc.top + 1, rc.right - 1, rc.top + 28 };
        HBRUSH hbg = CreateSolidBrush(RGB(16, 17, 20));
        FillRect(dc, &hdr, hbg);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, g_ghost_dock ? RGB(95, 211, 141) : RGB(232, 233, 237));
        wchar_t wl[160];
        wchar_t raw[128];
        int n = MultiByteToWideChar(CP_UTF8, 0, g_ghost_label, -1, raw, 127);
        if (n > 1) {
            if (g_ghost_dock) _snwprintf(wl, 159, L"↳ dock: %ls", raw);
            else wcscpy(wl, raw);
            RECT tr = { hdr.left + 10, hdr.top, hdr.right - 10, hdr.bottom };
            DrawTextW(dc, wl, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        }
        DeleteObject(hbg);
        DeleteObject(bg);
        DeleteObject(br);
        EndPaint(h, &ps);
        return 0;
    }
    return DefWindowProcW(h, msg, wp, lp);
}

// Shows or hides a translucent floating ghost window following the mouse while tearing off a tab.
// Highlights green when hovering over another Yuukii window to indicate re-docking.
uint32_t yk_drag_preview(uint32_t show, const uint8_t *label, size_t len) {
    if (!show) {
        if (g_ghost) ShowWindow(g_ghost, SW_HIDE);
        return 1;
    }
    if (!g_ghost) {
        WNDCLASSW wc = { 0 };
        wc.lpfnWndProc = ghost_proc;
        wc.hInstance = GetModuleHandleW(NULL);
        wc.lpszClassName = L"YuukiiDragGhost";
        RegisterClassW(&wc);
        g_ghost = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
            wc.lpszClassName, L"", WS_POPUP, 0, 0, 260, 150, NULL, NULL, wc.hInstance, NULL);
        if (!g_ghost) return 0;
        SetLayeredWindowAttributes(g_ghost, 0, 185, LWA_ALPHA);
    }
    size_t copy = len < sizeof(g_ghost_label) - 1 ? len : sizeof(g_ghost_label) - 1;
    memcpy(g_ghost_label, label, copy);
    g_ghost_label[copy] = 0;
    POINT pt;
    if (GetCursorPos(&pt)) {
        g_ghost_dock = find_other_yuukii(pt) != NULL;
        SetWindowPos(g_ghost, HWND_TOPMOST, pt.x - 120, pt.y - 16, 260, 150, SWP_NOACTIVATE | SWP_SHOWWINDOW);
        InvalidateRect(g_ghost, NULL, TRUE);
    }
    return (uint32_t)(g_ghost_dock ? 2 : 1);
}

// Sends a dragged tab (`shell|dir`) to another Yuukii window under the cursor. Returns 1 if docked into another window.
uint32_t yk_dock_at_cursor(const uint8_t *dir, size_t len, uint32_t shell) {
    POINT pt;
    if (!GetCursorPos(&pt)) return 0;
    HWND target = find_other_yuukii(pt);
    if (!target) return 0;
    char buf[2048];
    int head = snprintf(buf, sizeof buf, "%u|", shell);
    if (head <= 0) return 0;
    size_t copy = len < sizeof(buf) - (size_t)head - 1 ? len : sizeof(buf) - (size_t)head - 1;
    memcpy(buf + head, dir, copy);
    buf[head + copy] = 0;
    COPYDATASTRUCT cds;
    cds.dwData = YK_COPYDATA_TAB;
    cds.cbData = (DWORD)(head + copy);
    cds.lpData = buf;
    SendMessageW(target, WM_COPYDATA, (WPARAM)g_hwnd, (LPARAM)&cds);
    SetForegroundWindow(target);
    return 1;
}

// Returns a tab payload (`shell|dir`) received from another Yuukii window, once.
uint64_t yk_take_docked(uint8_t *out, size_t cap) {
    size_t n = g_recv_len < cap ? g_recv_len : cap;
    memcpy(out, g_recv_tab, n);
    g_recv_len = 0;
    return (uint64_t)n;
}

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
    if (msg == WM_COPYDATA) {
        COPYDATASTRUCT *cds = (COPYDATASTRUCT *)lp;
        if (cds && cds->dwData == YK_COPYDATA_TAB && cds->lpData && cds->cbData > 0) {
            size_t n = cds->cbData < sizeof(g_recv_tab) ? (size_t)cds->cbData : sizeof(g_recv_tab);
            memcpy(g_recv_tab, cds->lpData, n);
            g_recv_len = n;
            return TRUE;
        }
    }
    if (msg == WM_HOTKEY && wp == YK_HOTKEY_ID) {
        g_hotkey_hit = 1;
        return 0;
    }
    if (msg == WM_DESTROY) {
        UnregisterHotKey(h, YK_HOTKEY_ID);
    }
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
        // The top-left app name block (0..66 pt) drags the window.
        if (r != HTCAPTION || (p.x >= 66.0f * s && p.x < g_left_pt * s) || (p.x >= c.right - 3.0f * BTN_W * s && p.y < g_bar_pt * s)) return HTCLIENT;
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
        SetPropW(h, YK_PROP, (HANDLE)1);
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

// Registers or clears the global drop-down hotkey. `mods`: 1 Alt, 2 Ctrl, 4 Shift.
uint32_t yk_hotkey(uint64_t host, uint32_t mods, uint32_t vk) {
    HWND h = (HWND)blood_win_hwnd_for_host(host);
    if (!h) return 0;
    UnregisterHotKey(h, YK_HOTKEY_ID);
    if (vk == 0) return 1;
    UINT wmods = MOD_NOREPEAT;
    if (mods & 1u) wmods |= MOD_ALT;
    if (mods & 2u) wmods |= MOD_CONTROL;
    if (mods & 4u) wmods |= MOD_SHIFT;
    return RegisterHotKey(h, YK_HOTKEY_ID, wmods, vk) ? 1u : 0u;
}

uint32_t yk_hotkey_hit(void) {
    int hit = g_hotkey_hit;
    g_hotkey_hit = 0;
    return (uint32_t)hit;
}

// Toggles the window as a top-docked drop-down terminal at `height_pct` of the monitor work area.
uint32_t yk_dropdown(uint64_t host, uint32_t height_pct) {
    HWND h = (HWND)blood_win_hwnd_for_host(host);
    if (!h) return 0;
    if (height_pct < 20u) height_pct = 20u;
    if (height_pct > 90u) height_pct = 90u;
    if (g_dropdown_on && IsWindowVisible(h)) {
        ShowWindow(h, SW_HIDE);
        g_dropdown_on = 0;
        if (g_has_saved) {
            SetWindowPos(h, NULL, g_saved_rect.left, g_saved_rect.top,
                g_saved_rect.right - g_saved_rect.left, g_saved_rect.bottom - g_saved_rect.top,
                SWP_NOZORDER | SWP_NOACTIVATE);
            g_has_saved = 0;
        }
        return 0;
    }
    if (!g_has_saved) {
        GetWindowRect(h, &g_saved_rect);
        g_has_saved = 1;
    }
    HMONITOR mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof mi };
    if (GetMonitorInfoW(mon, &mi)) {
        int mw = mi.rcWork.right - mi.rcWork.left;
        int mh = mi.rcWork.bottom - mi.rcWork.top;
        int dh = (int)((int64_t)mh * (int64_t)height_pct / 100);
        SetWindowPos(h, HWND_TOPMOST, mi.rcWork.left, mi.rcWork.top, mw, dh, SWP_SHOWWINDOW);
        SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    }
    ShowWindow(h, SW_SHOW);
    SetForegroundWindow(h);
    g_dropdown_on = 1;
    return 1;
}

// Moves the window to screen coordinates (x, y), clamped to the nearest monitor work area.
uint32_t yk_move_win(uint64_t host, int32_t x, int32_t y) {
    HWND h = (HWND)blood_win_hwnd_for_host(host);
    if (!h) return 0;
    POINT pt = { x + 120, y + 16 };
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = { sizeof mi };
    if (GetMonitorInfoW(mon, &mi)) {
        if (x < mi.rcWork.left) x = mi.rcWork.left;
        if (y < mi.rcWork.top) y = mi.rcWork.top;
        if (x > mi.rcWork.right - 220) x = mi.rcWork.right - 220;
        if (y > mi.rcWork.bottom - 120) y = mi.rcWork.bottom - 120;
    }
    SetWindowPos(h, NULL, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_SHOWWINDOW);
    SetForegroundWindow(h);
    return 1u;
}

// Opens a folder or file with Windows ShellExecuteW (no cmd.exe quoting issues or flash).
uint32_t yk_open_path(const uint8_t *path, size_t len) {
    if (!len) return 0;
    wchar_t w[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)path, (int)len, w, 1022);
    if (n <= 0) return 0;
    w[n] = 0;
    HINSTANCE r = ShellExecuteW(NULL, L"open", w, NULL, NULL, SW_SHOWNORMAL);
    return (uintptr_t)r > 32 ? 1u : 0u;
}

// Lists `*.json` file names in `dir`, separated by `\n`.
uint64_t yk_list_dir(const uint8_t *dir, size_t len, uint8_t *out, size_t cap) {
    if (!len || !cap) return 0;
    wchar_t pat[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)dir, (int)len, pat, 1015);
    if (n <= 0) return 0;
    if (pat[n - 1] != L'\\' && pat[n - 1] != L'/') pat[n++] = L'\\';
    wcscpy(pat + n, L"*.json");
    WIN32_FIND_DATAW fd;
    HANDLE hf = FindFirstFileW(pat, &fd);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    size_t pos = 0;
    do {
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
        char u[512];
        int un = WideCharToMultiByte(CP_UTF8, 0, fd.cFileName, -1, u, sizeof u, NULL, NULL);
        if (un <= 1) continue;
        if (pos + (size_t)un + 1 >= cap) break;
        memcpy(out + pos, u, (size_t)(un - 1));
        pos += (size_t)(un - 1);
        out[pos++] = '\n';
    } while (FindNextFileW(hf, &fd));
    FindClose(hf);
    return (uint64_t)pos;
}

// One more Yuukii window with one shell of type `shell` in `dir`. If `use_cursor` is set, opens at the pointer.
uint32_t yk_new_at(const uint8_t *dir, size_t len, uint32_t shell, uint32_t use_cursor) {
    wchar_t exe[1024], wdir[1024], line[2400];
    int n = len ? MultiByteToWideChar(CP_UTF8, 0, (const char *)dir, (int)len, wdir, 1022) : 0;
    if (!GetModuleFileNameW(NULL, exe, 1024)) return 0;
    // A backslash before the closing quote would escape it.
    if (n > 0 && wdir[n - 1] == L'\\') wdir[n++] = L'\\';
    wdir[n] = 0;
    POINT pt = { 0, 0 };
    if (use_cursor && GetCursorPos(&pt)) {
        swprintf(line, 2400, L"\"%ls\" --shell %u --dir \"%ls\" --x %ld --y %ld", exe, shell, wdir, (long)(pt.x - 120), (long)(pt.y - 16));
    } else {
        swprintf(line, 2400, L"\"%ls\" --shell %u --dir \"%ls\"", exe, shell, wdir);
    }
    STARTUPINFOW si = { sizeof si };
    PROCESS_INFORMATION pi;
    if (!CreateProcessW(exe, line, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) return 0;
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return 1;
}

// One more Yuukii window with one shell of type `shell` in `dir`. No command line shell reads the folder name.
uint32_t yk_new(const uint8_t *dir, size_t len, uint32_t shell) {
    return yk_new_at(dir, len, shell, 0u);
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

// Draws the frame that is selected in `src` as RGBA. The window sets how faint it shows.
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
