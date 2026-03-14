#pragma once

#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif

#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>

struct ClipEntry {
    std::wstring text;
    bool pinned = false;
    bool favorited = false;
};

class ClipboardManager {
public:
    void addEntry(const std::wstring& text);
    void removeEntry(int index);
    void updateEntry(int index, const std::wstring& newText);
    void moveToTop(int index);
    void clear();
    void clearUnpinned(); // only clear non-pinned, non-favorited

    // Pin / Favorite
    void togglePin(int index);
    void toggleFavorite(int index);

    // Max items
    void setMaxItems(int n);
    int getMaxItems() const { return m_maxItems; }

    // Accessors
    const ClipEntry& getEntry(int index) const;
    int getCount() const;
    const std::vector<ClipEntry>& getEntries() const;

    // Sorted view: pinned first, then by insertion order
    void sortEntries();

    // Clipboard I/O
    bool copyToClipboard(HWND hwnd, int index) const;
    static std::wstring readClipboardText(HWND hwnd);

private:
    std::vector<ClipEntry> m_entries;
    int m_maxItems = 50;
};
