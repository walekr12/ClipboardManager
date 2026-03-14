# ClipboardManager

A lightweight clipboard history manager for Windows, built with C++ and Win32 API.

## Features

- **Hotkey**: Press `Ctrl+Shift+V` to toggle the floating clipboard history window
- **Auto-capture**: Automatically records text copied with `Ctrl+C`
- **Click to paste**: Single-click an entry to copy it back to clipboard
- **Edit entries**: Double-click or click the edit button to modify content
- **Pin to top**: Pin important entries so they stay at the top
- **Favorites**: Star entries to protect them from being cleared
- **Settings**: Configure maximum number of stored entries (5-500)
- **System tray**: Runs in background with a tray icon
- **Dark theme**: Modern dark UI with rounded cards

## Build

### GitHub Actions (Recommended)
Push to GitHub and the workflow will automatically build with MSVC. Download the artifact from the Actions tab.

### Local Build (MSVC)
```cmd
cl.exe /std:c++17 /O2 /EHsc /W3 /utf-8 /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN /Fe:ClipboardManager.exe main.cpp clipboard_manager.cpp ui.cpp /link user32.lib gdi32.lib shell32.lib comctl32.lib ole32.lib
```

### Local Build (MinGW)
```cmd
g++ -std=c++17 -DUNICODE -D_UNICODE -DNOMINMAX -DWIN32_LEAN_AND_MEAN -O2 -mwindows -municode -o ClipboardManager.exe main.cpp clipboard_manager.cpp ui.cpp -luser32 -lgdi32 -lshell32 -lcomctl32 -lole32
```

## Usage

1. Run `ClipboardManager.exe`
2. A system tray icon appears
3. Use `Ctrl+C` normally - text is auto-recorded
4. Press `Ctrl+Shift+V` to open/close the history window
5. **Single-click** an entry to copy it
6. **Double-click** or click **✎** to edit
7. Click **↑** to pin/unpin, **★** to favorite
8. Right-click tray icon for settings and exit
