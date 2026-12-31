// Custom frameless native Windows installer for yuukii.
// Designed from docs/brand/BRAND.md and theme.blood OPTION_B ("yuukii"):
//   Ink    #101114  Panel  #181A1F  Line   #262932
//   Snow   #E8E9ED  Frost  #9A9FAA  Flake  #7AA2F7
//   Added  #5FD38D  Removed #F7768E
// Zero external dependencies. Embeds yuukii.exe, vcruntime140.dll, README.txt.

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdbool.h>
#include "resource.h"

#define APP_NAME     L"yuukii"
#define APP_VERSION  L"0.1.0"
#define UNINST_KEY   L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\yuukii"

// Exact Yuukii palette (COLORREF is 0x00BBGGRR)
#define COL_INK      RGB(0x10, 0x11, 0x14)
#define COL_PANEL    RGB(0x18, 0x1A, 0x1F)
#define COL_LINE     RGB(0x26, 0x29, 0x32)
#define COL_HOVER    RGB(0x20, 0x23, 0x2B)
#define COL_SNOW     RGB(0xE8, 0xE9, 0xED)
#define COL_FROST    RGB(0x9A, 0x9F, 0xAA)
#define COL_FLAKE    RGB(0x7A, 0xA2, 0xF7)
#define COL_ADDED    RGB(0x5F, 0xD3, 0x8D)
#define COL_REMOVED  RGB(0xF7, 0x76, 0x8E)

#define WIN_W 680
#define WIN_H 456
#define BAR_H 34
#define HERO_H 154
#define FOOT_H 56

#define TIMER_ANIM 1
#define TIMER_STEP 2

// Exact 雪 stroke rectangles from docs/brand/make.py: (x0, x1, y0, y1)
typedef struct { int x0, x1, y0, y1; } Stroke;
static const Stroke MARK_STROKES[] = {
    { 4, 19,  0,  1},
    {11, 12,  2, 13},
    { 1, 22,  4,  5}, { 1,  2,  6,  7}, {21, 22,  6,  7},
    { 4, 19, 16, 17}, { 5, 19, 20, 21}, { 4, 19, 24, 25}, {18, 19, 18, 23},
};
// Four raindrop flakes: top-left corner (x, y)
static const int FLAKES[4][2] = { {5, 8}, {5, 11}, {15, 8}, {15, 11} };

// Dot wordmark rows from docs/brand/make.py ("yuukii")
static const char* WORDMARK[10] = {
    "......................o...o..",
    ".............................",
    "#...#.#...#.#...#.#...#...#..",
    "#...#.#...#.#...#.#..#.#..#..",
    "#...#.#...#.#...#.#.#..#..#..",
    "#...#.#...#.#...#.##...#..#..",
    "#...#.#...#.#...#.#.#..#..#..",
    ".####..####..####.#..#.#..#..",
    "....#........................",
    ".###.........................",
};

typedef enum {
    STATE_CONFIG = 0,
    STATE_INSTALLING = 1,
    STATE_DONE = 2,
    STATE_ERROR = 3,
    STATE_UNINSTALL = 4,
} AppState;

static HWND g_hwnd = NULL;
static HFONT g_font = NULL;
static HFONT g_font_bold = NULL;
static HFONT g_font_sm = NULL;
static AppState g_state = STATE_CONFIG;

static wchar_t g_install_dir[MAX_PATH] = {0};
static bool g_opt_desktop = true;
static bool g_opt_path = true;
static bool g_opt_launch = true;
static int g_focus = 0;       // 0=install btn, 1=desktop, 2=path, 3=launch, 4=browse
static int g_hover_id = -1;
static int g_anim_tick = 0;
static int g_flake_phase = 0;

static int g_progress = 0;    // 0..100
static int g_install_step = 0;
static wchar_t g_logs[8][128];
static int g_log_ok[8];       // 0=info, 1=ok, 2=err
static int g_log_count = 0;
static wchar_t g_status[128] = L"enter install  \u00B7  tab move  \u00B7  esc quit";
static wchar_t g_err_msg[256] = {0};

// UI hitboxes (recomputed on paint / layout)
static RECT r_btn_min, r_btn_close;
static RECT r_browse, r_chk_desktop, r_chk_path, r_chk_launch;
static RECT r_btn_primary, r_btn_secondary;

static void add_log(const wchar_t* msg, int status) {
    if (g_log_count >= 8) {
        for (int i = 0; i < 7; i++) {
            wcscpy_s(g_logs[i], 128, g_logs[i + 1]);
            g_log_ok[i] = g_log_ok[i + 1];
        }
        g_log_count = 7;
    }
    wcscpy_s(g_logs[g_log_count], 128, msg);
    g_log_ok[g_log_count] = status;
    g_log_count++;
}

