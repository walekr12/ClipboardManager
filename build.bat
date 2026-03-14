@echo off
echo ========================================
echo   Building Clipboard Manager
echo ========================================
echo.

g++ -std=c++17 -DUNICODE -D_UNICODE -DNOMINMAX -DWIN32_LEAN_AND_MEAN -O2 -mwindows -municode -o ClipboardManager.exe main.cpp clipboard_manager.cpp ui.cpp -luser32 -lgdi32 -lshell32 -lcomctl32 -lole32

if %errorlevel% equ 0 (
    echo.
    echo [SUCCESS] ClipboardManager.exe built successfully!
    echo.
    echo Run: ClipboardManager.exe
    echo Hotkey: Ctrl+Shift+V
) else (
    echo.
    echo [ERROR] Build failed!
)
pause
