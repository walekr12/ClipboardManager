#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <shellapi.h>
#include <commctrl.h>
#include "clipboard_manager.h"
#include "ui.h"
#include "resource.h"

// ─── Globals ──────────────────────────────────────────────────────────────────

static ClipboardManager g_clipMgr;
static PopupWindow* g_popup = nullptr;
static bool g_isSettingClipboard = false;

// ─── Main Window Proc (hidden, handles hotkey + clipboard + tray) ─────────

static const wchar_t* MAIN_CLASS = L"ClipMgrMain";

LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        // Register global hotkey: Ctrl+Shift+V
        RegisterHotKey(hwnd, HOTKEY_ID, MOD_CONTROL | MOD_SHIFT, 'V');
        // Listen to clipboard changes
        AddClipboardFormatListener(hwnd);
        return 0;

    case WM_HOTKEY:
        if (wParam == HOTKEY_ID && g_popup) {
            g_popup->toggle();
        }
        return 0;

    case WM_CLIPBOARDUPDATE: {
        if (g_isSettingClipboard) return 0;

        std::wstring text = ClipboardManager::readClipboardText(hwnd);
        if (!text.empty()) {
            g_clipMgr.addEntry(text);
            if (g_popup && g_popup->isVisible()) {
                g_popup->show(); // refresh
            }
        }
        return 0;
    }

    case WM_TRAYICON:
        switch (LOWORD(lParam)) {
        case WM_RBUTTONUP:
            showTrayMenu(hwnd);
            break;
        case WM_LBUTTONUP:
        case WM_LBUTTONDBLCLK:
            if (g_popup) g_popup->toggle();
            break;
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_TRAY_EXIT:
            PostQuitMessage(0);
            break;
        case ID_TRAY_SHOW:
            if (g_popup) g_popup->toggle();
            break;
        case ID_TRAY_CLEAR:
            g_clipMgr.clearUnpinned();
            if (g_popup && g_popup->isVisible()) {
                g_popup->show(); // refresh
            }
            break;
        }
        return 0;

    case WM_DESTROY:
        UnregisterHotKey(hwnd, HOTKEY_ID);
        RemoveClipboardFormatListener(hwnd);
        removeTrayIcon(hwnd);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ─── WinMain ──────────────────────────────────────────────────────────────────

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int) {
    // Prevent multiple instances
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"ClipboardManagerMutex_UniqueID");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        MessageBoxW(nullptr, L"剪贴板管理器已在运行！", L"提示", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    // Initialize common controls
    INITCOMMONCONTROLSEX icex = {};
    icex.dwSize = sizeof(icex);
    icex.dwICC = ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icex);

    // Register hidden main window class
    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = MAIN_CLASS;
    RegisterClassExW(&wc);

    // Create hidden main window
    HWND hMainWnd = CreateWindowExW(0, MAIN_CLASS, L"ClipMgr",
        0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, hInstance, nullptr);

    if (!hMainWnd) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
        return 1;
    }

    // Create system tray icon
    createTrayIcon(hMainWnd, hInstance);

    // Create popup window
    PopupWindow popup(g_clipMgr);
    g_popup = &popup;
    if (!popup.create(hInstance)) {
        ReleaseMutex(hMutex);
        CloseHandle(hMutex);
        return 1;
    }

    // Also register clipboard listener on the popup window
    // (we already use AddClipboardFormatListener on main window)

    // Message loop
    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        // Forward clipboard update from popup's WndProc to main window
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    g_popup = nullptr;
    ReleaseMutex(hMutex);
    CloseHandle(hMutex);
    return (int)msg.wParam;
}