static void fill_rect_col(HDC hdc, RECT r, COLORREF col) {
    HBRUSH br = CreateSolidBrush(col);
    FillRect(hdc, &r, br);
    DeleteObject(br);
}

static void frame_rect_col(HDC hdc, RECT r, COLORREF col) {
    HBRUSH br = CreateSolidBrush(col);
    FrameRect(hdc, &r, br);
    DeleteObject(br);
}

static void draw_text_at(HDC hdc, HFONT font, COLORREF col, RECT r, const wchar_t* txt, UINT flags) {
    SelectObject(hdc, font);
    SetTextColor(hdc, col);
    SetBkMode(hdc, TRANSPARENT);
    DrawTextW(hdc, txt, -1, &r, flags | DT_NOPREFIX);
}

static bool extract_resource_to_file(int res_id, const wchar_t* out_path) {
    HRSRC hr = FindResourceW(NULL, MAKEINTRESOURCEW(res_id), RT_RCDATA);
    if (!hr) return false;
    HGLOBAL hg = LoadResource(NULL, hr);
    if (!hg) return false;
    DWORD sz = SizeofResource(NULL, hr);
    const void* data = LockResource(hg);
    if (!data || sz == 0) return false;

    HANDLE hf = CreateFileW(out_path, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hf == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = WriteFile(hf, data, sz, &written, NULL);
    CloseHandle(hf);
    return ok && written == sz;
}

static bool create_shortcut(const wchar_t* lnk_path, const wchar_t* target, const wchar_t* work_dir, const wchar_t* desc) {
    IShellLinkW* psl = NULL;
    HRESULT hr = CoCreateInstance(&CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, &IID_IShellLinkW, (void**)&psl);
    if (FAILED(hr)) return false;
    psl->lpVtbl->SetPath(psl, target);
    psl->lpVtbl->SetWorkingDirectory(psl, work_dir);
    psl->lpVtbl->SetDescription(psl, desc);
    psl->lpVtbl->SetIconLocation(psl, target, 0);

    IPersistFile* ppf = NULL;
    hr = psl->lpVtbl->QueryInterface(psl, &IID_IPersistFile, (void**)&ppf);
    if (SUCCEEDED(hr)) {
        hr = ppf->lpVtbl->Save(ppf, lnk_path, TRUE);
        ppf->lpVtbl->Release(ppf);
    }
    psl->lpVtbl->Release(psl);
    return SUCCEEDED(hr);
}

static bool add_to_user_path(const wchar_t* dir) {
    HKEY hk;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_READ | KEY_WRITE, &hk) != ERROR_SUCCESS)
        return false;
    wchar_t cur[4096] = {0};
    DWORD sz = sizeof(cur) - sizeof(wchar_t);
    DWORD type = REG_EXPAND_SZ;
    RegQueryValueExW(hk, L"Path", NULL, &type, (LPBYTE)cur, &sz);

    wchar_t cur_low[4096], dir_low[MAX_PATH];
    wcscpy_s(cur_low, 4096, cur); _wcslwr_s(cur_low, 4096);
    wcscpy_s(dir_low, MAX_PATH, dir); _wcslwr_s(dir_low, MAX_PATH);
    if (!wcsstr(cur_low, dir_low)) {
        wchar_t next[4096];
        if (wcslen(cur) > 0 && cur[wcslen(cur) - 1] != L';')
            swprintf_s(next, 4096, L"%s;%s", cur, dir);
        else
            swprintf_s(next, 4096, L"%s%s", cur, dir);
        RegSetValueExW(hk, L"Path", 0, REG_EXPAND_SZ, (const BYTE*)next, (DWORD)((wcslen(next) + 1) * sizeof(wchar_t)));
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"Environment", SMTO_ABORTIFHUNG, 1000, NULL);
    }
    RegCloseKey(hk);
    return true;
}

static void remove_from_user_path(const wchar_t* dir) {
    HKEY hk;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Environment", 0, KEY_READ | KEY_WRITE, &hk) != ERROR_SUCCESS)
        return;
    wchar_t cur[4096] = {0};
    DWORD sz = sizeof(cur) - sizeof(wchar_t);
    DWORD type = REG_EXPAND_SZ;
    if (RegQueryValueExW(hk, L"Path", NULL, &type, (LPBYTE)cur, &sz) == ERROR_SUCCESS) {
        wchar_t out[4096] = {0};
        wchar_t* ctx = NULL;
        wchar_t* tok = wcstok_s(cur, L";", &ctx);
        while (tok) {
            if (_wcsicmp(tok, dir) != 0) {
                if (wcslen(out) > 0) wcscat_s(out, 4096, L";");
                wcscat_s(out, 4096, tok);
            }
            tok = wcstok_s(NULL, L";", &ctx);
        }
        RegSetValueExW(hk, L"Path", 0, REG_EXPAND_SZ, (const BYTE*)out, (DWORD)((wcslen(out) + 1) * sizeof(wchar_t)));
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"Environment", SMTO_ABORTIFHUNG, 1000, NULL);
    }
    RegCloseKey(hk);
}

