// What Blood does not give Yuukii: own window buttons, file drop, image paste, custom shaders.
#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <commdlg.h>
#include <tlhelp32.h>
#include <psapi.h>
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
    if (msg == WM_NCHITTEST) {
        if (!IsZoomed(h)) {
            POINT bp = { (short)LOWORD(lp), (short)HIWORD(lp) };
            RECT bc;
            ScreenToClient(h, &bp);
            GetClientRect(h, &bc);
            int g = 6;
            int left = bp.x < g;
            int right = bp.x >= bc.right - g;
            int top = bp.y < g;
            int bottom = bp.y >= bc.bottom - g;
            if (top && left) return HTTOPLEFT;
            if (top && right) return HTTOPRIGHT;
            if (bottom && left) return HTBOTTOMLEFT;
            if (bottom && right) return HTBOTTOMRIGHT;
            if (left) return HTLEFT;
            if (right) return HTRIGHT;
            if (top) return HTTOP;
            if (bottom) return HTBOTTOM;
        }
        if (r == HTCAPTION || r == HTMINBUTTON || r == HTMAXBUTTON || r == HTCLOSE) {
            POINT p = { (short)LOWORD(lp), (short)HIWORD(lp) };
            RECT c;
            ScreenToClient(h, &p);
            GetClientRect(h, &c);
            float s = pt_scale(h);
            // Yuukii draws the logo (0..66 pt), left controls, and right buttons: all clicks there are its own.
            if (r != HTCAPTION || (p.x >= 0 && p.x < g_left_pt * s) || (p.x >= c.right - 3.0f * BTN_W * s && p.y < g_bar_pt * s)) return HTCLIENT;
        }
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

#define BG_SIDE 1280

#define BG_FRAMES 300
#define BG_BYTES (32u * 1024u * 1024u)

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

// Frees decoded background pixel frames once uploaded (static images) or cleared.
void yk_free_image(void) {
    free(g_px);
    g_px = NULL;
    g_frames = 0;
    g_w = 0;
    g_h = 0;
}

uint32_t yk_shaders(uint64_t host) {
    return (uint32_t)blood_ui_reload_shaders(host, yk_hlsl, sizeof yk_hlsl);
}

// Loads a user-provided HLSL shader file (max 256 KB) and hot-reloads it onto the window.
uint32_t yk_load_shader_file(uint64_t host, const uint8_t *path, size_t len) {
    if (!path || len == 0) return 0;
    wchar_t w[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)path, (int)len, w, 1022);
    if (n <= 0) return 0;
    w[n] = 0;
    HANDLE hf = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return 0;
    LARGE_INTEGER fsz;
    if (!GetFileSizeEx(hf, &fsz) || fsz.QuadPart <= 0 || fsz.QuadPart > 262144) {
        CloseHandle(hf);
        return 0;
    }
    size_t sz = (size_t)fsz.QuadPart;
    uint8_t *buf = (uint8_t *)malloc(sz);
    if (!buf) { CloseHandle(hf); return 0; }
    DWORD got = 0;
    BOOL ok = ReadFile(hf, buf, (DWORD)sz, &got, NULL);
    CloseHandle(hf);
    uint32_t res = (ok && got > 0) ? (uint32_t)blood_ui_reload_shaders(host, buf, (uint64_t)got) : 0;
    free(buf);
    return res;
}

// Returns 1 when Windows uses Dark app mode, 0 when Light mode.
uint32_t yk_sys_dark(void) {
    DWORD val = 0, sz = sizeof val;
    if (RegGetValueW(HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &val, &sz) == ERROR_SUCCESS) {
        return val == 0 ? 1u : 0u;
    }
    return 1u;
}

