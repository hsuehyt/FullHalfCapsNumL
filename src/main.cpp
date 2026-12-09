// FullHalfCapsNumL
// Shows IME full-width / half-width, Caps Lock and Num Lock status as
// three icons in the Windows notification area (system tray).
//
// MIT License - see LICENSE.

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00  // Windows 10+
#endif

#include <windows.h>
#include <shellapi.h>
#include <imm.h>
#include <string>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "imm32.lib")
#endif

#ifndef IMC_GETCONVERSIONMODE
#define IMC_GETCONVERSIONMODE 0x0001
#endif
#ifndef IMC_GETOPENSTATUS
#define IMC_GETOPENSTATUS 0x0005
#endif

// ---------------------------------------------------------------------------
// Constants
// ---------------------------------------------------------------------------

static const wchar_t* kAppName      = L"FullHalfCapsNumL";
static const wchar_t* kVersion      = L"1.1.0";
static const wchar_t* kRepoUrl      = L"https://github.com/hsuehyt/FullHalfCapsNumL";
static const wchar_t* kWindowClass  = L"FullHalfCapsNumL_HiddenWindow";
static const wchar_t* kMutexName    = L"Local\\FullHalfCapsNumL_SingleInstance";
static const wchar_t* kRunKey       = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static const wchar_t* kSettingsKey  = L"Software\\FullHalfCapsNumL";
static const wchar_t* kThemeKey     = L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

static const UINT WM_TRAY      = WM_APP + 1;
static const UINT_PTR kTimerId = 1;
static const UINT kPollMs      = 200;

enum IconId : UINT { ID_WIDTH = 1, ID_CAPS = 2, ID_NUM = 3 };

enum MenuId : UINT { IDM_AUTOSTART = 100, IDM_ABOUT = 101, IDM_EXIT = 102 };

// Width state shown by the first icon.
enum WidthState { WIDTH_UNKNOWN = -1, WIDTH_HALF = 0, WIDTH_FULL = 1, WIDTH_NO_IME = 2 };

// ---------------------------------------------------------------------------
// Globals
// ---------------------------------------------------------------------------

static HINSTANCE g_inst = nullptr;
static HWND      g_hwnd = nullptr;
static UINT      g_taskbarCreatedMsg = 0;

static int  g_width = WIDTH_UNKNOWN;
static int  g_caps  = -1;
static int  g_num   = -1;
static bool g_lightTaskbar = false;

static HICON g_iconWidth = nullptr;
static HICON g_iconCaps  = nullptr;
static HICON g_iconNum   = nullptr;

// ---------------------------------------------------------------------------
// Registry helpers
// ---------------------------------------------------------------------------

static std::wstring ExePath() {
    wchar_t buf[MAX_PATH * 2] = {};
    DWORD n = GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
    return std::wstring(buf, n);
}

static std::wstring RunCommand() {
    return L"\"" + ExePath() + L"\"";
}

static bool ReadRunValue(std::wstring* out) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunKey, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS)
        return false;
    wchar_t buf[MAX_PATH * 2 + 8] = {};
    DWORD size = sizeof(buf) - sizeof(wchar_t), type = 0;
    LONG r = RegQueryValueExW(key, kAppName, nullptr, &type, (BYTE*)buf, &size);
    RegCloseKey(key);
    if (r != ERROR_SUCCESS || (type != REG_SZ && type != REG_EXPAND_SZ)) return false;
    if (out) *out = buf;
    return true;
}

static bool IsAutostartEnabled() { return ReadRunValue(nullptr); }