static void write_uninstall_entry(const wchar_t* dir, const wchar_t* exe_path, const wchar_t* uninst_exe) {
    HKEY hk;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, UNINST_KEY, 0, NULL, 0, KEY_WRITE, NULL, &hk, NULL) != ERROR_SUCCESS)
        return;
    wchar_t uninst_cmd[MAX_PATH + 32];
    swprintf_s(uninst_cmd, MAX_PATH + 32, L"\"%s\" --uninstall", uninst_exe);
    RegSetValueExW(hk, L"DisplayName", 0, REG_SZ, (const BYTE*)APP_NAME, (DWORD)((wcslen(APP_NAME) + 1) * sizeof(wchar_t)));
    RegSetValueExW(hk, L"DisplayVersion", 0, REG_SZ, (const BYTE*)APP_VERSION, (DWORD)((wcslen(APP_VERSION) + 1) * sizeof(wchar_t)));
    RegSetValueExW(hk, L"Publisher", 0, REG_SZ, (const BYTE*)APP_NAME, (DWORD)((wcslen(APP_NAME) + 1) * sizeof(wchar_t)));
    RegSetValueExW(hk, L"InstallLocation", 0, REG_SZ, (const BYTE*)dir, (DWORD)((wcslen(dir) + 1) * sizeof(wchar_t)));
    RegSetValueExW(hk, L"DisplayIcon", 0, REG_SZ, (const BYTE*)exe_path, (DWORD)((wcslen(exe_path) + 1) * sizeof(wchar_t)));
    RegSetValueExW(hk, L"UninstallString", 0, REG_SZ, (const BYTE*)uninst_cmd, (DWORD)((wcslen(uninst_cmd) + 1) * sizeof(wchar_t)));
    DWORD no_modify = 1;
    RegSetValueExW(hk, L"NoModify", 0, REG_DWORD, (const BYTE*)&no_modify, sizeof(DWORD));
    RegSetValueExW(hk, L"NoRepair", 0, REG_DWORD, (const BYTE*)&no_modify, sizeof(DWORD));
    RegCloseKey(hk);
}