static void reg_set_shell_cmd(const wchar_t *key_path, const wchar_t *label, const wchar_t *exe, const wchar_t *cmd) {
    HKEY hk = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, key_path, 0, NULL, 0, KEY_WRITE, NULL, &hk, NULL) == ERROR_SUCCESS) {
        RegSetValueExW(hk, NULL, 0, REG_SZ, (const BYTE *)label, (DWORD)((wcslen(label) + 1) * sizeof(wchar_t)));
        wchar_t icon[1040];
        swprintf(icon, 1040, L"%ls,0", exe);
        RegSetValueExW(hk, L"Icon", 0, REG_SZ, (const BYTE *)icon, (DWORD)((wcslen(icon) + 1) * sizeof(wchar_t)));
        HKEY hcmd = NULL;
        if (RegCreateKeyExW(hk, L"command", 0, NULL, 0, KEY_WRITE, NULL, &hcmd, NULL) == ERROR_SUCCESS) {
            RegSetValueExW(hcmd, NULL, 0, REG_SZ, (const BYTE *)cmd, (DWORD)((wcslen(cmd) + 1) * sizeof(wchar_t)));
            RegCloseKey(hcmd);
        }
        RegCloseKey(hk);
    }
}

static const wchar_t *k_yk_exts[] = { L".ps1", L".bat", L".cmd", L".sh", L".py", L".js", L".ts", L".rs", L".go", L".rb", L".lua" };

// Registers or removes "Open in Yuukii" in HKCU right-click menu for folders and terminal scripts (no admin needed).
uint32_t yk_context_menu(uint32_t enable) {
    wchar_t exe[1024];
    if (!GetModuleFileNameW(NULL, exe, 1024)) return 0;
    wchar_t dir_cmd[1200], run_cmd[1200];
    swprintf(dir_cmd, 1200, L"\"%ls\" --dir \"%%V\"", exe);
    swprintf(run_cmd, 1200, L"\"%ls\" --run \"%%1\"", exe);
    if (enable) {
        reg_set_shell_cmd(L"Software\\Classes\\Directory\\Background\\shell\\Yuukii", L"Open in Yuukii", exe, dir_cmd);
        reg_set_shell_cmd(L"Software\\Classes\\Directory\\shell\\Yuukii", L"Open in Yuukii", exe, dir_cmd);
        for (size_t i = 0; i < sizeof(k_yk_exts) / sizeof(k_yk_exts[0]); i++) {
            wchar_t kp[256];
            swprintf(kp, 256, L"Software\\Classes\\SystemFileAssociations\\%ls\\shell\\Yuukii", k_yk_exts[i]);
            reg_set_shell_cmd(kp, L"Open in Yuukii", exe, run_cmd);
        }
    } else {
        RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\Background\\shell\\Yuukii");
        RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\Yuukii");
        for (size_t i = 0; i < sizeof(k_yk_exts) / sizeof(k_yk_exts[0]); i++) {
            wchar_t kp[256];
            swprintf(kp, 256, L"Software\\Classes\\SystemFileAssociations\\%ls\\shell\\Yuukii", k_yk_exts[i]);
            RegDeleteTreeW(HKEY_CURRENT_USER, kp);
        }
    }
    return 1u;
}

uint32_t yk_context_menu_on(void) {
    HKEY hk = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\Background\\shell\\Yuukii", 0, KEY_READ, &hk) == ERROR_SUCCESS) {
        RegCloseKey(hk);
        return 1u;
    }
    return 0u;
}

// Returns unused working-set pages (splash/startup/staging) back to Windows.
uint32_t yk_trim_ws(void) {
    return K32EmptyWorkingSet(GetCurrentProcess()) ? 1u : 0u;
}

typedef struct { DWORD pid; DWORD ppid; wchar_t name[64]; } YkProc;
typedef struct { DWORD pid; uint64_t cpu100ns; uint64_t io; } YkSample;
static YkSample g_prev_samples[512];
static size_t g_prev_count;
static uint64_t g_prev_tick_ms;

static int is_shell_name(const wchar_t *n) {
    return _wcsicmp(n, L"pwsh.exe") == 0
        || _wcsicmp(n, L"powershell.exe") == 0
        || _wcsicmp(n, L"cmd.exe") == 0
        || _wcsicmp(n, L"bash.exe") == 0
        || _wcsicmp(n, L"wsl.exe") == 0;
}

static uint64_t ft_to_u64(FILETIME ft) {
    return ((uint64_t)ft.dwHighDateTime << 32) | (uint64_t)ft.dwLowDateTime;
}

