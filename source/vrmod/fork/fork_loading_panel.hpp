#pragma once
// Fork (scubasteve2365) 0.1.46, Steve 2026-12-03: the notice shown on the plate while a world's eyes warm up, drawn in the
// mod menu's style (fork_menu_draw.hpp: navy panel, gold frame, Georgia) and saying "VR initializing", in place of
// momotori's blinking "VR Now Loading..." (evr::text::render). Instead of blinking, a short gold bar sweeps along a track
// under the words, so the frozen picture behind it still shows that something is going on.
// GDI on the CPU, once, when the plate is made. Output: opaque R G B A bytes (the plate copies them over its picture).
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <vector>

namespace evr::fork::loading {

struct Picture {
    uint32_t width = 0, height = 0;
    std::vector<uint8_t> rgba;                          // the panel
    uint32_t trackX = 0, trackY = 0, trackW = 0, trackH = 0;   // the sweep's track, in panel pixels
    uint32_t barW = 0;                                  // the moving bar's width; its height is trackH
    std::vector<uint8_t> bar;                           // the moving bar, barW x trackH, gold
};

constexpr const wchar_t* kText = L"VR initializing";

// pictureHeight: the plate's height in pixels. The panel is an eighth of it high and four times as wide.
inline Picture draw(uint32_t pictureWidth, uint32_t pictureHeight) {
    Picture p;
    const int H = (std::max<int>)(48, int(pictureHeight / 8)), W = (std::min<int>)(H * 4, int(pictureWidth));
    if (W <= 0 || uint32_t(H) > pictureHeight) return p;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = W;
    bi.bmiHeader.biHeight = -H;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return p;
    uint8_t* bits = nullptr;
    HBITMAP bitmap = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, reinterpret_cast<void**>(&bits), nullptr, 0);
    if (!bitmap || !bits) { if (bitmap) DeleteObject(bitmap); DeleteDC(dc); return p; }
    HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
    SetBkMode(dc, TRANSPARENT);
    const COLORREF navy = RGB(32, 36, 74), gold = RGB(203, 173, 102), goldDim = RGB(120, 104, 70), white = RGB(238, 238, 238);
    auto fill = [&](RECT r, COLORREF c) { HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b); };
    auto frame = [&](RECT r, COLORREF c, int w) {
        fill({r.left, r.top, r.right, r.top + w}, c);
        fill({r.left, r.bottom - w, r.right, r.bottom}, c);
        fill({r.left, r.top, r.left + w, r.bottom}, c);
        fill({r.right - w, r.top, r.right, r.bottom}, c);
    };
    const int edge = (std::max)(2, H / 45), inset = (std::max)(5, H / 17);
    fill({0, 0, W, H}, navy);
    frame({0, 0, W, H}, gold, edge);
    frame({inset, inset, W - inset, H - inset}, goldDim, 1);
    HFONT font = CreateFontW(-(std::max)(14, H * 30 / 100), 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Georgia");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetTextColor(dc, white);
    RECT words{inset, H * 14 / 100, W - inset, H * 64 / 100};
    DrawTextW(dc, kText, -1, &words, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    SelectObject(dc, oldFont);
    DeleteObject(font);
    p.trackH = uint32_t((std::max)(3, H / 28));
    p.trackX = uint32_t(W * 18 / 100);
    p.trackW = uint32_t(W * 64 / 100);
    p.trackY = uint32_t(H * 74 / 100);
    fill({int(p.trackX), int(p.trackY), int(p.trackX + p.trackW), int(p.trackY + p.trackH)}, goldDim);
    GdiFlush();
    p.width = uint32_t(W);
    p.height = uint32_t(H);
    p.rgba.resize(size_t(W) * H * 4);
    for (size_t i = 0; i < size_t(W) * H; ++i) {   // BGRX -> RGBA, opaque
        p.rgba[i * 4] = bits[i * 4 + 2];
        p.rgba[i * 4 + 1] = bits[i * 4 + 1];
        p.rgba[i * 4 + 2] = bits[i * 4];
        p.rgba[i * 4 + 3] = 255;
    }
    SelectObject(dc, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(dc);
    p.barW = (std::max<uint32_t>)(4, p.trackW / 5);
    p.bar.resize(size_t(p.barW) * p.trackH * 4);
    for (size_t i = 0; i < size_t(p.barW) * p.trackH; ++i) {
        p.bar[i * 4] = 203; p.bar[i * 4 + 1] = 173; p.bar[i * 4 + 2] = 102; p.bar[i * 4 + 3] = 255;
    }
    return p;
}

// Where the bar sits along the track at time now (ms): there and back in 2.4 s.
inline uint32_t barOffset(const Picture& p, uint64_t now) {
    if (p.trackW <= p.barW) return 0;
    const uint64_t period = 2400, t = now % period, half = period / 2;
    const uint64_t span = p.trackW - p.barW, phase = t < half ? t : period - t;
    return uint32_t(span * phase / half);
}

}  // namespace evr::fork::loading
