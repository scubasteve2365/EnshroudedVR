#pragma once
// Fork (scubasteve2365): the menu's navigation tones, made here as WAV in memory (nothing ships, not the game's audio).
// Ported from RiftApartVR's MenuSound (main.cpp, MIT, (c) 2026 scubasteve2365): short sine sweeps with a soft envelope,
// four volumes from Off. Lower and warmer than Rift Apart's, to suit Enshrouded's menus.
#include "fork_menu.hpp"
#include <windows.h>
#include <mmsystem.h>
#include <cmath>
#include <cstring>
#include <mutex>
#include <vector>
#pragma comment(lib, "winmm.lib")

namespace evr::fork::menu {

// Start pitch, end pitch (Hz), length (ms) for each Sound.
inline std::vector<uint8_t> toneWav(Sound kind, int volume) {
    static const float spec[][3] = {{0, 0, 0}, {900, 900, 24}, {1100, 1250, 30}, {700, 1050, 50}, {520, 880, 95}, {880, 520, 95}, {260, 220, 80}, {660, 990, 70}};
    static const float amp[4] = {0, 0.08f, 0.18f, 0.32f};
    const int k = int(kind);
    if (k <= 0 || k >= int(sizeof spec / sizeof spec[0]) || volume <= 0 || volume > 3) return {};
    const int rate = 22050, n = int(rate * spec[k][2] / 1000);
    std::vector<int16_t> pcm(static_cast<size_t>(n));
    double phase = 0;
    for (int i = 0; i < n; ++i) {
        const double t = double(i) / n;
        const double f = spec[k][0] + (spec[k][1] - spec[k][0]) * t;
        phase += 2 * 3.14159265358979 * f / rate;
        const double env = std::sin(3.14159265358979 * t);           // soft in, soft out
        const double v = (std::sin(phase) + 0.25 * std::sin(2 * phase)) / 1.25;   // a little body, not a pure beep
        pcm[size_t(i)] = int16_t(v * env * amp[volume] * 32767);
    }
    std::vector<uint8_t> wav(44 + pcm.size() * 2);
    auto put32 = [&](size_t at, uint32_t v) { std::memcpy(&wav[at], &v, 4); };
    auto put16 = [&](size_t at, uint16_t v) { std::memcpy(&wav[at], &v, 2); };
    std::memcpy(&wav[0], "RIFF", 4); put32(4, uint32_t(36 + pcm.size() * 2)); std::memcpy(&wav[8], "WAVEfmt ", 8);
    put32(16, 16); put16(20, 1); put16(22, 1); put32(24, rate); put32(28, rate * 2); put16(32, 2); put16(34, 16);
    std::memcpy(&wav[36], "data", 4); put32(40, uint32_t(pcm.size() * 2));
    std::memcpy(&wav[44], pcm.data(), pcm.size() * 2);
    return wav;
}

inline void play(Sound kind, int volume) {
    static std::mutex m;
    static std::vector<uint8_t> cache[8][4];
    if (kind == Sound::None || volume <= 0 || volume > 3) return;
    std::lock_guard<std::mutex> lock(m);
    auto& wav = cache[int(kind)][volume];
    if (wav.empty()) wav = toneWav(kind, volume);
    if (!wav.empty()) PlaySoundW(reinterpret_cast<LPCWSTR>(wav.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

}  // namespace evr::fork::menu