static void SetAutostart(bool enable) {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kRunKey, 0, nullptr, 0, KEY_SET_VALUE, nullptr,
                        &key, nullptr) != ERROR_SUCCESS)
        return;
    if (enable) {
        std::wstring cmd = RunCommand();
        RegSetValueExW(key, kAppName, 0, REG_SZ, (const BYTE*)cmd.c_str(),
                       (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
    } else {
        RegDeleteValueW(key, kAppName);
    }
    RegCloseKey(key);
}

// On first run, turn autostart on. Afterwards respect the user's choice, but
// keep the registered path current if the exe has been moved.
static void InitAutostart() {
    HKEY key;
    DWORD initialized = 0;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, kSettingsKey, 0, nullptr, 0,
                        KEY_QUERY_VALUE | KEY_SET_VALUE, nullptr, &key, nullptr) != ERROR_SUCCESS)
        return;
    DWORD size = sizeof(initialized);
    RegQueryValueExW(key, L"Initialized", nullptr, nullptr, (BYTE*)&initialized, &size);
    if (!initialized) {
        SetAutostart(true);
        initialized = 1;
        RegSetValueExW(key, L"Initialized", 0, REG_DWORD, (const BYTE*)&initialized,
                       sizeof(initialized));
    } else {
        std::wstring current;
        if (ReadRunValue(&current) && _wcsicmp(current.c_str(), RunCommand().c_str()) != 0)
            SetAutostart(true);
    }
    RegCloseKey(key);
}

static bool ReadLightTaskbar() {
    DWORD value = 0, size = sizeof(value);
    // SystemUsesLightTheme: 1 = light taskbar, 0 (or missing) = dark taskbar.
    if (RegGetValueW(HKEY_CURRENT_USER, kThemeKey, L"SystemUsesLightTheme", RRF_RT_REG_DWORD,
                     nullptr, &value, &size) == ERROR_SUCCESS)
        return value != 0;
    return false;
}

// ---------------------------------------------------------------------------
// Icon drawing
// ---------------------------------------------------------------------------

static int IconSize() {
    UINT dpi = GetDpiForSystem();
    int s = GetSystemMetricsForDpi(SM_CXSMICON, dpi);
    return s > 0 ? s : 16;
}

// Icon styles.
//   STYLE_PLAIN : the character alone, as large as the icon allows.
//   STYLE_FILLED: a solid rounded square with the character cut out of it.
enum IconStyle { STYLE_PLAIN, STYLE_FILLED };

// Draws `text` and returns a 32-bit alpha icon in the taskbar's text color.
// `dim` draws the whole icon at reduced opacity (used for "off" states).
static HICON MakeIcon(const wchar_t* text, bool cjk, bool dim, IconStyle style) {
    const int size = IconSize();
    const double scale = size / 16.0;

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = size;
    bmi.bmiHeader.biHeight      = -size;  // top-down
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(nullptr);
    HDC dc = CreateCompatibleDC(screen);
    void* bits = nullptr;
    HBITMAP color = CreateDIBSection(screen, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, screen);
    if (!color || !bits) {
        DeleteDC(dc);
        if (color) DeleteObject(color);
        return nullptr;
    }
    HGDIOBJ oldBmp = SelectObject(dc, color);

    // Render in grayscale; the brightness becomes the alpha channel.
    RECT rc = {0, 0, size, size};
    FillRect(dc, &rc, (HBRUSH)GetStockObject(BLACK_BRUSH));

    COLORREF textColor = RGB(255, 255, 255);
    double fontScale;
    if (style == STYLE_FILLED) {
        // White rounded square; the text is drawn in black, which cuts it out.
        HGDIOBJ oldPen = SelectObject(dc, GetStockObject(NULL_PEN));
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(WHITE_BRUSH));
        int radius = (int)(6 * scale + 0.5);
        // With NULL_PEN, RoundRect leaves out the right and bottom edge, so add 1.
        RoundRect(dc, 0, 0, size + 1, size + 1, radius, radius);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        textColor = RGB(0, 0, 0);
        fontScale = cjk ? 0.80 : 0.88;
    } else {
        fontScale = 1.0;
    }

    int fontPx = (int)(size * fontScale + 0.5);
    HFONT font = CreateFontW(-fontPx, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE,
                             cjk ? L"Microsoft JhengHei UI" : L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, textColor);
    RECT textRc = rc;
    if (!cjk) OffsetRect(&textRc, 0, -(int)(1 * scale));  // Segoe UI sits a little low
    DrawTextW(dc, text, -1, &textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    GdiFlush();

    // Convert brightness to premultiplied ARGB in the taskbar's text color.
    const BYTE fg = g_lightTaskbar ? 0 : 255;
    const double opacity = dim ? 0.45 : 1.0;
    DWORD* px = (DWORD*)bits;
    for (int i = 0; i < size * size; ++i) {
        DWORD p = px[i];
        BYTE r = (BYTE)((p >> 16) & 0xFF), g = (BYTE)((p >> 8) & 0xFF), b = (BYTE)(p & 0xFF);
        BYTE lum = r > g ? (r > b ? r : b) : (g > b ? g : b);
        BYTE a = (BYTE)(lum * opacity + 0.5);
        BYTE c = (BYTE)(fg * a / 255);
        px[i] = ((DWORD)a << 24) | ((DWORD)c << 16) | ((DWORD)c << 8) | c;
    }

    SelectObject(dc, oldBmp);
    DeleteDC(dc);

    HBITMAP mask = CreateBitmap(size, size, 1, 1, nullptr);
    ICONINFO ii = {};
    ii.fIcon    = TRUE;
    ii.hbmMask  = mask;
    ii.hbmColor = color;
    HICON icon = CreateIconIndirect(&ii);
    DeleteObject(mask);
    DeleteObject(color);
    return icon;
}

