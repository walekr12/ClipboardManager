#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <shellapi.h>
#include "clipboard_manager.h"
#include "resource.h"

// Colors - Modern dark theme
#define CLR_BG           RGB(30, 30, 30)
#define CLR_ITEM_BG      RGB(45, 45, 45)
#define CLR_ITEM_HOVER   RGB(60, 60, 60)
#define CLR_ITEM_PINNED  RGB(40, 50, 60)
#define CLR_TEXT         RGB(230, 230, 230)
#define CLR_TEXT_DIM     RGB(140, 140, 140)
#define CLR_BORDER       RGB(70, 70, 70)
#define CLR_SCROLLBAR_FG RGB(100, 100, 100)
#define CLR_TITLE_BG     RGB(25, 25, 25)
#define CLR_DELETE_BTN   RGB(200, 60, 60)
#define CLR_PIN_ACTIVE   RGB(50, 160, 250)
#define CLR_FAV_ACTIVE   RGB(240, 200, 50)
#define CLR_EDIT_BTN     RGB(130, 180, 240)
#define CLR_BTN_DIM      RGB(110, 110, 110)
#define CLR_ACCENT       RGB(0, 120, 212)

// Button hit zones within an item (from right edge)
enum class ItemButton {
    None,
    Delete,
    Edit,
    Pin,
    Favorite,
};

class PopupWindow {
public:
    PopupWindow(ClipboardManager& mgr);
    ~PopupWindow();

    bool create(HINSTANCE hInst);
    void toggle();
    void show();
    void hide();
    bool isVisible() const;
    HWND getHwnd() const { return m_hwnd; }

    // Window procedure
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    void onPaint(HDC hdc);
    void onMouseMove(int x, int y);
    void onLButtonDown(int x, int y);
    void onLButtonDblClk(int x, int y);
    void onMouseWheel(int delta);
    void showEditDialog(int index);
    void showSettingsDialog();
    void positionWindow();
    int hitTest(int y);
    ItemButton hitButton(int x, int y, int itemIndex);
    void drawItemButtons(HDC hdc, const RECT& itemRect, int index, bool isHovered);

    ClipboardManager& m_manager;
    HWND m_hwnd = nullptr;
    HINSTANCE m_hInst = nullptr;
    int m_hoverIndex = -1;
    int m_scrollOffset = 0;
    int m_maxScroll = 0;
    bool m_visible = false;
    HFONT m_fontNormal = nullptr;
    HFONT m_fontSmall = nullptr;
    HFONT m_fontTitle = nullptr;
    HFONT m_fontIcon = nullptr;
};

// Edit dialog proc
INT_PTR CALLBACK EditDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

// Settings dialog proc
INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam);

// System tray functions
void createTrayIcon(HWND hwnd, HINSTANCE hInst);
void removeTrayIcon(HWND hwnd);
void showTrayMenu(HWND hwnd);