// Native replacement for watch.blood's CIM/WMI system-title poll.
// Includes: node.exe AI wrapper detection via PEB, PDH GPU engine utilization (no WMI), and per-tab RAM.
// Outputs: "C:n%  R:mem  G:n%  S:speed#busy#tools#tabMems" in UTF-8.
typedef LONG (NTAPI *NtQIP_fn)(HANDLE, UINT, PVOID, ULONG, PULONG);
typedef struct { PVOID Reserved1; PVOID PebBaseAddress; PVOID Reserved2[2]; ULONG_PTR UniqueProcessId; PVOID Reserved3; } YkPBI;
typedef struct { USHORT Length; USHORT MaximumLength; PWSTR Buffer; } YkUnicodeStr;

static int read_node_tool(DWORD pid) {
#if defined(_M_X64) || defined(__x86_64__)
    static NtQIP_fn ntqip;
    static int resolved;
    if (!resolved) {
        resolved = 1;
        HMODULE nt = GetModuleHandleW(L"ntdll.dll");
        if (nt) ntqip = (NtQIP_fn)GetProcAddress(nt, "NtQueryInformationProcess");
    }
    if (!ntqip) return 0;
    HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, pid);
    if (!hp) return 0;
    YkPBI pbi;
    ULONG ret = 0;
    int tool = 0;
    if (ntqip(hp, 0, &pbi, sizeof pbi, &ret) == 0 && pbi.PebBaseAddress) {
        PVOID params = NULL;
        SIZE_T got = 0;
        // x64 PEB->ProcessParameters is at offset 0x20.
        if (ReadProcessMemory(hp, (BYTE *)pbi.PebBaseAddress + 0x20, &params, sizeof params, &got) && params) {
            YkUnicodeStr cmd;
            // x64 RTL_USER_PROCESS_PARAMETERS->CommandLine is at offset 0x70.
            if (ReadProcessMemory(hp, (BYTE *)params + 0x70, &cmd, sizeof cmd, &got) && cmd.Buffer && cmd.Length > 0) {
                wchar_t buf[512];
                size_t bytes = cmd.Length < sizeof(buf) - 2 ? cmd.Length : sizeof(buf) - 2;
                if (ReadProcessMemory(hp, cmd.Buffer, buf, bytes, &got) && got > 0) {
                    buf[got / 2] = 0;
                    _wcslwr(buf);
                    if (wcsstr(buf, L"claude-code") || wcsstr(buf, L"@anthropic-ai")) tool = 1;
                    else if (wcsstr(buf, L"@openai\\codex") || wcsstr(buf, L"@openai/codex")) tool = 2;
                }
            }
        }
    }
    CloseHandle(hp);
    return tool;
#else
    (void)pid;
    return 0;
#endif
}

// Lightweight PDH GPU engine counter (no WMI). Loaded dynamically so package.blood needs no extra libs.
typedef LONG PDH_STATUS_YK;
typedef HANDLE PDH_HQUERY_YK;
typedef HANDLE PDH_HCOUNTER_YK;
typedef struct { DWORD CStatus; union { LONG longValue; double doubleValue; LONGLONG largeValue; LPCWSTR AnsiStringValue; LPCWSTR WideStringValue; }; } PDH_FMT_VAL_YK;
typedef struct { LPWSTR szName; PDH_FMT_VAL_YK FmtValue; } PDH_FMT_ITEM_YK;
typedef PDH_STATUS_YK (WINAPI *PdhOpenQueryW_fn)(LPCWSTR, DWORD_PTR, PDH_HQUERY_YK *);
typedef PDH_STATUS_YK (WINAPI *PdhAddEnglishCounterW_fn)(PDH_HQUERY_YK, LPCWSTR, DWORD_PTR, PDH_HCOUNTER_YK *);
typedef PDH_STATUS_YK (WINAPI *PdhCollectQueryData_fn)(PDH_HQUERY_YK);
typedef PDH_STATUS_YK (WINAPI *PdhGetFormattedCounterArrayW_fn)(PDH_HCOUNTER_YK, DWORD, LPDWORD, LPDWORD, PDH_FMT_ITEM_YK *);