// ---------------------------------------------------------------------------
// State reading
// ---------------------------------------------------------------------------

static bool IsShellTrayWindow(HWND hwnd) {
    wchar_t cls[64] = {};
    GetClassNameW(hwnd, cls, 64);
    return wcscmp(cls, L"Shell_TrayWnd") == 0 ||
           wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
           wcscmp(cls, L"NotifyIconOverflowWindow") == 0 ||
           wcscmp(cls, L"TopLevelWindowForOverflowXamlIsland") == 0;
}

// Returns WIDTH_* or WIDTH_UNKNOWN when the state should be left as is.
static int ReadWidthState() {
    HWND fg = GetForegroundWindow();
    if (!fg || fg == g_hwnd) return WIDTH_UNKNOWN;
    // Clicking the taskbar/tray moves focus to Explorer; keep the last state
    // instead of flickering to Explorer's input mode.
    if (IsShellTrayWindow(fg)) return WIDTH_UNKNOWN;

    DWORD tid = GetWindowThreadProcessId(fg, nullptr);
    HWND target = fg;
    GUITHREADINFO gti = {};
    gti.cbSize = sizeof(gti);
    if (GetGUIThreadInfo(tid, &gti) && gti.hwndFocus) target = gti.hwndFocus;

    HKL hkl = GetKeyboardLayout(tid);
    WORD lang = PRIMARYLANGID(LOWORD((ULONG_PTR)hkl));
    bool cjk = lang == LANG_CHINESE || lang == LANG_JAPANESE || lang == LANG_KOREAN;
    if (!cjk) return WIDTH_NO_IME;

    HWND imeWnd = ImmGetDefaultIMEWnd(target);
    if (!imeWnd) return WIDTH_UNKNOWN;

    DWORD_PTR open = 0, mode = 0;
    if (!SendMessageTimeoutW(imeWnd, WM_IME_CONTROL, IMC_GETOPENSTATUS, 0,
                             SMTO_ABORTIFHUNG | SMTO_BLOCK, 100, &open))
        return WIDTH_UNKNOWN;
    if (!open) return WIDTH_NO_IME;
    if (!SendMessageTimeoutW(imeWnd, WM_IME_CONTROL, IMC_GETCONVERSIONMODE, 0,
                             SMTO_ABORTIFHUNG | SMTO_BLOCK, 100, &mode))
        return WIDTH_UNKNOWN;
    return (mode & IME_CMODE_FULLSHAPE) ? WIDTH_FULL : WIDTH_HALF;
}

// ---------------------------------------------------------------------------
// Tray icons
// ---------------------------------------------------------------------------

static void FillNid(NOTIFYICONDATAW* nid, UINT id) {
    ZeroMemory(nid, sizeof(*nid));
    nid->cbSize = sizeof(*nid);
    nid->hWnd   = g_hwnd;
    nid->uID    = id;
}

static void SetTip(NOTIFYICONDATAW* nid, const wchar_t* tip) {
    lstrcpynW(nid->szTip, tip, (int)(sizeof(nid->szTip) / sizeof(nid->szTip[0])));
}

static const wchar_t* WidthTip(int s) {
    switch (s) {
        case WIDTH_FULL:   return L"全形 Full-width";
        case WIDTH_HALF:   return L"半形 Half-width";
        default:           return L"半形 Half-width (無輸入法 No IME)";
    }
}

