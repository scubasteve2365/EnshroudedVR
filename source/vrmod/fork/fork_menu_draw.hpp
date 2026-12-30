#pragma once
// Fork (scubasteve2365): draws the mod menu into an RGBA picture with GDI (CPU only, as RiftApartVR's MenuDraw and
// momotori's bugReport::render do). Look (0.1.58, headset feedback 2026-12-25: more like the game's menu): the game's Settings screen. Navy tab
// bar with a gold line and a glow under the current tab, navy row plates, a near-white plate with dark text on the current row,
// chevrons, a slider with a diamond for numbers, the grey and gold framed plate for buttons, round button glyphs. Colours measured
// from the game's own menus. The game's font is inside its archives; Candara (every Windows 11) is the closest
// system font. Nothing ships.
// Output: width x height, R G B A bytes, alpha premultiplied (the quad uses BLEND_TEXTURE_SOURCE_ALPHA).
#include "fork_menu_briefs.hpp"
#include "fork_menu.hpp"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace evr::fork::menu {

constexpr int kWidth = 1024, kHeight = 800;
// The headset mixes in linear light: at 240 a white light behind the panel still showed as grey 70 of 255 and the HUD's text was
// readable through the menu (measured in the game, 2026-12-25). 252 lets about 28 through.
constexpr uint8_t kPanelAlpha = 252;

inline std::wstring wide(const std::string& s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
    return w;
}

struct Fonts {
    HFONT title = nullptr, tab = nullptr, row = nullptr, value = nullptr, valueSmall = nullptr, small = nullptr, tipTitle = nullptr, warn = nullptr, glyph = nullptr;
    HFONT tip[3] = {};   // the explanation: the largest that fits
    Fonts() {
        auto make = [](int h, int weight, const wchar_t* face = L"Candara") {
            return CreateFontW(-h, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               ANTIALIASED_QUALITY, DEFAULT_PITCH, face);
        };
        title = make(38, FW_BOLD);
        tab = make(22, FW_BOLD);
        row = make(27, FW_NORMAL);
        value = make(26, FW_BOLD);
        valueSmall = make(22, FW_BOLD);   // a long choice
        small = make(22, FW_NORMAL);
        tipTitle = make(26, FW_BOLD);
        warn = make(24, FW_BOLD);
        glyph = make(17, FW_BOLD, L"Segoe UI");   // button letters: Candara's 1 is half height, L1 and R1 read badly
        tip[0] = make(24, FW_NORMAL);
        tip[1] = make(22, FW_NORMAL);
        tip[2] = make(20, FW_NORMAL);
    }
    ~Fonts() {
        for (HFONT f : {title, tab, row, value, valueSmall, small, tipTitle, warn, glyph, tip[0], tip[1], tip[2]})
            if (f) DeleteObject(f);
    }
};

