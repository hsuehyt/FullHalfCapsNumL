<p align="center"><img src="images/icon.png" width="96" alt="FullHalfCapsNumL icon"></p>

<h1 align="center">FullHalfCapsNumL</h1>

A tiny Windows tray app that shows three indicators in the notification area:

<p align="center"><img src="images/tray-icons.png" alt="Tray icons on light and dark taskbars"></p>

| Icon | Meaning |
|---|---|
| **全** / **半** | IME full-width / half-width mode. A dimmed **半** means no IME is active (for example the US English keyboard), so typing is half-width. |
| **A** / **a** | Caps Lock on / off |
| **1** / dimmed **1** | Num Lock on / off |

Written in plain C++ with the Win32 API. No dependencies, no installer, one small `.exe`. It uses only a few MB of memory and almost no CPU.

[中文說明在下方](#中文說明)

---

## Download

Get `FullHalfCapsNumL.exe` from the [Releases](https://github.com/hsuehyt/FullHalfCapsNumL/releases) page.

The exe is not code-signed, so Windows SmartScreen may warn the first time you run it. Click **More info → Run anyway**.

## Setup

1. Put `FullHalfCapsNumL.exe` in a permanent folder, for example `C:\Tools\FullHalfCapsNumL\`.
2. Double-click it. The icons appear in the tray.
3. Windows 11 hides new tray icons in the **^** overflow by default. To keep them on the taskbar, open **Settings → Personalization → Taskbar → Other system tray icons** and turn on **FullHalfCapsNumL** (it may be listed three times, one for each icon).

On the first run, the app turns on **Start with Windows** for you.

## Update

1. Right-click any of the icons → **Exit**.
2. Download the new `FullHalfCapsNumL.exe` from [Releases](https://github.com/hsuehyt/FullHalfCapsNumL/releases).
3. Replace the old exe **in the same folder**, then run it.

Keeping the same folder keeps **Start with Windows** and your taskbar icon settings. No uninstall is needed.

## Menu

Right-click any of the icons:

- **Start with Windows**: on/off. Stored under `HKCU\Software\Microsoft\Windows\CurrentVersion\Run`. No admin rights needed.
- **About**
- **Exit**

## How it works

Every 200 ms the app reads:

- the foreground window's keyboard layout and IME conversion mode (`WM_IME_CONTROL` with `IMC_GETOPENSTATUS` / `IMC_GETCONVERSIONMODE`, checking `IME_CMODE_FULLSHAPE`)
- `GetKeyState(VK_CAPITAL)` and `GetKeyState(VK_NUMLOCK)`

An icon is only redrawn when its state changes. Icons are drawn at runtime, so they follow the display scaling (DPI) and switch between white and black text for dark and light taskbars.

### Known limitations

- Some windows don't report their IME state, for example apps running as administrator (when this app isn't) and some Store apps. The icon then keeps its last state.
- Clicking the taskbar moves focus to Explorer, so the app keeps the last state there instead of showing Explorer's input mode.

## Uninstall

1. Right-click an icon, turn off **Start with Windows**, then click **Exit**.
2. Delete the exe.
3. Optional: delete the registry key `HKCU\Software\FullHalfCapsNumL` (it only holds a first-run flag).

## Build

**Visual Studio / MSVC** (Windows):

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

**MinGW-w64** (Linux cross-compile):

```sh
./build-mingw.sh
```

GitHub Actions builds the exe on every push. Publishing a release on GitHub (or pushing a tag like `v1.0.0`) attaches the exe to that release.

---

## 中文說明

在 Windows 工作列右下角（系統匣）顯示三個狀態圖示：

| 圖示 | 意思 |
|---|---|
| **全** / **半** | 輸入法全形／半形。灰色的 **半** 表示目前沒有使用輸入法（例如英文 US 鍵盤），打出來都是半形。 |
| **A** / **a** | Caps Lock 大寫／小寫 |
| **1** / 灰色 **1** | Num Lock 開／關 |

用 C++ 和 Win32 API 寫成，不需要安裝其他東西，只有一個 `.exe`。只佔幾 MB 記憶體，CPU 幾乎是 0。

### 下載

到 [Releases](https://github.com/hsuehyt/FullHalfCapsNumL/releases) 下載 `FullHalfCapsNumL.exe`。

這個 exe 沒有數位簽章，第一次執行時 Windows SmartScreen 可能會跳出警告，點 **其他資訊 → 仍要執行** 即可。

### 設定

1. 把 `FullHalfCapsNumL.exe` 放到固定的資料夾，例如 `C:\Tools\FullHalfCapsNumL\`。（開機自動啟動會記住這個位置，之後移動檔案的話，再執行一次就會自動更新。）
2. 雙擊執行，系統匣就會出現圖示。
3. Windows 11 預設會把新的圖示收進 **^** 裡。要讓它固定顯示在工作列：**設定 → 個人化 → 工作列 → 其他系統匣圖示**，把 **FullHalfCapsNumL** 打開（可能會出現三個，每個圖示各一個）。

第一次執行時，程式會自動開啟「開機時自動啟動」。

### 更新

1. 在任一圖示上按右鍵 → **結束**。
2. 到 [Releases](https://github.com/hsuehyt/FullHalfCapsNumL/releases) 下載新的 `FullHalfCapsNumL.exe`。
3. 放到**同一個資料夾**取代舊檔，再執行。

放在同一個資料夾，「開機時自動啟動」和工作列圖示的設定都會保留，不需要先移除舊版。

### 右鍵選單

在任一圖示上按右鍵：

- **開機時自動啟動**：可勾選或取消，不需要系統管理員權限。
- **關於**
- **結束**

### 已知限制

- 有些視窗讀不到輸入法狀態，例如以系統管理員身分執行的程式、部分 Microsoft Store App。這時圖示會維持上一個狀態。
- 點工作列時，焦點會移到檔案總管，所以這時圖示會維持上一個狀態，不會跟著變。

### 移除

1. 在圖示上按右鍵，取消「開機時自動啟動」，再按「結束」。
2. 刪除 exe。
3. （可選）刪除登錄機碼 `HKCU\Software\FullHalfCapsNumL`，裡面只有一個首次執行的標記。

---

## License

[MIT](LICENSE)