static void RebuildIcon(UINT id) {
    HICON* slot = nullptr;
    HICON icon = nullptr;
    switch (id) {
        case ID_WIDTH:
            slot = &g_iconWidth;
            icon = MakeIcon(g_width == WIDTH_FULL ? L"全" : L"半", true,
                            g_width != WIDTH_FULL && g_width != WIDTH_HALF, STYLE_PLAIN);
            break;
        case ID_CAPS:
            slot = &g_iconCaps;
            icon = MakeIcon(g_caps == 1 ? L"A" : L"a", false, false, STYLE_FILLED);
            break;
        case ID_NUM:
            slot = &g_iconNum;
            icon = MakeIcon(L"1", false, g_num != 1, STYLE_FILLED);
            break;
    }
    if (!slot) return;
    if (*slot) DestroyIcon(*slot);
    *slot = icon;
}

static void UpdateTray(UINT id, bool add) {
    NOTIFYICONDATAW nid;
    FillNid(&nid, id);
    nid.uFlags = NIF_ICON | NIF_TIP | NIF_SHOWTIP;
    switch (id) {
        case ID_WIDTH:
            nid.hIcon = g_iconWidth;
            SetTip(&nid, WidthTip(g_width));
            break;
        case ID_CAPS:
            nid.hIcon = g_iconCaps;
            SetTip(&nid, g_caps == 1 ? L"Caps Lock: 大寫 ON" : L"Caps Lock: 小寫 OFF");
            break;
        case ID_NUM:
            nid.hIcon = g_iconNum;
            SetTip(&nid, g_num == 1 ? L"Num Lock: ON" : L"Num Lock: OFF");
            break;
    }
    if (add) {
        nid.uFlags |= NIF_MESSAGE;
        nid.uCallbackMessage = WM_TRAY;
        Shell_NotifyIconW(NIM_ADD, &nid);
        nid.uVersion = NOTIFYICON_VERSION_4;
        Shell_NotifyIconW(NIM_SETVERSION, &nid);
    } else {
        Shell_NotifyIconW(NIM_MODIFY, &nid);
    }
}

static void AddAllIcons() {
    // Order matters: icons added later appear further to the left in the tray,
    // so add Num Lock first to get  [全/半] [A/a] [1]  ... from left to right.
    UpdateTray(ID_NUM, true);
    UpdateTray(ID_CAPS, true);
    UpdateTray(ID_WIDTH, true);
}

static void RemoveAllIcons() {
    for (UINT id : {ID_WIDTH, ID_CAPS, ID_NUM}) {
        NOTIFYICONDATAW nid;
        FillNid(&nid, id);
        Shell_NotifyIconW(NIM_DELETE, &nid);
    }
}

static void RebuildAllIcons() {
    RebuildIcon(ID_WIDTH);
    RebuildIcon(ID_CAPS);
    RebuildIcon(ID_NUM);
}

static void Poll(bool force) {
    int width = ReadWidthState();
    if (width == WIDTH_UNKNOWN) width = (g_width == WIDTH_UNKNOWN) ? WIDTH_NO_IME : g_width;
    int caps = (GetKeyState(VK_CAPITAL) & 1) ? 1 : 0;
    int num  = (GetKeyState(VK_NUMLOCK) & 1) ? 1 : 0;

    if (force || width != g_width) { g_width = width; RebuildIcon(ID_WIDTH); UpdateTray(ID_WIDTH, false); }
    if (force || caps != g_caps)   { g_caps = caps;   RebuildIcon(ID_CAPS);  UpdateTray(ID_CAPS, false); }
    if (force || num != g_num)     { g_num = num;     RebuildIcon(ID_NUM);   UpdateTray(ID_NUM, false); }
}

// ---------------------------------------------------------------------------
// Menu
// ---------------------------------------------------------------------------