// The button names used in the explanation's text, Xbox or PlayStation (the footer draws them as glyphs).
struct Names {
    const wchar_t *a, *lb, *rb;
};
inline Names names(bool playstation) { return playstation ? Names{L"Cross", L"L1", L"R1"} : Names{L"A", L"LB", L"RB"}; }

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
        const COLORREF white = RGB(255, 255, 255), warm = RGB(255, 251, 236), second = RGB(196, 201, 210), grey = RGB(150, 152, 166),
                       faint = RGB(126, 128, 140), plate = RGB(37, 44, 70), gold = RGB(196, 176, 112), ink = RGB(24, 24, 28);
        const bool ps = m.playstationNames;
        const Names n = names(ps);
        // The page: dark navy; the tab bar over it, lighter towards its gold line
        constexpr int kBar = 122;
        blend(0, 0, kWidth, kHeight, RGB(13, 18, 33), 1);
        for (int y = 0; y < kBar; ++y) {
            const double t = double(y) / kBar;
            blend(0, y, kWidth, 1, RGB(int(34 + 14 * t), int(36 + 13 * t), int(58 + 19 * t)), 1);
        }
        text(L"ENSHROUDED VR", {36, 18, 700, 70}, fonts_.title, warm, DT_LEFT | DT_SINGLELINE, 3);
        text(wide(version), {600, 32, kWidth - 36, 64}, fonts_.small, faint, DT_RIGHT | DT_SINGLELINE);
        // Tabs. More than fit: the strip starts at the first tab that still lets the current one and the RB hint show.
        const int ty = 78, th = 40;
        std::vector<size_t> shown;
        size_t at = 0;   // the current tab's place in the strip
        for (size_t i = 0; i < m.tabs.size(); ++i) {
            if (m.tabs[i].hidden) continue;
            if (int(i) == m.tab) at = shown.size();
            shown.push_back(i);
        }
        constexpr int kGap = 26, kTrack = 1;   // 26: all six tabs fit in Candara
        auto label = [&](size_t k) { std::wstring s = wide(m.tabs[shown[k]].name); CharUpperBuffW(s.data(), DWORD(s.size())); return s; };
        auto widthOf = [&](size_t k) { return textWidth(label(k), fonts_.tab, kTrack) + kGap; };
        int x = 36;
        pill(n.lb, x, ty + 7);
        x += 44 + kGap / 2 + 6;
        const int stripEnd = kWidth - 36 - 44 - 16;
        size_t first = 0;
        for (; first < at; ++first) {
            int used = 0;
            for (size_t k = first; k <= at; ++k) used += widthOf(k);
            if (x + used - kGap <= stripEnd) break;
        }
        if (first > 0) arrow(x - kGap / 2 + 4, ty + th / 2, -1, second), x += 8;
        for (size_t k = first; k < shown.size(); ++k) {
            const int w = widthOf(k) - kGap;
            if (x + w > stripEnd) { arrow(x - kGap / 2 + 4, ty + th / 2, 1, second); break; }
            if (k == at) glow(x + w / 2, kBar, w / 2 + 34);
            text(label(k), {x, ty, x + w + 8, ty + th}, fonts_.tab, k == at ? white : grey, DT_LEFT | DT_VCENTER | DT_SINGLELINE, kTrack);
            x += w + kGap;
        }
        pill(n.rb, kWidth - 36 - 44, ty + 7);
        goldLine(kBar, gold);
        // Rows
        int y = 138;
        if (!m.warnTitle.empty()) {   // the warning strip: amber, on every tab; the rows move down under it
            constexpr int top = 134, high = 60;
            blend(36, top, kWidth - 72, high, RGB(72, 50, 18), 1);
            blend(36, top, 6, high, RGB(244, 178, 60), 1);
            warningSign(72, top + high / 2);
            text(wide(m.warnTitle), {104, top + 4, kWidth - 48, top + 32}, fonts_.warn, RGB(255, 206, 110), DT_LEFT | DT_SINGLELINE);
            text(wide(m.warnText), {104, top + 32, kWidth - 44, top + high}, fonts_.tip[1], RGB(255, 244, 222), DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
            y = top + high + 6;
        }
        const Row* currentRow = nullptr;
        if (!m.tabs.empty()) {
            const auto& rows = m.tabs[size_t(m.tab)].rows;
            // 2026-11-17: long tabs get shorter rows, so the explanation keeps its room
            const int pitch = std::clamp((kHeight - 62 - 190 - y) / std::max(1, int(rows.size())), 34, 48);
            for (size_t i = 0; i < rows.size(); ++i, y += pitch) {
                const auto& r = rows[i];
                const bool selected = int(i) == m.row, blocked = !r.blocked.empty();
                const int h = pitch - 3, cy = y + h / 2;
                if (selected) currentRow = &r;
                if (r.kind == Kind::Action) {
                    const bool asks = m.confirmRow == r.id;
                    button(36, y, kWidth - 72, h, selected);
                    text(asks ? wide(r.label) + L": press again to confirm" : wide(r.label), {60, y, kWidth - 60, y + h}, fonts_.value,
                         blocked ? faint : selected ? ink : RGB(255, 240, 176), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                    continue;
                }
                slab(36, y, kWidth - 72, h, selected ? RGB(231, 231, 231) : plate, selected);
                const COLORREF fg = blocked ? (selected ? RGB(140, 140, 144) : faint) : selected ? ink : RGB(236, 237, 240);
                // dark letters on the light row look thinner in the headset than light ones on dark: the highlighted name is bold
                const HFONT nameFont = selected && textWidth(wide(r.label), fonts_.value, 0) <= 444 ? fonts_.value : fonts_.row;
                text(wide(r.label), {56, y, 500, y + h}, nameFont, fg, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
                const std::wstring v = wide(valueText(r));
                constexpr int kValueL = 520, kValueR = kWidth - 60;   // the value half: chevrons at its ends
                if (r.kind == Kind::Number) {
                    slider(kValueL, kValueR - 134, cy, std::min(h / 2 - 5, 13), r.max > r.min ? (r.number - r.min) / (r.max - r.min) : 0, fg);
                    text(v, {kValueR - 120, y, kValueR + 4, y + h}, fonts_.value, fg, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
                } else {
                    if (r.kind == Kind::Choice && r.choices.size() > 1 && !blocked) {   // choices go round: both ways always lead on
                        chevron(kValueL, cy, -1, fg);
                        chevron(kValueR, cy, 1, fg);
                    }
                    const HFONT f = textWidth(v, fonts_.value, 0) > kValueR - kValueL - 36 ? fonts_.valueSmall : fonts_.value;
                    text(v, {kValueL + 14, y, kValueR - 14, y + h}, f, fg, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
            }
        }
        // The explanation: what the row does, then what matters now, then the longer text in the largest size that fits
        const int bottom = kHeight - 62, ey = std::max(y + 10, 500);
        blend(36, ey, kWidth - 72, bottom - ey, RGB(24, 30, 50), 1);
        if (currentRow) {
            text(wide(currentRow->label), {54, ey + 8, kWidth - 54, ey + 40}, fonts_.tipTitle, warm, DT_LEFT | DT_SINGLELINE);
            const std::string brief = briefOf(currentRow->id);   // 2026-11-17: the one-line tooltip first (fork_menu_briefs.hpp)
            std::wstring lead = wide(brief);
            if (!currentRow->blocked.empty()) lead += L"\nNot available: " + wide(currentRow->blocked);
            if (!currentRow->info.empty() && currentRow->kind != Kind::Info) lead += L"\n" + wide(currentRow->info);
            if (!m.note.empty()) lead += L"\n" + wide(m.note);
            if (m.confirmRow == currentRow->id) lead += L"\nPress " + std::wstring(n.a) + L" again to do it, or move away to cancel.";
            std::wstring more = brief == currentRow->tip ? L"" : wide(currentRow->tip);
            if (currentRow->nextLaunch) more += L" Applies at the next start of the game.";
            const int top = ey + 42, room = bottom - 6 - top, w = kWidth - 108;
            size_t f = 0;
            while (f < 2 && textHeight(lead, fonts_.tip[f], w) + 4 + textHeight(more, fonts_.tip[f], w) > room) ++f;
            const int used = std::min(room, textHeight(lead, fonts_.tip[f], w));
            text(lead, {54, top, 54 + w, top + used}, fonts_.tip[f], white, DT_LEFT | DT_WORDBREAK);
            text(more, {54, top + used + 4, 54 + w, bottom - 6}, fonts_.tip[f], second, DT_LEFT | DT_WORDBREAK | DT_END_ELLIPSIS | DT_EDITCONTROL);
        }
        // Footer, as the game's: glyph then word, at the right
        const int fy = kHeight - 46;
        int fx = kWidth - 36;
        auto hint = [&](int button, const wchar_t* word) {
            fx -= textWidth(word, fonts_.small, 0);
            text(word, {fx, fy, fx + 200, fy + 30}, fonts_.small, white, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
            fx -= 22;
            buttonGlyph(button, fx, fy + 15, ps);
            fx -= 38;
        };
        hint(1, L"Close");
        hint(0, L"Choose");
        text(L"Left / Right: change     " + std::wstring(n.lb) + L" / " + n.rb + L": tabs     Keyboard: " + wide(keyName),
             {36, fy, 640, fy + 30}, fonts_.small, faint, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        GdiFlush();
        // BGRX -> RGBA premultiplied. The panel lets a little of the world through; bright pixels (text, glyphs) are solid.
        std::vector<uint8_t> out(size_t(kWidth) * kHeight * 4);
        for (size_t i = 0; i < size_t(kWidth) * kHeight; ++i) {
            const uint8_t b = bits_[i * 4], g = bits_[i * 4 + 1], r = bits_[i * 4 + 2];
            const unsigned a = std::max<unsigned>(kPanelAlpha, std::max({r, g, b}));
            out[i * 4] = uint8_t(r * a / 255);
            out[i * 4 + 1] = uint8_t(g * a / 255);
            out[i * 4 + 2] = uint8_t(b * a / 255);
            out[i * 4 + 3] = uint8_t(a);
        }
        return out;
    }

private:
    // ---- pixels (GDI has no soft edges): colour c over what is there, by a coverage of 0 to 1 ----
    void dot(int x, int y, COLORREF c, double cover) {
        if (x < 0 || y < 0 || x >= kWidth || y >= kHeight || cover <= 0) return;
        uint8_t* p = bits_ + (size_t(y) * kWidth + size_t(x)) * 4;
        const double k = std::min(cover, 1.0);
        p[0] = uint8_t(p[0] + (GetBValue(c) - p[0]) * k + 0.5);
        p[1] = uint8_t(p[1] + (GetGValue(c) - p[1]) * k + 0.5);
        p[2] = uint8_t(p[2] + (GetRValue(c) - p[2]) * k + 0.5);
    }
    void blend(int x, int y, int w, int h, COLORREF c, double cover) {
        GdiFlush();
        for (int j = y; j < y + h; ++j)
            for (int i = x; i < x + w; ++i) dot(i, j, c, cover);
    }
    // How far a plate's edge is worn away at column i, in pixels: straight with a few shallow nicks, as the game's highlighted row.
    static double wear(int i, double phase) {
        const double nick = std::sin(i * 0.0317 + phase) * std::sin(i * 0.0119 + phase * 2);
        return 0.1 + 0.1 * std::sin(i * 0.11 + phase) + std::max(0.0, nick - 0.62) * 3.6;
    }
    // A row's plate.
    void slab(int x, int y, int w, int h, COLORREF c, bool rough) {
        GdiFlush();
        for (int i = 0; i < w; ++i) {
            const double top = rough ? wear(i, 1) : 0, low = rough ? wear(i, 4) : 0;
            for (int j = 0; j < h; ++j) dot(x + i, y + j, c, std::min(j + 1 - top, h - low - j));
        }
    }
    // A button's plate: pointed ends, a silver edge, a thin gold line inside.
    void button(int x, int y, int w, int h, bool selected) {
        GdiFlush();
        const double half = h / 2.0, slant = 0.45;
        for (int j = 0; j < h; ++j) {
            const double dy = std::fabs(j + 0.5 - half), t = double(j) / h;
            const COLORREF face = selected ? RGB(231, 231, 231) : RGB(int(72 + 14 * t), int(72 + 14 * t), int(80 + 18 * t));
            for (int i = 0; i < w; ++i) {
                const double in = std::min((std::min(i, w - 1 - i) + 0.5 - dy * slant) * 0.91, half - dy);   // depth inside the outline
                if (in <= -1) continue;
                dot(x + i, y + j, face, in + 0.5);
                if (!selected) dot(x + i, y + j, j < half ? RGB(168, 172, 190) : RGB(112, 114, 130), std::min(in + 0.5, 1.6 - in) * 0.85);
                dot(x + i, y + j, selected ? RGB(150, 124, 66) : RGB(190, 146, 78), (1.0 - std::fabs(in - 5)) * 0.8);
            }
        }
    }
    // The warm light on the gold line under the current tab, its middle at (cx, bottom).
    void glow(int cx, int bottom, int reach) {
        GdiFlush();
        for (int j = 0; j < 46; ++j)
            for (int i = -reach; i <= reach; ++i) {
                const double side = 1 - double(i) * i / (double(reach) * reach), up = 1 - j / 46.0;
                dot(cx + i, bottom - 1 - j, RGB(255, 226, 170), 0.5 * side * side * up * up);
            }
    }
    void goldLine(int y, COLORREF c) {
        blend(0, y - 1, kWidth, 1, c, 0.45);
        blend(0, y, kWidth, 2, c, 1);
        blend(0, y + 2, kWidth, 1, c, 0.35);
    }
    // A number's place in its range: a thin line with end ticks and a diamond.
    void slider(int x0, int x1, int cy, int tick, double at, COLORREF c) {
        blend(x0, cy, x1 - x0, 1, c, 0.65);
        blend(x0, cy - tick, 1, 2 * tick + 1, c, 0.8);
        blend(x1, cy - tick, 1, 2 * tick + 1, c, 0.8);
        const double cx = x0 + std::clamp(at, 0.0, 1.0) * (x1 - x0);
        for (int j = -9; j <= 9; ++j)
            for (int i = int(cx) - 10; i <= int(cx) + 10; ++i) dot(i, cy + j, c, 8.5 - std::fabs(i - cx) - std::abs(j));
    }
    // A chevron as the game's, an arrowhead notched at the back, its middle at (x, y); way 1 points right, -1 left.
    void chevron(int x, int y, int way, COLORREF c) {
        GdiFlush();
        for (int j = -9; j <= 9; ++j) {
            const double front = 5 - std::abs(j) * 1.15, thick = 6 - std::abs(j) * 0.62;
            for (int i = -9; i <= 9; ++i) dot(x + i * way, y + j, c, std::min(front - i + 0.5, i - front + thick + 0.5));
        }
    }
    // A small triangle, its middle at (x, y); way 1 points right, -1 left.
    void arrow(int x, int y, int way, COLORREF c) {
        GdiFlush();
        for (int i = 0; i < 9; ++i)
            for (int j = -8; j <= 8; ++j) dot(way > 0 ? x - 4 + i : x + 4 - i, y + j, c, std::clamp((9 - i) * 0.78 - std::abs(j) + 0.5, 0.0, 1.0));
    }
    // An amber triangle with a dark exclamation mark, its middle at (cx, cy).
    void warningSign(int cx, int cy) {
        GdiFlush();
        const COLORREF amber = RGB(244, 178, 60), dark = RGB(40, 26, 6);
        for (int j = -16; j <= 16; ++j)
            for (int i = -20; i <= 20; ++i) dot(cx + i, cy + j, amber, std::min((j + 16) * 0.5 - std::abs(i) * 0.9 + 1.5, 14.5 - j));
        for (int j = -7; j <= 4; ++j)
            for (int i = -3; i <= 3; ++i) dot(cx + i, cy + j, dark, 2.3 - std::abs(i) - (j + 7) * 0.06);
        disc(cx, cy + 9, 1.9, dark);
    }
    void disc(double cx, double cy, double r, COLORREF c) {
        GdiFlush();
        for (int j = int(cy - r) - 1; j <= int(cy + r) + 1; ++j)
            for (int i = int(cx - r) - 1; i <= int(cx + r) + 1; ++i) dot(i, j, c, r + 0.5 - std::hypot(i - cx, j - cy));
    }
    // button 0: A or Cross, 1: B or Circle; its middle at (cx, cy).
    void buttonGlyph(int button, int cx, int cy, bool playstation) {
        if (!playstation) {
            disc(cx, cy, 13, button == 0 ? RGB(88, 146, 48) : RGB(190, 52, 44));
            text(button == 0 ? L"A" : L"B", {cx - 13, cy - 13, cx + 14, cy + 14}, fonts_.glyph, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            return;
        }
        disc(cx, cy, 13, RGB(62, 66, 76));
        const COLORREF c = button == 0 ? RGB(150, 178, 226) : RGB(232, 120, 116);
        for (int j = -8; j <= 8; ++j)
            for (int i = -8; i <= 8; ++i) {
                const double away = button == 1 ? std::fabs(std::hypot(i, j) - 6)
                                  : std::max(std::abs(i), std::abs(j)) > 6 ? 9 : std::min(std::abs(i - j), std::abs(i + j)) / 1.4142;
                dot(cx + i, cy + j, c, 1.6 - away);
            }
    }
    // LB, RB, L1, R1: a light rounded plate with dark letters, 44 x 26.
    void pill(const wchar_t* s, int x, int y) {
        GdiFlush();
        for (int j = 0; j < 26; ++j)
            for (int i = 0; i < 44; ++i) {
                const double dx = std::max({7.0 - i, i - 36.0, 0.0}), dy = std::max({7.0 - j, j - 18.0, 0.0});
                dot(x + i, y + j, RGB(196, 201, 210), 7.5 - std::hypot(dx, dy));
            }
        text(s, {x, y, x + 44, y + 25}, fonts_.glyph, RGB(16, 18, 24), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }

    // ---- text; track: extra pixels between letters ----
    void text(const std::wstring& s, RECT r, HFONT f, COLORREF c, UINT flags, int track = 0) {
        if (s.empty()) return;
        SelectObject(dc_, f);
        SetTextColor(dc_, c);
        SetTextCharacterExtra(dc_, track);
        DrawTextW(dc_, s.c_str(), int(s.size()), &r, flags | DT_NOPREFIX);
    }
    int textWidth(const std::wstring& s, HFONT f, int track) {
        SelectObject(dc_, f);
        SetTextCharacterExtra(dc_, track);
        SIZE z{};
        GetTextExtentPoint32W(dc_, s.c_str(), int(s.size()), &z);
        return int(z.cx);
    }
    int textHeight(const std::wstring& s, HFONT f, int width) {
        if (s.empty()) return 0;
        SelectObject(dc_, f);
        SetTextCharacterExtra(dc_, 0);
        RECT r{0, 0, width, 0};
        return DrawTextW(dc_, s.c_str(), int(s.size()), &r, DT_LEFT | DT_WORDBREAK | DT_CALCRECT | DT_NOPREFIX);
    }

    HDC dc_ = nullptr;
    HBITMAP bitmap_ = nullptr;
    HGDIOBJ old_ = nullptr;
    uint8_t* bits_ = nullptr;
    Fonts fonts_;
};

}  // namespace evr::fork::menu