static void browse_folder(HWND hwnd) {
    IFileDialog* pfd = NULL;
    if (SUCCEEDED(CoCreateInstance(&CLSID_FileOpenDialog, NULL, CLSCTX_INPROC_SERVER, &IID_IFileDialog, (void**)&pfd))) {
        DWORD opts = 0;
        pfd->lpVtbl->GetOptions(pfd, &opts);
        pfd->lpVtbl->SetOptions(pfd, opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
        pfd->lpVtbl->SetTitle(pfd, L"choose install folder for yuukii");
        if (SUCCEEDED(pfd->lpVtbl->Show(pfd, hwnd))) {
            IShellItem* psi = NULL;
            if (SUCCEEDED(pfd->lpVtbl->GetResult(pfd, &psi))) {
                PWSTR path = NULL;
                if (SUCCEEDED(psi->lpVtbl->GetDisplayName(psi, SIGDN_FILESYSPATH, &path))) {
                    wcscpy_s(g_install_dir, MAX_PATH, path);
                    CoTaskMemFree(path);
                }
                psi->lpVtbl->Release(psi);
            }
        }
        pfd->lpVtbl->Release(pfd);
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

static void start_install(HWND hwnd) {
    g_state = STATE_INSTALLING;
    g_log_count = 0;
    g_progress = 0;
    g_install_step = 0;
    wcscpy_s(g_status, 128, L"installing...");
    SetTimer(hwnd, TIMER_STEP, 180, NULL);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void run_next_install_step(HWND hwnd) {
    wchar_t path[MAX_PATH];
    wchar_t exe_path[MAX_PATH];
    wchar_t uninst_exe[MAX_PATH];
    swprintf_s(exe_path, MAX_PATH, L"%s\\yuukii.exe", g_install_dir);
    swprintf_s(uninst_exe, MAX_PATH, L"%s\\yuukii-uninstall.exe", g_install_dir);

    switch (g_install_step) {
        case 0:
            SHCreateDirectoryExW(NULL, g_install_dir, NULL);
            add_log(L"created install directory", 1);
            g_progress = 15;
            break;
        case 1:
            if (!extract_resource_to_file(IDR_YUUKII_EXE, exe_path)) {
                add_log(L"failed to write yuukii.exe (close yuukii if running)", 2);
                wcscpy_s(g_err_msg, 256, L"could not write yuukii.exe. close yuukii and retry.");
                g_state = STATE_ERROR;
                KillTimer(hwnd, TIMER_STEP);
                wcscpy_s(g_status, 128, L"error");
                InvalidateRect(hwnd, NULL, FALSE);
                return;
            }
            add_log(L"extracted yuukii.exe", 1);
            g_progress = 48;
            break;
        case 2:
            swprintf_s(path, MAX_PATH, L"%s\\vcruntime140.dll", g_install_dir);
            if (!extract_resource_to_file(IDR_VCRUNTIME, path)) {
                add_log(L"failed to write vcruntime140.dll", 2);
                g_state = STATE_ERROR;
                KillTimer(hwnd, TIMER_STEP);
                InvalidateRect(hwnd, NULL, FALSE);
                return;
            }
            add_log(L"extracted vcruntime140.dll", 1);
            g_progress = 64;
            break;
        case 3:
            swprintf_s(path, MAX_PATH, L"%s\\README.txt", g_install_dir);
            extract_resource_to_file(IDR_README, path);
            swprintf_s(path, MAX_PATH, L"%s\\fastfetch.exe", g_install_dir);
            extract_resource_to_file(IDR_FASTFETCH, path);
            swprintf_s(path, MAX_PATH, L"%s\\lua55.dll", g_install_dir);
            extract_resource_to_file(IDR_LUA55, path);
            swprintf_s(path, MAX_PATH, L"%s\\oh-my-posh.exe", g_install_dir);
            extract_resource_to_file(IDR_OHMYPOSH, path);
            add_log(L"extracted fastfetch, lua55.dll, oh-my-posh, README.txt", 1);
            g_progress = 76;
            break;
        case 4: {
            // Copy self as uninstaller
            wchar_t self_path[MAX_PATH];
            GetModuleFileNameW(NULL, self_path, MAX_PATH);
            CopyFileW(self_path, uninst_exe, FALSE);
            write_uninstall_entry(g_install_dir, exe_path, uninst_exe);
            // Start menu shortcut
            wchar_t sm[MAX_PATH];
            if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, sm))) {
                swprintf_s(path, MAX_PATH, L"%s\\yuukii.lnk", sm);
                create_shortcut(path, exe_path, g_install_dir, L"yuukii - a terminal for AI agents");
            }
            add_log(L"registered start menu + installed apps", 1);
            g_progress = 88;
            break;
        }
        case 5:
            if (g_opt_desktop) {
                wchar_t dk[MAX_PATH];
                if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, dk))) {
                    swprintf_s(path, MAX_PATH, L"%s\\yuukii.lnk", dk);
                    create_shortcut(path, exe_path, g_install_dir, L"yuukii - a terminal for AI agents");
                }
                add_log(L"created desktop shortcut", 1);
            } else {
                add_log(L"skipped desktop shortcut", 0);
            }
            if (g_opt_path) {
                add_to_user_path(g_install_dir);
                add_log(L"added yuukii to user PATH", 1);
            } else {
                add_log(L"skipped PATH update", 0);
            }
            g_progress = 100;
            break;
        case 6:
            KillTimer(hwnd, TIMER_STEP);
            g_state = STATE_DONE;
            wcscpy_s(g_status, 128, L"done  \u00B7  settings live in %APPDATA%\\yuukii");
            add_log(L"yuukii 0.1.3 is ready.", 1);
            InvalidateRect(hwnd, NULL, FALSE);
            return;
    }
    g_install_step++;
    InvalidateRect(hwnd, NULL, FALSE);
}

static void launch_and_close(HWND hwnd) {
    wchar_t exe_path[MAX_PATH];
    swprintf_s(exe_path, MAX_PATH, L"%s\\yuukii.exe", g_install_dir);
    ShellExecuteW(NULL, L"open", exe_path, NULL, g_install_dir, SW_SHOWNORMAL);
    DestroyWindow(hwnd);
}