static int sample_gpu_pdh(const DWORD *ids, size_t id_count) {
    static int init_state; // 0 uninit, 1 ok, -1 unavailable
    static PDH_HQUERY_YK hq;
    static PDH_HCOUNTER_YK hc;
    static PdhCollectQueryData_fn fn_collect;
    static PdhGetFormattedCounterArrayW_fn fn_arr;
    static int primed;
    static int cached = -1;
    static int call_n;

    if (init_state == 0) {
        HMODULE pdh = LoadLibraryW(L"pdh.dll");
        if (!pdh) { init_state = -1; return -1; }
        PdhOpenQueryW_fn fn_open = (PdhOpenQueryW_fn)GetProcAddress(pdh, "PdhOpenQueryW");
        PdhAddEnglishCounterW_fn fn_add = (PdhAddEnglishCounterW_fn)GetProcAddress(pdh, "PdhAddEnglishCounterW");
        fn_collect = (PdhCollectQueryData_fn)GetProcAddress(pdh, "PdhCollectQueryData");
        fn_arr = (PdhGetFormattedCounterArrayW_fn)GetProcAddress(pdh, "PdhGetFormattedCounterArrayW");
        if (!fn_open || !fn_add || !fn_collect || !fn_arr
            || fn_open(NULL, 0, &hq) != 0
            || fn_add(hq, L"\\GPU Engine(*)\\Utilization Percentage", 0, &hc) != 0) {
            init_state = -1;
            return -1;
        }
        fn_collect(hq);
        init_state = 1;
        primed = 1;
        return -1;
    }
    if (init_state < 0) return -1;
    // Refresh GPU every 2nd call (~4 s) to keep CPU near zero.
    call_n++;
    if (primed && (call_n % 2 == 1)) return cached;
    if (fn_collect(hq) != 0) return cached;

    DWORD buf_sz = 0, item_count = 0;
    // 0x00000200 = PDH_FMT_DOUBLE
    fn_arr(hc, 0x00000200u, &buf_sz, &item_count, NULL);
    if (buf_sz == 0 || buf_sz > 2u * 1024u * 1024u) return cached;
    BYTE *buf = (BYTE *)malloc(buf_sz);
    if (!buf) return cached;
    double best = 0.0;
    if (fn_arr(hc, 0x00000200u, &buf_sz, &item_count, (PDH_FMT_ITEM_YK *)buf) == 0) {
        PDH_FMT_ITEM_YK *items = (PDH_FMT_ITEM_YK *)buf;
        for (DWORD i = 0; i < item_count; i++) {
            if (!items[i].szName || items[i].FmtValue.CStatus != 0) continue;
            if (wcsncmp(items[i].szName, L"pid_", 4) != 0) continue;
            DWORD pid = (DWORD)_wtoi(items[i].szName + 4);
            int ours = 0;
            for (size_t j = 0; j < id_count; j++) {
                if (ids[j] == pid) { ours = 1; break; }
            }
            if (!ours) continue;
            double v = items[i].FmtValue.doubleValue;
            if (v > best) best = v;
        }
    }
    free(buf);
    int pct = (int)(best + 0.5);
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    cached = pct;
    return cached;
}

uint64_t yk_file_mtime(const uint8_t *path, size_t len) {
    if (!path || len == 0) return 0;
    wchar_t w[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, (const char *)path, (int)len, w, 1022);
    if (n <= 0) return 0;
    w[n] = 0;
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!GetFileAttributesExW(w, GetFileExInfoStandard, &fad)) return 0;
    return ((uint64_t)fad.ftLastWriteTime.dwHighDateTime << 32) | (uint64_t)fad.ftLastWriteTime.dwLowDateTime;
}

static uint64_t cached_ws_for(const YkSample *cur, const uint64_t *cur_ws, size_t cur_count, DWORD pid) {
    for (size_t i = 0; i < cur_count; i++) {
        if (cur[i].pid == pid) return cur_ws[i];
    }
    return 0;
}

static uint64_t cached_created_for(const YkSample *cur, const uint64_t *cur_ct, size_t cur_count, DWORD pid) {
    for (size_t i = 0; i < cur_count; i++) {
        if (cur[i].pid == pid) return cur_ct[i];
    }
    return 0;
}

