#include "ui.h"
#include <commctrl.h>
#include <windowsx.h>
#include <cmath>

#pragma comment(lib, "comctl32.lib")

static const wchar_t* POPUP_CLASS = L"ClipMgrPopup";
static const wchar_t* APP_TITLE  = L"ClipboardManager";

// Shared data for dialogs
static std::wstring g_editText;
static int g_settingsMaxItems = 50;

// ─── Helper: Build a dialog from memory template ─────────────────────────────

static HGLOBAL buildEditDialogTemplate() {
    HGLOBAL hGlobal = GlobalAlloc(GMEM_ZEROINIT, 1024);
    if (!hGlobal) return nullptr;
    BYTE* pBuf = (BYTE*)GlobalLock(hGlobal);

    DLGTEMPLATE* pDlg = (DLGTEMPLATE*)pBuf;
    pDlg->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    pDlg->dwExtendedStyle = WS_EX_TOPMOST;
    pDlg->cdit = 3;
    pDlg->cx = 220; pDlg->cy = 170;
    pBuf += sizeof(DLGTEMPLATE);

    *(WORD*)pBuf = 0; pBuf += sizeof(WORD); // menu
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD); // class
    // Title: "Edit"
    const wchar_t* title = L"Edit Clipboard Entry";
    int titleLen = (int)wcslen(title) + 1;
    memcpy(pBuf, title, titleLen * sizeof(WCHAR));
    pBuf += titleLen * sizeof(WCHAR);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // Edit control
    DLGITEMTEMPLATE* pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_TABSTOP |
                    ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN;
    pItem->x = 7; pItem->y = 7; pItem->cx = 206; pItem->cy = 130;
    pItem->id = 200;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0081; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // OK button
    pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON;
    pItem->x = 105; pItem->y = 145; pItem->cx = 50; pItem->cy = 14;
    pItem->id = IDOK;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0080; pBuf += sizeof(WORD);
    const wchar_t* ok = L"OK";
    memcpy(pBuf, ok, 3 * sizeof(WCHAR)); pBuf += 3 * sizeof(WCHAR);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // Cancel button
    pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
    pItem->x = 160; pItem->y = 145; pItem->cx = 50; pItem->cy = 14;
    pItem->id = IDCANCEL;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0080; pBuf += sizeof(WORD);
    const wchar_t* cancel = L"Cancel";
    int cancelLen = (int)wcslen(cancel) + 1;
    memcpy(pBuf, cancel, cancelLen * sizeof(WCHAR)); pBuf += cancelLen * sizeof(WCHAR);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);

    GlobalUnlock(hGlobal);
    return hGlobal;
}

static HGLOBAL buildSettingsDialogTemplate() {
    HGLOBAL hGlobal = GlobalAlloc(GMEM_ZEROINIT, 1024);
    if (!hGlobal) return nullptr;
    BYTE* pBuf = (BYTE*)GlobalLock(hGlobal);

    DLGTEMPLATE* pDlg = (DLGTEMPLATE*)pBuf;
    pDlg->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE;
    pDlg->dwExtendedStyle = WS_EX_TOPMOST;
    pDlg->cdit = 4;
    pDlg->cx = 200; pDlg->cy = 70;
    pBuf += sizeof(DLGTEMPLATE);

    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    const wchar_t* title = L"Settings";
    int titleLen = (int)wcslen(title) + 1;
    memcpy(pBuf, title, titleLen * sizeof(WCHAR));
    pBuf += titleLen * sizeof(WCHAR);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // Label
    DLGITEMTEMPLATE* pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | SS_LEFT;
    pItem->x = 7; pItem->y = 10; pItem->cx = 110; pItem->cy = 10;
    pItem->id = 300;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0082; pBuf += sizeof(WORD);
    const wchar_t* label = L"Max items (5-500):";
    int labelLen = (int)wcslen(label) + 1;
    memcpy(pBuf, label, labelLen * sizeof(WCHAR));
    pBuf += labelLen * sizeof(WCHAR);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // Edit: max items
    pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_NUMBER;
    pItem->x = 120; pItem->y = 8; pItem->cx = 50; pItem->cy = 14;
    pItem->id = 301;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0081; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // OK
    pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON;
    pItem->x = 85; pItem->y = 40; pItem->cx = 45; pItem->cy = 14;
    pItem->id = IDOK;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0080; pBuf += sizeof(WORD);
    const wchar_t* ok = L"OK";
    memcpy(pBuf, ok, 3 * sizeof(WCHAR)); pBuf += 3 * sizeof(WCHAR);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);
    pBuf = (BYTE*)(((ULONG_PTR)pBuf + 3) & ~3);

    // Cancel
    pItem = (DLGITEMTEMPLATE*)pBuf;
    pItem->style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON;
    pItem->x = 135; pItem->y = 40; pItem->cx = 45; pItem->cy = 14;
    pItem->id = IDCANCEL;
    pBuf += sizeof(DLGITEMTEMPLATE);
    *(WORD*)pBuf = 0xFFFF; pBuf += sizeof(WORD);
    *(WORD*)pBuf = 0x0080; pBuf += sizeof(WORD);
    const wchar_t* cancel = L"Cancel";
    int cancelLen = (int)wcslen(cancel) + 1;
    memcpy(pBuf, cancel, cancelLen * sizeof(WCHAR)); pBuf += cancelLen * sizeof(WCHAR);
    *(WORD*)pBuf = 0; pBuf += sizeof(WORD);

    GlobalUnlock(hGlobal);
    return hGlobal;
}