static void ShowMenu() {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING | (IsAutostartEnabled() ? MF_CHECKED : 0), IDM_AUTOSTART,
                L"開機時自動啟動 (Start with Windows)");
    AppendMenuW(menu, MF_STRING, IDM_ABOUT, L"關於 (About)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, IDM_EXIT, L"結束 (Exit)");

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(g_hwnd);
    UINT cmd = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY,
                                    pt.x, pt.y, 0, g_hwnd, nullptr);
    PostMessageW(g_hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);

    switch (cmd) {
        case IDM_AUTOSTART:
            SetAutostart(!IsAutostartEnabled());
            break;
        case IDM_ABOUT: {
            std::wstring msg = std::wstring(kAppName) + L" " + kVersion +
                L"\n\n在系統匣顯示 全形/半形、Caps Lock、Num Lock 狀態。\n"
                L"Shows full-width/half-width, Caps Lock and Num Lock status in the tray.\n\n" +
                kRepoUrl + L"\n\n要開啟 GitHub 頁面嗎？ Open the GitHub page?";
            if (MessageBoxW(g_hwnd, msg.c_str(), kAppName, MB_YESNO | MB_ICONINFORMATION) == IDYES)
                ShellExecuteW(nullptr, L"open", kRepoUrl, nullptr, nullptr, SW_SHOWNORMAL);
            break;
        }
        case IDM_EXIT:
            DestroyWindow(g_hwnd);
            break;
    }
}

// ---------------------------------------------------------------------------
// Window procedure
// ---------------------------------------------------------------------------

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == g_taskbarCreatedMsg && g_taskbarCreatedMsg != 0) {
        // Explorer restarted: the tray is empty again.
        AddAllIcons();
        return 0;
    }
    switch (msg) {
        case WM_TIMER:
            if (wp == kTimerId) Poll(false);
            return 0;

        case WM_TRAY:
            // NOTIFYICON_VERSION_4: LOWORD(lParam) is the event.
            if (LOWORD(lp) == WM_CONTEXTMENU || LOWORD(lp) == WM_RBUTTONUP) ShowMenu();
            return 0;

        case WM_SETTINGCHANGE:
            if (lp && lstrcmpiW((LPCWSTR)lp, L"ImmersiveColorSet") == 0) {
                bool light = ReadLightTaskbar();
                if (light != g_lightTaskbar) {
                    g_lightTaskbar = light;
                    RebuildAllIcons();
                    UpdateTray(ID_WIDTH, false);
                    UpdateTray(ID_CAPS, false);
                    UpdateTray(ID_NUM, false);
                }
            }
            return 0;

        case WM_DISPLAYCHANGE:
            RebuildAllIcons();
            UpdateTray(ID_WIDTH, false);
            UpdateTray(ID_CAPS, false);
            UpdateTray(ID_NUM, false);
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, kTimerId);
            RemoveAllIcons();
            if (g_iconWidth) DestroyIcon(g_iconWidth);
            if (g_iconCaps)  DestroyIcon(g_iconCaps);
            if (g_iconNum)   DestroyIcon(g_iconNum);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ---------------------------------------------------------------------------
// Entry point
// ---------------------------------------------------------------------------

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int) {
    HANDLE mutex = CreateMutexW(nullptr, TRUE, kMutexName);
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (mutex) CloseHandle(mutex);
        return 0;  // already running
    }

    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    g_inst = inst;
    g_lightTaskbar = ReadLightTaskbar();
    g_taskbarCreatedMsg = RegisterWindowMessageW(L"TaskbarCreated");

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = inst;
    wc.lpszClassName = kWindowClass;
    wc.hIcon         = LoadIconW(inst, MAKEINTRESOURCEW(1));
    if (!RegisterClassExW(&wc)) return 1;

    // A hidden top-level window (not message-only) so it receives broadcast
    // messages such as TaskbarCreated and WM_SETTINGCHANGE.
    g_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, kWindowClass, kAppName, WS_POPUP,
                             0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    if (!g_hwnd) return 1;

    InitAutostart();

    g_width = WIDTH_NO_IME;
    g_caps  = (GetKeyState(VK_CAPITAL) & 1) ? 1 : 0;
    g_num   = (GetKeyState(VK_NUMLOCK) & 1) ? 1 : 0;
    RebuildAllIcons();
    AddAllIcons();
    Poll(true);
    SetTimer(g_hwnd, kTimerId, kPollMs, nullptr);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }

    if (mutex) {
        ReleaseMutex(mutex);
        CloseHandle(mutex);
    }
    return 0;
}