uint64_t yk_sys_stats(uint8_t *out, size_t cap) {
    if (!out || cap < 64) return 0;
    DWORD me = GetCurrentProcessId();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;

    static YkProc procs[1024];
    size_t pcount = 0;
    PROCESSENTRY32W pe;
    pe.dwSize = sizeof pe;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (pcount >= 1024) break;
            procs[pcount].pid = pe.th32ProcessID;
            procs[pcount].ppid = pe.th32ParentProcessID;
            wcsncpy(procs[pcount].name, pe.szExeFile, 63);
            procs[pcount].name[63] = 0;
            pcount++;
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);

    // BFS full descendant tree of this Yuukii process (cap 500 PIDs).
    DWORD ids[512];
    size_t id_count = 0, head = 0;
    ids[id_count++] = me;
    while (head < id_count && id_count < 500) {
        DWORD parent = ids[head++];
        for (size_t i = 0; i < pcount && id_count < 500; i++) {
            if (procs[i].ppid != parent) continue;
            int seen = 0;
            for (size_t j = 0; j < id_count; j++) {
                if (ids[j] == procs[i].pid) { seen = 1; break; }
            }
            if (!seen) ids[id_count++] = procs[i].pid;
        }
    }

    static YkSample cur[512];
    static uint64_t cur_ws[512];
    static uint64_t cur_ct[512];
    size_t cur_count = 0;
    uint64_t total_ws = 0;
    double cpu_delta_100ns = 0.0;
    double io_delta = 0.0;
    for (size_t i = 0; i < id_count; i++) {
        HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_VM_READ, FALSE, ids[i]);
        if (!hp) hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, ids[i]);
        if (!hp) continue;
        PROCESS_MEMORY_COUNTERS pmc;
        pmc.cb = sizeof pmc;
        uint64_t ws = K32GetProcessMemoryInfo(hp, &pmc, sizeof pmc) ? (uint64_t)pmc.WorkingSetSize : 0;
        total_ws += ws;
        FILETIME ct, et, kt, ut;
        uint64_t cpu = 0, created = 0;
        if (GetProcessTimes(hp, &ct, &et, &kt, &ut)) {
            cpu = ft_to_u64(kt) + ft_to_u64(ut);
            created = ft_to_u64(ct);
        }
        IO_COUNTERS ioc;
        uint64_t io = 0;
        if (GetProcessIoCounters(hp, &ioc)) io = (uint64_t)ioc.ReadTransferCount + (uint64_t)ioc.WriteTransferCount;
        CloseHandle(hp);
        cur[cur_count].pid = ids[i];
        cur[cur_count].cpu100ns = cpu;
        cur[cur_count].io = io;
        cur_ws[cur_count] = ws;
        cur_ct[cur_count] = created;
        for (size_t j = 0; j < g_prev_count; j++) {
            if (g_prev_samples[j].pid == ids[i]) {
                if (cpu >= g_prev_samples[j].cpu100ns) cpu_delta_100ns += (double)(cpu - g_prev_samples[j].cpu100ns);
                if (io >= g_prev_samples[j].io) io_delta += (double)(io - g_prev_samples[j].io);
                break;
            }
        }
        cur_count++;
    }

    uint64_t now_ms = GetTickCount64();
    double secs = g_prev_tick_ms ? (double)(now_ms - g_prev_tick_ms) / 1000.0 : 1.0;
    if (secs < 0.05) secs = 0.05;
    memcpy(g_prev_samples, cur, cur_count * sizeof(YkSample));
    g_prev_count = cur_count;
    g_prev_tick_ms = now_ms;

    SYSTEM_INFO si;
    GetSystemInfo(&si);
    DWORD ncpu = si.dwNumberOfProcessors ? si.dwNumberOfProcessors : 1;
    int cpu_pct = (int)((cpu_delta_100ns / 10000000.0) / secs / (double)ncpu * 100.0);
    if (cpu_pct < 0) cpu_pct = 0;
    if (cpu_pct > 100) cpu_pct = 100;

    int gpu_pct = sample_gpu_pdh(ids, id_count);
    char gpu_buf[16];
    if (gpu_pct >= 0) snprintf(gpu_buf, sizeof gpu_buf, "%d%%", gpu_pct);
    else strcpy(gpu_buf, "-");

    char mem_buf[32];
    if (total_ws >= (1024ull * 1024ull * 1024ull)) {
        snprintf(mem_buf, sizeof mem_buf, "%.1fGB", (double)total_ws / (1024.0 * 1024.0 * 1024.0));
    } else {
        snprintf(mem_buf, sizeof mem_buf, "%.0fMB", (double)total_ws / (1024.0 * 1024.0));
    }

    double bps = io_delta / secs;
    if (bps < 0.0) bps = 0.0;
    char io_buf[32];
    if (bps >= (1024.0 * 1024.0)) {
        snprintf(io_buf, sizeof io_buf, "%.1f MB/s", bps / (1024.0 * 1024.0));
    } else {
        snprintf(io_buf, sizeof io_buf, "%.0f KB/s", bps / 1024.0);
    }

    // Direct shell children sorted by cached creation time (zero extra OpenProcess calls).
    typedef struct { DWORD pid; uint64_t created; const wchar_t *name; } YkShell;
    YkShell shs[64];
    size_t sh_count = 0;
    for (size_t i = 0; i < pcount && sh_count < 64; i++) {
        if (procs[i].ppid != me || !is_shell_name(procs[i].name)) continue;
        shs[sh_count].pid = procs[i].pid;
        shs[sh_count].created = cached_created_for(cur, cur_ct, cur_count, procs[i].pid);
        shs[sh_count].name = procs[i].name;
        sh_count++;
    }
    for (size_t i = 0; i < sh_count; i++) {
        for (size_t j = i + 1; j < sh_count; j++) {
            if (shs[j].created < shs[i].created) {
                YkShell tmp = shs[i]; shs[i] = shs[j]; shs[j] = tmp;
            }
        }
    }

    char busy[65], tools[65], tab_mems[256];
    size_t bt = 0, tm_pos = 0;
    tab_mems[0] = 0;
    for (size_t s = 0; s < sh_count && bt < 64; s++) {
        int b1 = 0, t1 = 0;
        uint64_t tab_ws = cached_ws_for(cur, cur_ws, cur_count, shs[s].pid);
        DWORD q[200];
        size_t qh = 0, qt = 0;
        for (size_t i = 0; i < pcount && qt < 200; i++) {
            if (procs[i].ppid == shs[s].pid) q[qt++] = i;
        }
        while (qh < qt) {
            size_t idx = q[qh++];
            const wchar_t *nm = procs[idx].name;
            tab_ws += cached_ws_for(cur, cur_ws, cur_count, procs[idx].pid);
            if (_wcsicmp(nm, shs[s].name) != 0 && _wcsicmp(nm, L"conhost.exe") != 0) b1 = 1;
            if (!t1) {
                if (_wcsicmp(nm, L"claude.exe") == 0) t1 = 1;
                else if (_wcsicmp(nm, L"codex.exe") == 0) t1 = 2;
                else if (_wcsicmp(nm, L"agy.exe") == 0) t1 = 3;
                else if (_wcsicmp(nm, L"node.exe") == 0) t1 = read_node_tool(procs[idx].pid);
            }
            for (size_t i = 0; i < pcount && qt < 200; i++) {
                if (procs[i].ppid == procs[idx].pid) q[qt++] = i;
            }
        }
        busy[bt] = b1 ? '1' : '0';
        tools[bt] = (char)('0' + t1);
        bt++;
        if (tm_pos + 16 < sizeof tab_mems) {
            if (s > 0) tab_mems[tm_pos++] = '~';
            tm_pos += (size_t)snprintf(tab_mems + tm_pos, sizeof tab_mems - tm_pos, "%.0fMB", (double)tab_ws / (1024.0 * 1024.0));
        }
    }
    busy[bt] = 0;
    tools[bt] = 0;

    int n = snprintf((char *)out, cap, "C:%d%%  R:%s  G:%s  S:%s#%s#%s#%s", cpu_pct, mem_buf, gpu_buf, io_buf, busy, tools, tab_mems);
    return (n > 0 && (size_t)n < cap) ? (uint64_t)n : 0;
}