// ─── PopupWindow ──────────────────────────────────────────────────────────────

PopupWindow::PopupWindow(ClipboardManager& mgr) : m_manager(mgr) {}

PopupWindow::~PopupWindow() {
    if (m_fontNormal) DeleteObject(m_fontNormal);
    if (m_fontSmall) DeleteObject(m_fontSmall);
    if (m_fontTitle) DeleteObject(m_fontTitle);
    if (m_fontIcon) DeleteObject(m_fontIcon);
}

bool PopupWindow::create(HINSTANCE hInst) {
    m_hInst = hInst;

    m_fontNormal = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    m_fontSmall = CreateFontW(-11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    m_fontTitle = CreateFontW(-15, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");

    m_fontIcon = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI Symbol");

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(CLR_BG);
    wc.lpszClassName = POPUP_CLASS;
    RegisterClassExW(&wc);

    m_hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        POPUP_CLASS, APP_TITLE,
        WS_POPUP | WS_BORDER,
        0, 0, WINDOW_WIDTH, WINDOW_MAX_HEIGHT,
        nullptr, nullptr, hInst, this);

    return m_hwnd != nullptr;
}

void PopupWindow::positionWindow() {
    RECT workArea;
    SystemParametersInfo(SPI_GETWORKAREA, 0, &workArea, 0);

    int count = m_manager.getCount();
    int contentHeight = TITLE_HEIGHT + count * ITEM_HEIGHT + 10;
    int height = (std::min)(contentHeight, (int)WINDOW_MAX_HEIGHT);

    int x = workArea.right - WINDOW_WIDTH - 12;
    int y = workArea.bottom - height - 12;

    SetWindowPos(m_hwnd, HWND_TOPMOST, x, y, WINDOW_WIDTH, height, SWP_NOACTIVATE);
}

void PopupWindow::toggle() {
    if (m_visible) hide(); else show();
}

void PopupWindow::show() {
    m_scrollOffset = 0;
    m_hoverIndex = -1;
    positionWindow();
    ShowWindow(m_hwnd, SW_SHOWNOACTIVATE);
    SetForegroundWindow(m_hwnd);
    m_visible = true;
    InvalidateRect(m_hwnd, nullptr, TRUE);
}

void PopupWindow::hide() {
    ShowWindow(m_hwnd, SW_HIDE);
    m_visible = false;
}

bool PopupWindow::isVisible() const { return m_visible; }

LRESULT CALLBACK PopupWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    PopupWindow* self = nullptr;

    if (msg == WM_NCCREATE) {
        auto cs = reinterpret_cast<CREATESTRUCT*>(lParam);
        self = static_cast<PopupWindow*>(cs->lpCreateParams);
        SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)self);
    } else {
        self = (PopupWindow*)GetWindowLongPtr(hwnd, GWLP_USERDATA);
    }

    if (!self) return DefWindowProc(hwnd, msg, wParam, lParam);

    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);
        self->onPaint(memDC);
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
        self->onMouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;
    case WM_LBUTTONDOWN:
        self->onLButtonDown(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;
    case WM_LBUTTONDBLCLK:
        self->onLButtonDblClk(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
        return 0;
    case WM_MOUSEWHEEL:
        self->onMouseWheel(GET_WHEEL_DELTA_WPARAM(wParam));
        return 0;
    case WM_MOUSELEAVE:
        self->m_hoverIndex = -1;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE)
            self->hide();
        return 0;
    case WM_ERASEBKGND:
        return 1;
    }

    return DefWindowProc(hwnd, msg, wParam, lParam);
}

