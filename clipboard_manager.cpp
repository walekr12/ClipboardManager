#include "clipboard_manager.h"

void ClipboardManager::addEntry(const std::wstring& text) {
    if (text.empty()) return;

    // Remove duplicate if exists (by text content)
    for (auto it = m_entries.begin(); it != m_entries.end(); ++it) {
        if (it->text == text) {
            // If pinned/favorited, keep flags and move to top of its section
            bool wasPinned = it->pinned;
            bool wasFav = it->favorited;
            m_entries.erase(it);
            ClipEntry entry;
            entry.text = text;
            entry.pinned = wasPinned;
            entry.favorited = wasFav;
            m_entries.insert(m_entries.begin(), entry);
            sortEntries();
            return;
        }
    }

    // Insert new entry at front
    ClipEntry entry;
    entry.text = text;
    m_entries.insert(m_entries.begin(), entry);

    // Trim to max size (only remove non-pinned, non-favorited from the end)
    while ((int)m_entries.size() > m_maxItems) {
        // Find last non-pinned, non-favorited entry to remove
        bool removed = false;
        for (int i = (int)m_entries.size() - 1; i >= 0; --i) {
            if (!m_entries[i].pinned && !m_entries[i].favorited) {
                m_entries.erase(m_entries.begin() + i);
                removed = true;
                break;
            }
        }
        if (!removed) break; // all items are pinned/favorited, keep them
    }

    sortEntries();
}

void ClipboardManager::removeEntry(int index) {
    if (index >= 0 && index < (int)m_entries.size()) {
        m_entries.erase(m_entries.begin() + index);
    }
}

void ClipboardManager::updateEntry(int index, const std::wstring& newText) {
    if (index >= 0 && index < (int)m_entries.size()) {
        m_entries[index].text = newText;
    }
}

void ClipboardManager::moveToTop(int index) {
    if (index > 0 && index < (int)m_entries.size()) {
        ClipEntry entry = m_entries[index];
        m_entries.erase(m_entries.begin() + index);
        m_entries.insert(m_entries.begin(), entry);
        sortEntries();
    }
}

void ClipboardManager::clear() {
    m_entries.clear();
}

void ClipboardManager::clearUnpinned() {
    m_entries.erase(
        std::remove_if(m_entries.begin(), m_entries.end(),
            [](const ClipEntry& e) { return !e.pinned && !e.favorited; }),
        m_entries.end());
}

void ClipboardManager::togglePin(int index) {
    if (index >= 0 && index < (int)m_entries.size()) {
        m_entries[index].pinned = !m_entries[index].pinned;
        sortEntries();
    }
}

void ClipboardManager::toggleFavorite(int index) {
    if (index >= 0 && index < (int)m_entries.size()) {
        m_entries[index].favorited = !m_entries[index].favorited;
    }
}

void ClipboardManager::setMaxItems(int n) {
    if (n < 5) n = 5;
    if (n > 500) n = 500;
    m_maxItems = n;
}

const ClipEntry& ClipboardManager::getEntry(int index) const {
    return m_entries[index];
}

int ClipboardManager::getCount() const {
    return (int)m_entries.size();
}

const std::vector<ClipEntry>& ClipboardManager::getEntries() const {
    return m_entries;
}

void ClipboardManager::sortEntries() {
    // Stable sort: pinned items first, others keep insertion order
    std::stable_sort(m_entries.begin(), m_entries.end(),
        [](const ClipEntry& a, const ClipEntry& b) {
            return a.pinned > b.pinned; // pinned=true comes first
        });
}

bool ClipboardManager::copyToClipboard(HWND hwnd, int index) const {
    if (index < 0 || index >= (int)m_entries.size()) return false;

    const std::wstring& text = m_entries[index].text;
    if (!OpenClipboard(hwnd)) return false;

    EmptyClipboard();
    size_t bytes = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, bytes);
    if (hMem) {
        wchar_t* pMem = (wchar_t*)GlobalLock(hMem);
        wcscpy_s(pMem, text.size() + 1, text.c_str());
        GlobalUnlock(hMem);
        SetClipboardData(CF_UNICODETEXT, hMem);
    }
    CloseClipboard();
    return true;
}

std::wstring ClipboardManager::readClipboardText(HWND hwnd) {
    std::wstring result;
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return result;
    if (!OpenClipboard(hwnd)) return result;

    HANDLE hData = GetClipboardData(CF_UNICODETEXT);
    if (hData) {
        wchar_t* pText = (wchar_t*)GlobalLock(hData);
        if (pText) {
            result = pText;
            GlobalUnlock(hData);
        }
    }
    CloseClipboard();
    return result;
}