static void do_uninstall(void) {
    HKEY hk;
    wchar_t dir[MAX_PATH] = {0};
    DWORD sz = sizeof(dir);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, UNINST_KEY, 0, KEY_READ, &hk) == ERROR_SUCCESS) {
        RegQueryValueExW(hk, L"InstallLocation", NULL, NULL, (LPBYTE)dir, &sz);
        RegCloseKey(hk);
    }
    if (wcslen(dir) > 0) {
        remove_from_user_path(dir);
        wchar_t p[MAX_PATH];
        swprintf_s(p, MAX_PATH, L"%s\\yuukii.exe", dir); DeleteFileW(p);
        swprintf_s(p, MAX_PATH, L"%s\\vcruntime140.dll", dir); DeleteFileW(p);
        swprintf_s(p, MAX_PATH, L"%s\\fastfetch.exe", dir); DeleteFileW(p);
        swprintf_s(p, MAX_PATH, L"%s\\lua55.dll", dir); DeleteFileW(p);
        swprintf_s(p, MAX_PATH, L"%s\\oh-my-posh.exe", dir); DeleteFileW(p);
        swprintf_s(p, MAX_PATH, L"%s\\README.txt", dir); DeleteFileW(p);
        RemoveDirectoryW(dir);
    }
    // Remove Explorer right-click context menu entries cleanly.
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\Background\\shell\\Yuukii");
    RegDeleteTreeW(HKEY_CURRENT_USER, L"Software\\Classes\\Directory\\shell\\Yuukii");
    static const wchar_t *exts[] = { L".ps1", L".bat", L".cmd", L".sh", L".py", L".js", L".ts", L".rs", L".go", L".rb", L".lua" };
    for (size_t i = 0; i < sizeof(exts) / sizeof(exts[0]); i++) {
        wchar_t kp[256];
        swprintf_s(kp, 256, L"Software\\Classes\\SystemFileAssociations\\%ls\\shell\\Yuukii", exts[i]);
        RegDeleteTreeW(HKEY_CURRENT_USER, kp);
    }
    wchar_t lnk[MAX_PATH];
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_PROGRAMS, NULL, 0, lnk))) {
        wcscat_s(lnk, MAX_PATH, L"\\yuukii.lnk"); DeleteFileW(lnk);
    }
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_DESKTOPDIRECTORY, NULL, 0, lnk))) {
        wcscat_s(lnk, MAX_PATH, L"\\yuukii.lnk"); DeleteFileW(lnk);
    }
    RegDeleteKeyW(HKEY_CURRENT_USER, UNINST_KEY);
    MessageBoxW(NULL, L"yuukii was removed.\nyour settings in %APPDATA%\\yuukii were kept.", L"yuukii uninstall", MB_OK | MB_ICONINFORMATION);
}

