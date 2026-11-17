#pragma once
// Fork (scubasteve2365): draws the mod menu into an RGBA picture with GDI (CPU only, as RiftApartVR's MenuDraw and
// momotori's bugReport::render do). Layout and colours from docs/MENU_DESIGN.md and docs/menu_mockup.png: the game's navy
// panel, gold edges, white text; Georgia for headings, Bahnschrift for rows (both Windows fonts, nothing ships).
// Output: width x height, R G B A bytes, alpha premultiplied (the quad uses BLEND_TEXTURE_SOURCE_ALPHA).
#include "fork_menu_briefs.hpp"
#include "fork_menu.hpp"
#include <windows.h>
#include <string>
#include <vector>

namespace evr::fork::menu {

constexpr int kWidth = 1024, kHeight = 800;
constexpr uint8_t kPanelAlpha = 240;

inline std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

struct Fonts {
    HFONT title = nullptr, tab = nullptr, row = nullptr, small = nullptr, tipTitle = nullptr;
    Fonts() {
        auto make = [](int h, int weight, const wchar_t* face) {
            return CreateFontW(-h, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
        };
        title = make(34, FW_BOLD, L"Georgia");
        tab = make(24, FW_BOLD, L"Georgia");
        row = make(26, FW_NORMAL, L"Bahnschrift");
        small = make(22, FW_NORMAL, L"Bahnschrift");
        tipTitle = make(24, FW_BOLD, L"Georgia");
    }
    ~Fonts() {
        for (HFONT f : {title, tab, row, small, tipTitle})
            if (f) DeleteObject(f);
    }
};

// The button names of the footer and tips, Xbox or PlayStation.
struct Names {
    const wchar_t *a, *b, *x, *lb, *rb;
};
inline Names names(bool playstation) {
    return playstation ? Names{L"Cross", L"Circle", L"Square", L"L1", L"R1"} : Names{L"A", L"B", L"X", L"LB", L"RB"};
}

class Painter {
public:
    Painter() {
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof bi.bmiHeader;
        bi.bmiHeader.biWidth = kWidth;
        bi.bmiHeader.biHeight = -kHeight;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        dc_ = CreateCompatibleDC(nullptr);
        bitmap_ = CreateDIBSection(dc_, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&bits_), nullptr, 0);
        old_ = SelectObject(dc_, bitmap_);
        SetBkMode(dc_, TRANSPARENT);
    }
    ~Painter() {
        if (dc_) {
            SelectObject(dc_, old_);
            DeleteDC(dc_);
        }
        if (bitmap_) DeleteObject(bitmap_);
    }
    Painter(const Painter&) = delete;
    Painter& operator=(const Painter&) = delete;