// ─── Drawing ──────────────────────────────────────────────────────────────────

void PopupWindow::drawItemButtons(HDC hdc, const RECT& itemRect, int index, bool isHovered) {
    const ClipEntry& entry = m_manager.getEntry(index);

    // Buttons drawn from right to left: [X] [Edit] [Pin] [Fav]
    int btnY = itemRect.top + 3;
    int rightEdge = itemRect.right - 8;

    SelectObject(hdc, m_fontSmall);

    // Delete button - only on hover
    if (isHovered) {
        SetTextColor(hdc, CLR_DELETE_BTN);
        RECT r = { rightEdge - BTN_SIZE, btnY, rightEdge, btnY + BTN_SIZE };
        DrawTextW(hdc, L"X", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        rightEdge -= (BTN_SIZE + BTN_MARGIN);
    }

    // Edit button - only on hover
    if (isHovered) {
        SetTextColor(hdc, CLR_EDIT_BTN);
        RECT r = { rightEdge - BTN_SIZE, btnY, rightEdge, btnY + BTN_SIZE };
        DrawTextW(hdc, L"\x270E", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); // ✎
        rightEdge -= (BTN_SIZE + BTN_MARGIN);
    }

    // Pin button - show when hovered or pinned
    if (isHovered || entry.pinned) {
        SetTextColor(hdc, entry.pinned ? CLR_PIN_ACTIVE : CLR_BTN_DIM);
        RECT r = { rightEdge - BTN_SIZE, btnY, rightEdge, btnY + BTN_SIZE };
        DrawTextW(hdc, L"\x2191", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); // ↑ pin
        rightEdge -= (BTN_SIZE + BTN_MARGIN);
    }

    // Favorite button
    if (isHovered || entry.favorited) {
        SetTextColor(hdc, entry.favorited ? CLR_FAV_ACTIVE : CLR_BTN_DIM);
        RECT r = { rightEdge - BTN_SIZE, btnY, rightEdge, btnY + BTN_SIZE };
        DrawTextW(hdc, L"\x2605", -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE); // ★
    }
}

void PopupWindow::onPaint(HDC hdc) {
    RECT rc;
    GetClientRect(m_hwnd, &rc);

    // Background
    HBRUSH bgBrush = CreateSolidBrush(CLR_BG);
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);

    // Title bar
    RECT titleRect = { 0, 0, rc.right, TITLE_HEIGHT };
    HBRUSH titleBrush = CreateSolidBrush(CLR_TITLE_BG);
    FillRect(hdc, &titleRect, titleBrush);
    DeleteObject(titleBrush);

    SetBkMode(hdc, TRANSPARENT);

    // Title text
    HFONT oldFont = (HFONT)SelectObject(hdc, m_fontTitle);
    SetTextColor(hdc, CLR_TEXT);
    RECT titleTextRect = { 14, 0, rc.right - 120, TITLE_HEIGHT };
    DrawTextW(hdc, L"Clipboard History", -1, &titleTextRect,
        DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    // Count + max
    SelectObject(hdc, m_fontSmall);
    SetTextColor(hdc, CLR_TEXT_DIM);
    wchar_t countText[64];
    wsprintfW(countText, L"%d / %d", m_manager.getCount(), m_manager.getMaxItems());
    RECT countRect = { rc.right - 120, 0, rc.right - 10, TITLE_HEIGHT };
    DrawTextW(hdc, countText, -1, &countRect, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    // Separator
    HPEN sepPen = CreatePen(PS_SOLID, 1, CLR_BORDER);
    HPEN oldPen = (HPEN)SelectObject(hdc, sepPen);
    MoveToEx(hdc, 0, TITLE_HEIGHT, nullptr);
    LineTo(hdc, rc.right, TITLE_HEIGHT);
    SelectObject(hdc, oldPen);
    DeleteObject(sepPen);

    // Items
    int startY = TITLE_HEIGHT - m_scrollOffset;
    int count = m_manager.getCount();

    HRGN clipRgn = CreateRectRgn(0, TITLE_HEIGHT, rc.right, rc.bottom);
    SelectClipRgn(hdc, clipRgn);

    if (count == 0) {
        SelectObject(hdc, m_fontNormal);
        SetTextColor(hdc, CLR_TEXT_DIM);
        RECT emptyRect = { 0, TITLE_HEIGHT, rc.right, rc.bottom };
        DrawTextW(hdc, L"No clipboard history yet", -1, &emptyRect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    for (int i = 0; i < count; i++) {
        int itemY = startY + i * ITEM_HEIGHT;
        if (itemY + ITEM_HEIGHT < TITLE_HEIGHT || itemY > rc.bottom) continue;

        RECT itemRect = { 6, itemY + 2, rc.right - 6, itemY + ITEM_HEIGHT - 2 };
        const ClipEntry& entry = m_manager.getEntry(i);
        bool isHovered = (i == m_hoverIndex);

        // Background color
        COLORREF bgColor = CLR_ITEM_BG;
        if (entry.pinned) bgColor = CLR_ITEM_PINNED;
        if (isHovered) bgColor = CLR_ITEM_HOVER;

        HBRUSH itemBrush = CreateSolidBrush(bgColor);
        HPEN itemPen = CreatePen(PS_SOLID, 1, entry.pinned ? CLR_PIN_ACTIVE : CLR_BORDER);
        HPEN oldPen2 = (HPEN)SelectObject(hdc, itemPen);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, itemBrush);
        RoundRect(hdc, itemRect.left, itemRect.top, itemRect.right, itemRect.bottom, 8, 8);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen2);
        DeleteObject(itemBrush);
        DeleteObject(itemPen);

        // Status indicators
        SelectObject(hdc, m_fontSmall);
        int labelX = itemRect.left + 8;

        if (entry.pinned) {
            SetTextColor(hdc, CLR_PIN_ACTIVE);
            RECT pinLabel = { labelX, itemRect.top + 3, labelX + 16, itemRect.top + 18 };
            DrawTextW(hdc, L"\x2191", -1, &pinLabel, DT_LEFT | DT_SINGLELINE); // ↑
            labelX += 14;
        }
        if (entry.favorited) {
            SetTextColor(hdc, CLR_FAV_ACTIVE);
            RECT favLabel = { labelX, itemRect.top + 3, labelX + 14, itemRect.top + 18 };
            DrawTextW(hdc, L"\x2605", -1, &favLabel, DT_LEFT | DT_SINGLELINE); // ★
            labelX += 14;
        }

        // Item number
        SetTextColor(hdc, CLR_TEXT_DIM);
        wchar_t numStr[8];
        wsprintfW(numStr, L"#%d", i + 1);
        RECT numRect = { labelX + 2, itemRect.top + 3, labelX + 40, itemRect.top + 18 };
        DrawTextW(hdc, numStr, -1, &numRect, DT_LEFT | DT_TOP | DT_SINGLELINE);

        // Action buttons
        drawItemButtons(hdc, itemRect, i, isHovered);

        // Text preview
        SelectObject(hdc, m_fontNormal);
        SetTextColor(hdc, CLR_TEXT);

        std::wstring preview = entry.text;
        for (size_t pos = 0; pos < preview.size(); pos++) {
            if (preview[pos] == L'\r') { preview.erase(pos, 1); pos--; continue; }
            if (preview[pos] == L'\n') preview[pos] = L' ';
            if (preview[pos] == L'\t') preview[pos] = L' ';
        }
        if (preview.length() > PREVIEW_MAX_LEN)
            preview = preview.substr(0, PREVIEW_MAX_LEN) + L"...";

        RECT textRect = { itemRect.left + 8, itemRect.top + 22, itemRect.right - 10, itemRect.bottom - 4 };
        DrawTextW(hdc, preview.c_str(), -1, &textRect,
            DT_LEFT | DT_TOP | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
    }

    SelectClipRgn(hdc, nullptr);
    DeleteObject(clipRgn);

    // Scrollbar
    int totalHeight = count * ITEM_HEIGHT;
    int viewHeight = rc.bottom - TITLE_HEIGHT;
    if (totalHeight > viewHeight && viewHeight > 0) {
        int sbX = rc.right - 4;
        int sbHeight = (std::max)(20, (int)((float)viewHeight / totalHeight * viewHeight));
        int sbMaxTravel = viewHeight - sbHeight;
        m_maxScroll = totalHeight - viewHeight;
        int sbY = TITLE_HEIGHT + (m_maxScroll > 0 ? (int)((float)m_scrollOffset / m_maxScroll * sbMaxTravel) : 0);

        HBRUSH sbBrush = CreateSolidBrush(CLR_SCROLLBAR_FG);
        RECT sbRect = { sbX, sbY, sbX + 3, sbY + sbHeight };
        FillRect(hdc, &sbRect, sbBrush);
        DeleteObject(sbBrush);
    } else {
        m_maxScroll = 0;
    }

    SelectObject(hdc, oldFont);
}

// ─── Hit testing ──────────────────────────────────────────────────────────────

int PopupWindow::hitTest(int y) {
    if (y < TITLE_HEIGHT) return -1;
    int index = (y - TITLE_HEIGHT + m_scrollOffset) / ITEM_HEIGHT;
    if (index >= 0 && index < m_manager.getCount()) return index;
    return -1;
}

ItemButton PopupWindow::hitButton(int x, int y, int itemIndex) {
    RECT rc;
    GetClientRect(m_hwnd, &rc);

    int itemY = TITLE_HEIGHT + itemIndex * ITEM_HEIGHT - m_scrollOffset;
    int btnY = itemY + 3;
    int rightEdge = rc.right - 6 - 8;

    if (y < btnY || y > btnY + BTN_SIZE) return ItemButton::None;

    const ClipEntry& entry = m_manager.getEntry(itemIndex);
    bool isHovered = (itemIndex == m_hoverIndex);

    if (isHovered) {
        if (x >= rightEdge - BTN_SIZE && x <= rightEdge) return ItemButton::Delete;
        rightEdge -= (BTN_SIZE + BTN_MARGIN);
        if (x >= rightEdge - BTN_SIZE && x <= rightEdge) return ItemButton::Edit;
        rightEdge -= (BTN_SIZE + BTN_MARGIN);
    }

    if (isHovered || entry.pinned) {
        if (x >= rightEdge - BTN_SIZE && x <= rightEdge) return ItemButton::Pin;
        rightEdge -= (BTN_SIZE + BTN_MARGIN);
    }

    if (isHovered || entry.favorited) {
        if (x >= rightEdge - BTN_SIZE && x <= rightEdge) return ItemButton::Favorite;
    }

    return ItemButton::None;
}

// ─── Mouse handling ───────────────────────────────────────────────────────────

void PopupWindow::onMouseMove(int x, int y) {
    (void)x;
    int oldHover = m_hoverIndex;
    m_hoverIndex = hitTest(y);
    if (m_hoverIndex != oldHover)
        InvalidateRect(m_hwnd, nullptr, FALSE);

    TRACKMOUSEEVENT tme = {};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = m_hwnd;
    TrackMouseEvent(&tme);
}

void PopupWindow::onLButtonDown(int x, int y) {
    int index = hitTest(y);
    if (index < 0) return;

    ItemButton btn = hitButton(x, y, index);
    switch (btn) {
    case ItemButton::Delete:
        m_manager.removeEntry(index);
        m_hoverIndex = -1;
        positionWindow();
        InvalidateRect(m_hwnd, nullptr, TRUE);
        return;
    case ItemButton::Edit:
        showEditDialog(index);
        return;
    case ItemButton::Pin:
        m_manager.togglePin(index);
        InvalidateRect(m_hwnd, nullptr, TRUE);
        return;
    case ItemButton::Favorite:
        m_manager.toggleFavorite(index);
        InvalidateRect(m_hwnd, nullptr, TRUE);
        return;
    case ItemButton::None:
        break;
    }

    // Click on item body: copy + hide
    RemoveClipboardFormatListener(m_hwnd);
    m_manager.copyToClipboard(m_hwnd, index);
    m_manager.moveToTop(index);
    AddClipboardFormatListener(m_hwnd);
    hide();
}

void PopupWindow::onLButtonDblClk(int x, int y) {
    (void)x;
    int index = hitTest(y);
    if (index >= 0) showEditDialog(index);
}

void PopupWindow::onMouseWheel(int delta) {
    m_scrollOffset -= delta / 2;
    if (m_scrollOffset < 0) m_scrollOffset = 0;
    if (m_scrollOffset > m_maxScroll) m_scrollOffset = m_maxScroll;
    InvalidateRect(m_hwnd, nullptr, FALSE);
}

// ─── Dialogs ──────────────────────────────────────────────────────────────────

void PopupWindow::showEditDialog(int index) {
    g_editText = m_manager.getEntry(index).text;

    HGLOBAL hGlobal = buildEditDialogTemplate();
    if (!hGlobal) return;

    INT_PTR result = DialogBoxIndirectParamW(
        m_hInst, (DLGTEMPLATE*)GlobalLock(hGlobal),
        m_hwnd, EditDlgProc, (LPARAM)&g_editText);

    GlobalUnlock(hGlobal);
    GlobalFree(hGlobal);

    if (result == IDOK) {
        m_manager.updateEntry(index, g_editText);
        InvalidateRect(m_hwnd, nullptr, TRUE);
    }
}

void PopupWindow::showSettingsDialog() {
    g_settingsMaxItems = m_manager.getMaxItems();

    HGLOBAL hGlobal = buildSettingsDialogTemplate();
    if (!hGlobal) return;

    INT_PTR result = DialogBoxIndirectParamW(
        m_hInst, (DLGTEMPLATE*)GlobalLock(hGlobal),
        m_hwnd, SettingsDlgProc, (LPARAM)&g_settingsMaxItems);

    GlobalUnlock(hGlobal);
    GlobalFree(hGlobal);

    if (result == IDOK) {
        m_manager.setMaxItems(g_settingsMaxItems);
    }
}

// ─── Dialog Procs ─────────────────────────────────────────────────────────────

INT_PTR CALLBACK EditDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static std::wstring* pText = nullptr;

    switch (msg) {
    case WM_INITDIALOG: {
        pText = (std::wstring*)lParam;
        SetDlgItemTextW(hDlg, 200, pText->c_str());
        HFONT hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        SendDlgItemMessageW(hDlg, 200, WM_SETFONT, (WPARAM)hFont, TRUE);
        return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK: {
            int len = GetWindowTextLengthW(GetDlgItem(hDlg, 200));
            std::wstring newText(len + 1, L'\0');
            GetDlgItemTextW(hDlg, 200, &newText[0], len + 1);
            newText.resize(len);
            if (pText) *pText = newText;
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    case WM_CLOSE:
        EndDialog(hDlg, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

INT_PTR CALLBACK SettingsDlgProc(HWND hDlg, UINT msg, WPARAM wParam, LPARAM lParam) {
    static int* pMaxItems = nullptr;

    switch (msg) {
    case WM_INITDIALOG: {
        pMaxItems = (int*)lParam;
        SetDlgItemInt(hDlg, 301, *pMaxItems, FALSE);
        HFONT hFont = CreateFontW(-14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Microsoft YaHei UI");
        SendDlgItemMessageW(hDlg, 300, WM_SETFONT, (WPARAM)hFont, TRUE);
        SendDlgItemMessageW(hDlg, 301, WM_SETFONT, (WPARAM)hFont, TRUE);
        return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDOK: {
            BOOL success = FALSE;
            int val = GetDlgItemInt(hDlg, 301, &success, FALSE);
            if (success && pMaxItems) {
                if (val < 5) val = 5;
                if (val > 500) val = 500;
                *pMaxItems = val;
            }
            EndDialog(hDlg, IDOK);
            return TRUE;
        }
        case IDCANCEL:
            EndDialog(hDlg, IDCANCEL);
            return TRUE;
        }
        break;
    case WM_CLOSE:
        EndDialog(hDlg, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

// ─── System Tray ──────────────────────────────────────────────────────────────

void createTrayIcon(HWND hwnd, HINSTANCE hInst) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = ID_TRAY_ICON;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;

    nid.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    HICON hCustom = LoadIconW(hInst, MAKEINTRESOURCEW(IDI_APP_ICON));
    if (hCustom) nid.hIcon = hCustom;

    wcscpy_s(nid.szTip, L"ClipboardManager (Ctrl+Shift+V)");
    Shell_NotifyIconW(NIM_ADD, &nid);
}

void removeTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = ID_TRAY_ICON;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

void showTrayMenu(HWND hwnd) {
    HMENU hMenu = CreatePopupMenu();
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SHOW, L"Show/Hide (&S)");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_SETTINGS, L"Settings (&O)");
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_CLEAR, L"Clear Unpinned (&C)");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(hMenu, MF_STRING, ID_TRAY_EXIT, L"Exit (&X)");

    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    PostMessage(hwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}
