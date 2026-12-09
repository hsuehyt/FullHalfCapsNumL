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

The exe is not code-signed and is new, so your browser, Windows and your antivirus may warn about it. See [Download warnings and antivirus](#download-warnings-and-antivirus) below.

## Download warnings and antivirus

These warnings appear because the exe has **no paid code-signing certificate** and **few people have downloaded it yet**, not because anything harmful was found.

**Browser (Microsoft Edge)**: "Make sure you trust FullHalfCapsNumL.exe before you open it"

1. Click the **∨** next to **Delete** → **Keep**.
2. If asked again, click **Show more** → **Keep anyway**.

**Windows SmartScreen** when you run it: "Windows protected your PC"

- Click **More info** → **Run anyway**.

**Antivirus** (for example Norton reporting `IDP.Generic`)

`IDP.Generic` and similar names are generic behavior-based detections, not a specific virus. This app checks the active window's input method and the Caps Lock / Num Lock state several times a second, and adds itself to startup on the first run. Together, that can look like a keylogger to a behavior scanner, even though the app records nothing and makes no network connections.

1. Open the antivirus quarantine (Norton: **Security → History → Quarantine**), select `FullHalfCapsNumL.exe` and choose **Restore & exclude this file**.
2. Optional: report it as a false positive to your antivirus vendor so it stops flagging it for everyone.
3. After each update, the new exe may need to be excluded again.

**Check that your download is genuine**

Every exe on the Releases page is built by GitHub Actions directly from the source code in this repo. Compare the file's hash with the `sha256` shown next to the download on the release page:

```powershell
Get-FileHash "$env:USERPROFILE\Downloads\FullHalfCapsNumL.exe"
```

If you'd rather not trust any prebuilt exe, you can [build it yourself](#build).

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

這個 exe 沒有數位簽章，又是新檔案，所以瀏覽器、Windows 和防毒軟體可能會跳出警告，處理方式見下方「下載警告與防毒軟體」。

### 下載警告與防毒軟體

會出現這些警告，是因為這個 exe **沒有付費的程式碼簽章憑證**，而且**下載的人還不多**，並不是真的發現了什麼有害的東西。

**瀏覽器（Microsoft Edge）**：「開啟之前，請確定您信任 FullHalfCapsNumL.exe」

1. 點 **刪除** 旁邊的 **∨** → **保留**。
2. 如果又再問一次，點 **顯示更多** → **仍要保留**。

**執行時的 Windows SmartScreen**：「Windows 已保護您的電腦」

- 點 **其他資訊** → **仍要執行**。

**防毒軟體**（例如 Norton 回報 `IDP.Generic`）

`IDP.Generic` 這類名稱是依「行為」判斷的通用偵測，不是某一種特定病毒。這個程式每秒會查詢好幾次目前視窗的輸入法狀態和 Caps Lock / Num Lock，第一次執行時也會把自己加入開機啟動。這些行為合在一起，在行為偵測看來很像鍵盤側錄程式，但它其實不記錄任何東西，也不會連上網路。

1. 打開防毒軟體的隔離區（Norton：**安全性 → 歷程記錄 → 隔離項目**），選擇 `FullHalfCapsNumL.exe`，按 **還原並排除此檔案**。
2. （可選）向防毒軟體廠商回報誤判，讓它之後不再對所有人誤判。
3. 每次更新後，新的 exe 可能需要再排除一次。

**確認下載的檔案是正版**

Releases 頁面上的每個 exe，都是 GitHub Actions 直接用這個 repo 裡的原始碼編譯出來的。可以把檔案的雜湊值和 release 頁面上下載連結旁的 `sha256` 比對：

```powershell
Get-FileHash "$env:USERPROFILE\Downloads\FullHalfCapsNumL.exe"
```

如果不想用任何預先編譯好的 exe，也可以[自己編譯](#build)。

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