    // Draws the whole menu; returns RGBA premultiplied.
    std::vector<uint8_t> draw(const Menu& m, const std::string& version, const std::string& keyName) {
        const COLORREF navy = RGB(32, 36, 74), navy2 = RGB(44, 50, 98), gold = RGB(203, 173, 102), goldDim = RGB(120, 104, 70),
                       white = RGB(238, 238, 238), dim = RGB(165, 170, 195), grey = RGB(110, 114, 140), sel = RGB(236, 238, 245),
                       ink = RGB(30, 32, 58), line = RGB(70, 76, 120);
        fill({0, 0, kWidth, kHeight}, navy);
        frame({0, 0, kWidth, kHeight}, gold, 3);
        frame({8, 8, kWidth - 8, kHeight - 8}, goldDim, 1);
        text(L"ENSHROUDED VR", {36, 22, 700, 70}, fonts_.title, white, DT_LEFT);
        text(wide(version), {600, 34, kWidth - 36, 64}, fonts_.small, dim, DT_RIGHT);
        const Names n = names(m.playstationNames);
        // Tabs
        int x = 36;
        const int ty = 78;
        text(n.lb, {x, ty + 2, x + 40, ty + 34}, fonts_.small, gold, DT_LEFT);
        x += 44;
        // 0.1.7: more tabs than fit: the strip starts at the first tab that still lets the current one and the RB hint show.
        SelectObject(dc_, fonts_.tab);
        auto widthOf = [&](size_t i) { const auto s = wide(m.tabs[i].name); SIZE z{}; GetTextExtentPoint32W(dc_, s.c_str(), int(s.size()), &z); return int(z.cx) + 32; };
        const int room = kWidth - 36 - 50 - x;
        size_t first = 0;
        for (;;) {
            int used = 0;
            for (size_t i = first; i <= size_t(m.tab) && i < m.tabs.size(); ++i) used += widthOf(i);
            if (used <= room || first >= size_t(m.tab)) break;
            ++first;
        }
        if (first > 0) text(L"<", {x - 4, ty, x + 10, ty + 34}, fonts_.tab, dim, DT_LEFT), x += 16;
        bool cut = false;
        for (size_t i = first; i < m.tabs.size(); ++i) {
            const auto name = wide(m.tabs[i].name);
            SIZE sz{};
            SelectObject(dc_, fonts_.tab);
            GetTextExtentPoint32W(dc_, name.c_str(), int(name.size()), &sz);
            if (x + sz.cx > kWidth - 36 - 50) { cut = true; break; }
            if (int(i) == m.tab) {
                fill({x - 12, ty - 4, x + sz.cx + 12, ty + 36}, navy2);
                frame({x - 12, ty - 4, x + sz.cx + 12, ty + 36}, gold, 2);
            }
            text(name, {x, ty, x + sz.cx + 4, ty + 34}, fonts_.tab, int(i) == m.tab ? white : dim, DT_LEFT);
            x += sz.cx + 32;
        }
        if (cut) text(L">", {x - 10, ty, x + 6, ty + 34}, fonts_.tab, dim, DT_LEFT), x += 14;
        text(n.rb, {x - 6, ty + 2, x + 40, ty + 34}, fonts_.small, gold, DT_LEFT);
        // Rows
        int y = 140;
        const Row* currentRow = nullptr;
        if (!m.tabs.empty()) {
            const auto& rows = m.tabs[size_t(m.tab)].rows;
            for (size_t i = 0; i < rows.size(); ++i) {
                const auto& r = rows[i];
                const bool selected = int(i) == m.row;
                const bool blocked = !r.blocked.empty();
                // 2026-11-17: long tabs get shorter rows, so the explanation box keeps about 170 px for the tooltip and its text
                const int h = std::min(52, std::max(32, (kHeight - 70 - 12 - 170 - 16 - 140) / std::max<int>(1, int(rows.size()))));
                if (selected) {
                    fill({28, y, kWidth - 28, y + h - 4}, sel);
                    currentRow = &r;
                }
                const COLORREF fg = selected ? ink : blocked ? grey : white;
                text(wide(r.label), {48, y, 600, y + h - 4}, fonts_.row, fg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                std::wstring v = wide(valueText(r));
                if (r.kind == Kind::Action && m.confirmRow == r.id) v = L"Press again to confirm";
                else if (r.kind == Kind::Action) v = L"";
                if (selected && (r.kind == Kind::Choice || r.kind == Kind::Number) && !blocked) v = L"<   " + v + L"   >";
                text(v, {560, y, kWidth - 48, y + h - 4}, fonts_.row, fg, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                fill({40, y + h - 1, kWidth - 40, y + h}, line);
                y += h + 4;
            }
        }
        // Explanation area
        const int ey = std::max(y + 16, 470), eh = kHeight - 70 - ey - 12;
        fill({28, ey, kWidth - 28, ey + eh}, navy2);
        frame({28, ey, kWidth - 28, ey + eh}, gold, 2);
        if (currentRow) {
            text(wide(currentRow->label), {48, ey + 10, kWidth - 48, ey + 42}, fonts_.tipTitle, gold, DT_LEFT | DT_SINGLELINE);
            const std::string brief = briefOf(currentRow->id);   // 2026-11-17: the one-line tooltip first (fork_menu_briefs.hpp)
            std::wstring body = brief.empty() || brief == currentRow->tip ? wide(currentRow->tip) : wide(brief) + L"\n\n" + wide(currentRow->tip);
            if (!currentRow->blocked.empty()) body += L"\nNot available: " + wide(currentRow->blocked);
            else if (currentRow->nextLaunch) body += L"\nApplies at the next start of the game.";
            if (!currentRow->info.empty() && currentRow->kind != Kind::Info) body += L"\n" + wide(currentRow->info);
            if (!m.note.empty()) body += L"\n" + wide(m.note);
            if (m.confirmRow == currentRow->id) body += L"\nPress " + std::wstring(n.a) + L" again to do it, or move away to cancel.";
            text(body, {48, ey + 48, kWidth - 48, ey + eh - 8}, fonts_.small, white, DT_LEFT | DT_WORDBREAK);
        }
        // Footer
        fill({36, kHeight - 66, kWidth - 36, kHeight - 65}, gold);
        const std::wstring foot = std::wstring(n.a) + L" Choose    Left/Right Change    " + n.lb + L"/" + n.rb + L" Tabs    " + n.b +
                                  L" Close    Keyboard: " + wide(keyName);
        text(foot, {48, kHeight - 58, kWidth - 48, kHeight - 22}, fonts_.small, white, DT_LEFT | DT_SINGLELINE);
        GdiFlush();
        // BGRX -> RGBA, alpha for the whole panel, premultiplied.
        std::vector<uint8_t> out(size_t(kWidth) * kHeight * 4);
        for (size_t i = 0; i < size_t(kWidth) * kHeight; ++i) {
            const uint8_t b = bits_[i * 4], g = bits_[i * 4 + 1], r = bits_[i * 4 + 2];
            out[i * 4] = uint8_t(r * kPanelAlpha / 255);
            out[i * 4 + 1] = uint8_t(g * kPanelAlpha / 255);
            out[i * 4 + 2] = uint8_t(b * kPanelAlpha / 255);
            out[i * 4 + 3] = kPanelAlpha;
        }
        return out;
    }

private:
    void fill(RECT r, COLORREF c) {
        HBRUSH b = CreateSolidBrush(c);
        FillRect(dc_, &r, b);
        DeleteObject(b);
    }
    void frame(RECT r, COLORREF c, int w) {
        for (int i = 0; i < w; ++i) {
            fill({r.left + i, r.top + i, r.right - i, r.top + i + 1}, c);
            fill({r.left + i, r.bottom - i - 1, r.right - i, r.bottom - i}, c);
            fill({r.left + i, r.top + i, r.left + i + 1, r.bottom - i}, c);
            fill({r.right - i - 1, r.top + i, r.right - i, r.bottom - i}, c);
        }
    }
    void text(const std::wstring& s, RECT r, HFONT f, COLORREF c, UINT flags) {
        if (s.empty()) return;
        SelectObject(dc_, f);
        SetTextColor(dc_, c);
        DrawTextW(dc_, s.c_str(), int(s.size()), &r, flags | DT_NOPREFIX);
    }

    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ old_ = nullptr;
    uint8_t* bits_ = nullptr;
    Fonts fonts_;
};

}  // namespace evr::fork::menu