static void paint_ui(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC real = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    int W = rc.right, H = rc.bottom;

    HDC hdc = CreateCompatibleDC(real);
    HBITMAP bmp = CreateCompatibleBitmap(real, W, H);
    HBITMAP old_bmp = (HBITMAP)SelectObject(hdc, bmp);

    // Base Ink background
    fill_rect_col(hdc, rc, COL_INK);

    // 1. Top title bar (PANEL)
    RECT bar = {0, 0, W, BAR_H};
    fill_rect_col(hdc, bar, COL_PANEL);
    RECT bar_line = {0, BAR_H - 1, W, BAR_H};
    fill_rect_col(hdc, bar_line, COL_LINE);

    // Top-left title
    RECT tr = {14, 0, 300, BAR_H};
    draw_text_at(hdc, g_font_sm, COL_SNOW, tr, L"yuukii setup  \u00B7  0.1.0", DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Window buttons (square, crisp)
    r_btn_min   = (RECT){W - 88, 0, W - 44, BAR_H - 1};
    r_btn_close = (RECT){W - 44, 0, W,      BAR_H - 1};
    if (g_hover_id == 10) fill_rect_col(hdc, r_btn_min, COL_HOVER);
    if (g_hover_id == 11) fill_rect_col(hdc, r_btn_close, COL_REMOVED);
    draw_text_at(hdc, g_font_sm, COL_FROST, r_btn_min, L"\u2500", DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    draw_text_at(hdc, g_font_sm, g_hover_id == 11 ? COL_INK : COL_FROST, r_btn_close, L"\u00D7", DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // 2. Hero area: square-dot 雪 mark + dot wordmark + tagline
    int hero_top = BAR_H;
    int mark_step = 4, mark_dot = 3;
    int mark_ox = 42, mark_oy = hero_top + 26;
    for (int i = 0; i < (int)(sizeof(MARK_STROKES)/sizeof(MARK_STROKES[0])); i++) {
        Stroke s = MARK_STROKES[i];
        for (int y = s.y0; y <= s.y1; y++) {
            for (int x = s.x0; x <= s.x1; x++) {
                RECT d = {mark_ox + x*mark_step, mark_oy + y*mark_step, mark_ox + x*mark_step + mark_dot, mark_oy + y*mark_step + mark_dot};
                fill_rect_col(hdc, d, COL_SNOW);
            }
        }
    }
    // Four animated flakes falling smoothly 0 -> 1 -> 2 dots
    int fall = g_flake_phase % 3;
    for (int i = 0; i < 4; i++) {
        int fx = FLAKES[i][0], fy = FLAKES[i][1] + fall;
        static const int dd[4][2] = {{0,0},{1,0},{2,1},{3,1}};
        for (int j = 0; j < 4; j++) {
            int px = mark_ox + (fx + dd[j][0]) * mark_step;
            int py = mark_oy + (fy + dd[j][1]) * mark_step;
            RECT d = {px, py, px + mark_dot, py + mark_dot};
            fill_rect_col(hdc, d, COL_FLAKE);
        }
    }

    // Wordmark beside mark (square dots, step 4, dot 3)
    int wox = 172, woy = hero_top + 46;
    for (int r = 0; r < 10; r++) {
        for (int c = 0; WORDMARK[r][c]; c++) {
            char ch = WORDMARK[r][c];
            if (ch == '#' || ch == 'o') {
                RECT d = {wox + c*4, woy + r*4, wox + c*4 + 3, woy + r*4 + 3};
                fill_rect_col(hdc, d, ch == 'o' ? COL_FLAKE : COL_SNOW);
            }
        }
    }
    RECT tag_r = {172, hero_top + 96, W - 36, hero_top + 124};
    draw_text_at(hdc, g_font, COL_FROST, tag_r, L"snow settles. the work stays.", DT_LEFT | DT_TOP | DT_SINGLELINE);

    // 1px divider below hero
    int body_top = hero_top + HERO_H;
    RECT mid_line = {0, body_top, W, body_top + 1};
    fill_rect_col(hdc, mid_line, COL_LINE);

    // 3. Body area
    int by = body_top + 22;
    if (g_state == STATE_CONFIG) {
        // Path label + input box + browse button
        RECT lbl_r = {42, by, 120, by + 32};
        draw_text_at(hdc, g_font_sm, COL_FROST, lbl_r, L"path", DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        RECT box_r = {104, by, W - 126, by + 32};
        fill_rect_col(hdc, box_r, COL_PANEL);
        frame_rect_col(hdc, box_r, COL_LINE);
        RECT box_txt = {114, by, W - 134, by + 32};
        draw_text_at(hdc, g_font_sm, COL_SNOW, box_txt, g_install_dir, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_PATH_ELLIPSIS);

        r_browse = (RECT){W - 118, by, W - 42, by + 32};
        fill_rect_col(hdc, r_browse, g_hover_id == 4 ? COL_HOVER : COL_PANEL);
        frame_rect_col(hdc, r_browse, g_focus == 4 ? COL_FLAKE : COL_LINE);
        draw_text_at(hdc, g_font_sm, COL_SNOW, r_browse, L"browse", DT_CENTER | DT_VCENTER | DT_SINGLELINE);

        // Square ASCII checkboxes
        int cy = by + 56;
        struct { RECT* r; bool val; int id; const wchar_t* label; } opts[3] = {
            { &r_chk_desktop, g_opt_desktop, 1, L"create desktop shortcut" },
            { &r_chk_path,    g_opt_path,    2, L"add yuukii to PATH (run from any terminal)" },
            { &r_chk_launch,  g_opt_launch,  3, L"launch yuukii when finished" },
        };
        for (int i = 0; i < 3; i++) {
            *opts[i].r = (RECT){42, cy, W - 42, cy + 32};
            if (g_hover_id == opts[i].id) fill_rect_col(hdc, *opts[i].r, COL_PANEL);
            if (g_focus == opts[i].id) frame_rect_col(hdc, *opts[i].r, COL_FLAKE);
            wchar_t line[128];
            swprintf_s(line, 128, L"[%c]  %s", opts[i].val ? L'x' : L' ', opts[i].label);
            RECT tr2 = {54, cy, W - 54, cy + 32};
            draw_text_at(hdc, g_font_sm, opts[i].val ? COL_SNOW : COL_FROST, tr2, line, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            // Highlight the 'x' mark in Flake
            if (opts[i].val) {
                RECT xr = {54, cy, 86, cy + 32};
                draw_text_at(hdc, g_font_sm, COL_FLAKE, xr, L"[x]", DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            }
            cy += 38;
        }
    } else {
        // Installing / Done / Error: live terminal log + square progress bar
        int bar_x = 42, bar_w = W - 84, bar_y = by + 6, bar_h = 12;
        RECT p_bg = {bar_x, bar_y, bar_x + bar_w, bar_y + bar_h};
        fill_rect_col(hdc, p_bg, COL_PANEL);
        frame_rect_col(hdc, p_bg, COL_LINE);
        int fill_w = (bar_w - 2) * g_progress / 100;
        if (fill_w > 0) {
            RECT p_fill = {bar_x + 1, bar_y + 1, bar_x + 1 + fill_w, bar_y + bar_h - 1};
            fill_rect_col(hdc, p_fill, g_state == STATE_DONE ? COL_ADDED : (g_state == STATE_ERROR ? COL_REMOVED : COL_FLAKE));
        }

        wchar_t pct[32];
        swprintf_s(pct, 32, L"%3d%%", g_progress);
        RECT pct_r = {bar_x, bar_y + 18, bar_x + bar_w, bar_y + 38};
        draw_text_at(hdc, g_font_sm, COL_FROST, pct_r, g_state == STATE_DONE ? L"complete" : (g_state == STATE_ERROR ? g_err_msg : L"writing files..."), DT_LEFT | DT_TOP | DT_SINGLELINE);
        draw_text_at(hdc, g_font_sm, g_state == STATE_DONE ? COL_ADDED : COL_SNOW, pct_r, pct, DT_RIGHT | DT_TOP | DT_SINGLELINE);

        int ly = by + 54;
        for (int i = 0; i < g_log_count; i++) {
            RECT lr_tag = {42, ly, 92, ly + 22};
            RECT lr_msg = {96, ly, W - 42, ly + 22};
            const wchar_t* tag = g_log_ok[i] == 1 ? L"[ok]" : (g_log_ok[i] == 2 ? L"[err]" : L"[--]");
            COLORREF tc = g_log_ok[i] == 1 ? COL_ADDED : (g_log_ok[i] == 2 ? COL_REMOVED : COL_FROST);
            draw_text_at(hdc, g_font_sm, tc, lr_tag, tag, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            draw_text_at(hdc, g_font_sm, g_log_ok[i] == 2 ? COL_REMOVED : COL_SNOW, lr_msg, g_logs[i], DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            ly += 20;
        }
    }

    // 4. Bottom action bar (PANEL)
    int foot_top = H - FOOT_H;
    RECT foot = {0, foot_top, W, H};
    fill_rect_col(hdc, foot, COL_PANEL);
    RECT foot_line = {0, foot_top, W, foot_top + 1};
    fill_rect_col(hdc, foot_line, COL_LINE);

    RECT st_r = {42, foot_top, W - 270, H};
    draw_text_at(hdc, g_font_sm, COL_FROST, st_r, g_status, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    r_btn_secondary = (RECT){W - 252, foot_top + 12, W - 166, H - 12};
    r_btn_primary   = (RECT){W - 156, foot_top + 12, W - 42,  H - 12};

    const wchar_t* sec_lbl = (g_state == STATE_DONE) ? L"close" : L"cancel";
    const wchar_t* pri_lbl = (g_state == STATE_DONE) ? L"launch" : (g_state == STATE_ERROR ? L"retry" : (g_state == STATE_INSTALLING ? L"..." : L"install"));

    fill_rect_col(hdc, r_btn_secondary, g_hover_id == 21 ? COL_HOVER : COL_INK);
    frame_rect_col(hdc, r_btn_secondary, COL_LINE);
    draw_text_at(hdc, g_font_sm, COL_FROST, r_btn_secondary, sec_lbl, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    COLORREF pri_bg = (g_state == STATE_INSTALLING) ? COL_LINE : (g_state == STATE_DONE ? COL_ADDED : COL_FLAKE);
    fill_rect_col(hdc, r_btn_primary, pri_bg);
    if (g_focus == 0) {
        RECT fr = {r_btn_primary.left - 2, r_btn_primary.top - 2, r_btn_primary.right + 2, r_btn_primary.bottom + 2};
        frame_rect_col(hdc, fr, COL_SNOW);
    }
    draw_text_at(hdc, g_font_bold, COL_INK, r_btn_primary, pri_lbl, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    // Outer 1px border (crisp square frame)
    frame_rect_col(hdc, rc, COL_LINE);

    BitBlt(real, 0, 0, W, H, hdc, 0, 0, SRCCOPY);
    SelectObject(hdc, old_bmp);
    DeleteObject(bmp);
    DeleteDC(hdc);
    EndPaint(hwnd, &ps);
}

static void handle_click(HWND hwnd, int x, int y) {
    POINT pt = {x, y};
    if (PtInRect(&r_btn_close, pt)) { DestroyWindow(hwnd); return; }
    if (PtInRect(&r_btn_min, pt))   { ShowWindow(hwnd, SW_MINIMIZE); return; }
    if (PtInRect(&r_btn_secondary, pt)) { DestroyWindow(hwnd); return; }

    if (g_state == STATE_CONFIG) {
        if (PtInRect(&r_browse, pt)) { browse_folder(hwnd); return; }
        if (PtInRect(&r_chk_desktop, pt)) { g_opt_desktop = !g_opt_desktop; g_focus = 1; InvalidateRect(hwnd, NULL, FALSE); return; }
        if (PtInRect(&r_chk_path, pt))    { g_opt_path = !g_opt_path; g_focus = 2; InvalidateRect(hwnd, NULL, FALSE); return; }
        if (PtInRect(&r_chk_launch, pt))  { g_opt_launch = !g_opt_launch; g_focus = 3; InvalidateRect(hwnd, NULL, FALSE); return; }
        if (PtInRect(&r_btn_primary, pt)) { start_install(hwnd); return; }
    } else if (g_state == STATE_DONE) {
        if (PtInRect(&r_btn_primary, pt)) { launch_and_close(hwnd); return; }
    } else if (g_state == STATE_ERROR) {
        if (PtInRect(&r_btn_primary, pt)) { start_install(hwnd); return; }
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            SetTimer(hwnd, TIMER_ANIM, 420, NULL);
            return 0;
        case WM_TIMER:
            if (wp == TIMER_ANIM) {
                g_anim_tick++;
                if (g_state != STATE_DONE) g_flake_phase = (g_flake_phase + 1) % 3;
                else g_flake_phase = 0;
                RECT hero = {0, BAR_H, WIN_W, BAR_H + HERO_H};
                InvalidateRect(hwnd, &hero, FALSE);
            } else if (wp == TIMER_STEP) {
                run_next_install_step(hwnd);
            }
            return 0;
        case WM_NCHITTEST: {
            POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            ScreenToClient(hwnd, &pt);
            if (pt.y < BAR_H && pt.x < WIN_W - 88) return HTCAPTION;
            return HTCLIENT;
        }
        case WM_MOUSEMOVE: {
            POINT pt = {GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
            int nid = -1;
            if (PtInRect(&r_btn_min, pt)) nid = 10;
            else if (PtInRect(&r_btn_close, pt)) nid = 11;
            else if (PtInRect(&r_btn_secondary, pt)) nid = 21;
            else if (g_state == STATE_CONFIG && PtInRect(&r_browse, pt)) nid = 4;
            else if (g_state == STATE_CONFIG && PtInRect(&r_chk_desktop, pt)) nid = 1;
            else if (g_state == STATE_CONFIG && PtInRect(&r_chk_path, pt)) nid = 2;
            else if (g_state == STATE_CONFIG && PtInRect(&r_chk_launch, pt)) nid = 3;
            if (nid != g_hover_id) {
                g_hover_id = nid;
                SetCursor(LoadCursorW(NULL, nid >= 0 ? IDC_HAND : IDC_ARROW));
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;
        }
        case WM_LBUTTONDOWN:
            handle_click(hwnd, GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
            return 0;
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE) { DestroyWindow(hwnd); return 0; }
            if (wp == VK_RETURN) {
                if (g_state == STATE_CONFIG || g_state == STATE_ERROR) start_install(hwnd);
                else if (g_state == STATE_DONE) launch_and_close(hwnd);
                return 0;
            }
            if (g_state == STATE_CONFIG) {
                if (wp == VK_TAB) { g_focus = (g_focus + 1) % 5; InvalidateRect(hwnd, NULL, FALSE); }
                else if (wp == VK_SPACE) {
                    if (g_focus == 1) g_opt_desktop = !g_opt_desktop;
                    else if (g_focus == 2) g_opt_path = !g_opt_path;
                    else if (g_focus == 3) g_opt_launch = !g_opt_launch;
                    else if (g_focus == 4) browse_folder(hwnd);
                    else if (g_focus == 0) start_install(hwnd);
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
            return 0;
        case WM_PAINT:
            paint_ui(hwnd);
            return 0;
        case WM_ERASEBKGND:
            return 1;
        case WM_DESTROY:
            KillTimer(hwnd, TIMER_ANIM);
            KillTimer(hwnd, TIMER_STEP);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE hPrev, LPWSTR cmdLine, int show) {
    (void)hPrev; (void)show;
    if (cmdLine && wcsstr(cmdLine, L"--uninstall")) {
        do_uninstall();
        return 0;
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);

    // Default install path: %LOCALAPPDATA%\Programs\yuukii
    wchar_t local[MAX_PATH] = {0};
    if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_LOCAL_APPDATA, NULL, 0, local)))
        swprintf_s(g_install_dir, MAX_PATH, L"%s\\Programs\\yuukii", local);
    else
        wcscpy_s(g_install_dir, MAX_PATH, L"C:\\yuukii");

    g_font      = CreateFontW(-14, 0, 0, 0, FW_NORMAL,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Cascadia Mono");
    g_font_bold = CreateFontW(-14, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Cascadia Mono");
    g_font_sm   = CreateFontW(-13, 0, 0, 0, FW_NORMAL,   FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH | FF_MODERN, L"Cascadia Mono");

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpszClassName = L"YuukiiSetupWindow";
    RegisterClassW(&wc);

    int sx = (GetSystemMetrics(SM_CXSCREEN) - WIN_W) / 2;
    int sy = (GetSystemMetrics(SM_CYSCREEN) - WIN_H) / 2;

    g_hwnd = CreateWindowExW(
        0, wc.lpszClassName, L"yuukii setup",
        WS_POPUP | WS_MINIMIZEBOX,
        sx, sy, WIN_W, WIN_H,
        NULL, NULL, hInst, NULL
    );
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    DeleteObject(g_font);
    DeleteObject(g_font_bold);
    DeleteObject(g_font_sm);
    CoUninitialize();
    return 0;
}
