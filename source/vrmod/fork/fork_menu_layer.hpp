#pragma once
// Fork (scubasteve2365): the mod menu in the Vulkan layer (evr_diagnostic.dll). Owns its own OpenXR quad and swapchain,
// fixed in the room where it opens, appended to every frame the OpenXR client ends (include/evr/openxr_client.hpp: the
// game thread's frame and the refresh thread's). Reads the pad (XInput, underneath its own hooks) and the keyboard, and
// while it is open, and until every button and key is up after it closes, the game gets an idle pad and no keys:
//   - XInputGetState and XInputGetStateEx (ordinal 100) in xinput1_4.dll hooked with MinHook (the game calls them through
//     its own table; momotori's fixture swaps that table and still ends in these functions),
//   - user32!GetRawInputData hooked with MinHook: keyboard records come back as the release of no key. The executable's
//     import slot is left alone (layer/screen_xr.hpp checks that it still points at the system function).
// The picture is drawn on the CPU (fork_menu_draw.hpp) and copied into the swapchain only when it changed, on the game
// thread with the client's queue lock. Plain log: EnshroudedVR\logs\mod_menu.log. Settings: EVR_SETTINGS_INI, saved at
// every change. [Environment] EVR_FORK_MENU=0 turns the whole menu off.
#include "fork_dlss_state.hpp"
#include "fork_reticle.hpp"
#include "fork_warp_scale.hpp"   // the eye rebuild's world scale
#include "fork_menu.hpp"
#include "fork_menu_draw.hpp"
#include "fork_menu_sound.hpp"
#include "fork_menu_hook.hpp"
#include "fork_dualsense.hpp"
#include "fork_steady_hud.hpp"
#include "fork_version.hpp"
#include "fork_eye_watch_state.hpp"
#include "fork_snapshot.hpp"
#include "fork_vr_failed.hpp"
#include <evr/vr_settings.hpp>
#include <evr/vulkan.hpp>
#include <evr/openxr_client.hpp>
#include <evr/eye_panel.hpp>
#include <evr/aim_mark.hpp>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <MinHook.h>
#include <windows.h>
#include <psapi.h>
#include <xinput.h>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <mutex>
#include <share.h>
#include <sstream>
#include <string>
#include <vector>

namespace evr::fork::menu {



// ---- input hooks ----
using XInputStateFn = DWORD(WINAPI*)(DWORD, XINPUT_STATE*);
using RawFn = UINT(WINAPI*)(HRAWINPUT, UINT, LPVOID, PUINT, UINT);
inline XInputStateFn origState = nullptr, origStateEx = nullptr;
inline RawFn origRaw = nullptr;
inline std::atomic<bool> blockPad{false}, blockKeys{false};
inline std::atomic<uint64_t> padBlocked{0}, keysBlocked{0};

// A PlayStation pad the game does not play with by itself (the test PC, virtual DS4, 2026-11-10: the game opened it but did not
// move) is handed to the game as the Xbox pad on port 0: its presses are added to port 0's state, and port 0 reads as
// connected while it is there. Opt-in: [Environment] EVR_FORK_PLAYSTATION_TO_GAME=1. Not enough by itself (2026-11-10,
// ds4_togame): with no Xbox pad attached the game does not call XInputGetState at all, so it never sees port 0; it would
// also need the game's pad rescan (momotori's controller fixture knows one). Off by default until that is solved.
using XInputCapsFn = DWORD(WINAPI*)(DWORD, DWORD, XINPUT_CAPABILITIES*);
inline XInputCapsFn origCaps = nullptr;
inline std::atomic<uint64_t> dsToGame{0};
inline bool playstationToGame() {
    static const bool on = [] {
        char v[8]{};
        return GetEnvironmentVariableA("EVR_FORK_PLAYSTATION_TO_GAME", v, sizeof v) == 1 && v[0] == '1';
    }();
    return on;
}
inline DWORD mergePlaystation(DWORD user, XINPUT_STATE* s, DWORD r) {
    ds::State d;
    if (user != 0 || !s || !playstationToGame() || !ds::read(d)) return r;
    static DWORD packet = 0x40000000;
    if (r != ERROR_SUCCESS) {
        *s = {};
        s->dwPacketNumber = ++packet;
    } else if (d.buttons || d.lt || d.rt || d.lx || d.ly) {
        s->dwPacketNumber += 0x10000;
    }
    auto& g = s->Gamepad;
    g.wButtons |= d.buttons;
    g.bLeftTrigger = std::max(g.bLeftTrigger, d.lt);
    g.bRightTrigger = std::max(g.bRightTrigger, d.rt);
    if (std::abs(int(d.lx)) > std::abs(int(g.sThumbLX))) g.sThumbLX = d.lx;
    if (std::abs(int(d.ly)) > std::abs(int(g.sThumbLY))) g.sThumbLY = d.ly;
    ++dsToGame;
    return ERROR_SUCCESS;
}
inline DWORD WINAPI hookCaps(DWORD user, DWORD flags, XINPUT_CAPABILITIES* c) {
    const DWORD r = origCaps(user, flags, c);
    ds::State d;
    if (r == ERROR_SUCCESS || user != 0 || !c || !playstationToGame() || !ds::read(d)) return r;
    *c = {};
    c->Type = XINPUT_DEVTYPE_GAMEPAD;
    c->SubType = XINPUT_DEVSUBTYPE_GAMEPAD;
    c->Gamepad.wButtons = 0xf3ff;
    c->Gamepad.bLeftTrigger = c->Gamepad.bRightTrigger = 0xff;
    c->Gamepad.sThumbLX = c->Gamepad.sThumbLY = c->Gamepad.sThumbRX = c->Gamepad.sThumbRY = -64;
    return ERROR_SUCCESS;
}
inline DWORD WINAPI hookState(DWORD user, XINPUT_STATE* s) {
    const DWORD r = mergePlaystation(user, s, origState(user, s));
    if (r == ERROR_SUCCESS && s && blockPad.load()) { s->Gamepad = {}; ++padBlocked; }
    return r;
}
inline DWORD WINAPI hookStateEx(DWORD user, XINPUT_STATE* s) {
    const DWORD r = mergePlaystation(user, s, origStateEx(user, s));
    if (r == ERROR_SUCCESS && s && blockPad.load()) { s->Gamepad = {}; ++padBlocked; }
    return r;
}
inline UINT WINAPI hookRaw(HRAWINPUT handle, UINT command, LPVOID data, PUINT size, UINT header) {
    const UINT r = origRaw(handle, command, data, size, header);
    if (data && command == RID_INPUT && r != UINT(-1) && r >= sizeof(RAWINPUTHEADER) && blockKeys.load()) {
        auto* in = static_cast<RAWINPUT*>(data);
        if (in->header.dwType == RIM_TYPEKEYBOARD) {
            in->data.keyboard.VKey = 0xFF;       // no key
            in->data.keyboard.MakeCode = 0;
            in->data.keyboard.Flags = RI_KEY_BREAK;
            in->data.keyboard.Message = WM_KEYUP;
            ++keysBlocked;
        }
    }
    return r;
}

class LayerMenu {
public:
    // Called by the OpenXR client for every frame it ends. gameThread: may read input, update and upload.
    void append(const XrAccess& xr, const XrCompositionLayerBaseHeader** layers, uint32_t& count, uint32_t capacity, bool gameThread) noexcept {
        try {
            if (disabled_) return;
            if (gameThread) tick(xr);
            // Panel with the mod menu open: SteamVR drew momotori's nearer HUD quads (1.5 m) over the menu (1.6 m) although the
            // menu is the last layer (2026-11-11, steady2 1_panel.png: the action bar's slots over the menu). While the menu is
            // open it takes the game's input anyway, so his UI quads are left out until it closes.
            const bool menuCovers = visible_ && !(picture::steady() && !steadyFailed_);
            if (menuCovers || (picture::steady() && !steadyHudFailed_ && steadyHud_.ready() && steadyHudDraws_ > 0)) {
                // Steady: momotori's UI is in the eye images (steadyDraw); his quads of it are left out
                uint32_t kept = 0, dropped = 0;
                for (uint32_t i = 0; i < count; ++i) {
                    if (layers[i] && layers[i]->type == XR_TYPE_COMPOSITION_LAYER_QUAD) { ++dropped; continue; }
                    layers[kept++] = layers[i];
                }
                count = kept;
                if (dropped && !menuCovers && !steadyHudDropLogged_) { steadyHudDropLogged_ = true; say("Steady: momotori's UI quads left out of the frame (" + std::to_string(dropped) + " this frame)"); }
                if (dropped && menuCovers && !menuCoverLogged_) { menuCoverLogged_ = true; say("Panel: momotori's UI quads left out while the mod menu is open (" + std::to_string(dropped) + " this frame)"); }
            }
            std::lock_guard<std::mutex> lock(mutex_);
            if (!visible_ || !swapchain_ || session_ != xr.session || !uploadedOnce_ || count >= capacity) return;
            if (picture::steady() && !steadyFailed_) return;   // Steady: drawn into each eye's image instead (steadyDraw)
            quad_ = XrCompositionLayerQuad{XR_TYPE_COMPOSITION_LAYER_QUAD};
            quad_.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
            quad_.space = xr.local;
            quad_.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
            quad_.subImage.swapchain = swapchain_;
            quad_.subImage.imageRect.extent = {kWidth, kHeight};
            quad_.pose = pose_;
            quad_.size = {width_, width_ * float(kHeight) / float(kWidth)};
            layers[count++] = reinterpret_cast<const XrCompositionLayerBaseHeader*>(&quad_);
            ++submitted_;
        } catch (const std::exception& e) {
            fail(e.what());
        } catch (...) {
            fail("unknown");
        }
    }

    // The HUD's quad (layer/native_xr.hpp, just before it hands the placement to the client): HUD mode, size and position
    // from the HUD tab. Fixed: in the room where the last recenter put it (level, facing you); Follows head: from the
    // head pose each frame; Hidden: a quad too small to see. The aim cluster's parts keep their own poses.
    void hud(evr::UiQuadPlacement& p, const XrSpaceLocation& head) noexcept {
        try {
            if (disabled_ || !started_) return;
            const Row* mode = menu_.find("hud_mode");
            const Row* d = menu_.find("hud_distance");
            if (!mode || !d) return;
            const HudElem whole = hudElems_[0];
            const bool valid = (head.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)) ==
                               (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT);
            if (!valid) return;
            if (mode->choice == 0 && (!hudPlaced_ || hudRecenter_)) {
                hudOrigin_ = levelPose(head.pose);
                hudPlaced_ = true;
                hudRecenter_ = false;
            }
            const XrPosef origin = mode->choice == 1 ? head.pose : hudOrigin_;
            p.localSpace = true;
            p.distance = float(d->number);
            p.width = mode->choice == 2 ? 0.001f : float(2.0 * whole.size);
            // offsets along the origin's right and up
            const auto& q = origin.orientation;
            const float rx = 1 - 2 * (q.y * q.y + q.z * q.z), ry = 2 * (q.x * q.y + q.w * q.z), rz = 2 * (q.x * q.z - q.w * q.y);
            const float ux = 2 * (q.x * q.y - q.w * q.z), uy = 1 - 2 * (q.x * q.x + q.z * q.z), uz = 2 * (q.y * q.z + q.w * q.x);
            const float ox = float(whole.x), oy = float(whole.y);
            p.origin.position = {origin.position.x + rx * ox + ux * oy, origin.position.y + ry * ox + uy * oy, origin.position.z + rz * ox + uz * oy};
            p.origin.orientation = {q.x, q.y, q.z, q.w};
            if (mode->choice != 2) splitHud(p, rx, ry, rz, ux, uy, uz);
            int key = mode->choice * 1000003 + int(whole.size * 100) * 1009 + int(whole.x * 100) * 101 + int(whole.y * 100) * 11 + int(d->number * 10);
            for (size_t i = 1; i < hudElems_.size(); ++i)
                key = key * 31 + int(hudElems_[i].size * 100) * 7 + int(hudElems_[i].x * 100) * 3 + int(hudElems_[i].y * 100);
            if (key != hudLogged_) {
                hudLogged_ = key;
                char line[200];
                snprintf(line, sizeof line, "HUD quad placed: %s, width %.2f m, distance %.1f m, centre %.2f %.2f %.2f, %u part(s)",
                         mode->choice == 0 ? "Fixed" : mode->choice == 1 ? "Follows head" : "Hidden", p.width, p.distance,
                         p.origin.position.x, p.origin.position.y, p.origin.position.z, p.partCount);
                say(line);
            }
        } catch (...) {
        }
    }
    void recenterHud() { hudRecenter_ = true; }

    // Item 5, per element (2026-11-11): momotori's HUD picture holds the game's HUD in fixed places (include/evr/hud_fade.hpp,
    // measured on 1920 x 1080): health, mana and buffs 0..560 x 0..210, compass 660..1260 x 0..84, quest and pinned recipes
    // 1300..1920 x 0..280, action bar with the held item's hints 420..1500 x 880..1080. When an element has its own size or
    // place, the plate is cut into those four (each moved and sized on its own) and the pieces between them (where they
    // were): bands at the elements' top and bottom edges, the gaps in each band. 11 quads at most (momotori's limit is 12).
    struct HudElem { double size = 1, x = 0, y = 0; bool lock = false; };
    void splitHud(evr::UiQuadPlacement& p, float rx, float ry, float rz, float ux, float uy, float uz) {
        bool own = false;
        for (size_t i = 1; i < hudElems_.size(); ++i)
            if (hudElems_[i].size != 1 || hudElems_[i].x != 0 || hudElems_[i].y != 0) own = true;
        if (!own || p.partCount) return;
        const float W = float(uiWidth_), H = float(uiHeight_), sx = W / 1920.f, sy = H / 1080.f;
        struct R { int32_t x0, y0, x1, y1; };
        const R elems[4] = {{0, 0, 560, 210}, {660, 0, 1260, 84}, {1300, 0, 1920, 280}, {420, 880, 1500, 1080}};
        R scaled[4];
        for (int i = 0; i < 4; ++i)
            scaled[i] = {int32_t(elems[i].x0 * sx), int32_t(elems[i].y0 * sy), int32_t(elems[i].x1 * sx), int32_t(elems[i].y1 * sy)};
        const float plateW = p.width, plateH = p.width * H / W;
        const auto& q = p.origin.orientation;
        // the origin's backward axis (OpenXR: forward is -z)
        const float bx = 2 * (q.x * q.z + q.w * q.y), by = 2 * (q.y * q.z - q.w * q.x), bz = 1 - 2 * (q.x * q.x + q.y * q.y);
        // a part of the picture at its place on the plate, moved by (ex, ey) metres and scaled by s around its centre
        auto add = [&](const R& r, double s, double ex, double ey) {
            if (r.x1 <= r.x0 || r.y1 <= r.y0 || p.partCount >= p.parts.size()) return;
            const float lx = ((r.x0 + r.x1) * .5f / W - .5f) * plateW + float(ex);
            const float ly = (.5f - (r.y0 + r.y1) * .5f / H) * plateH + float(ey);
            const float lz = p.distance;   // along the backward axis negated: in front
            auto& part = p.parts[p.partCount++];
            part.x = r.x0; part.y = r.y0; part.pixelsX = r.x1 - r.x0; part.pixelsY = r.y1 - r.y0;
            part.localSpace = true;
            part.pose.orientation = q;
            part.pose.position = {p.origin.position.x + rx * lx + ux * ly - bx * lz, p.origin.position.y + ry * lx + uy * ly - by * lz,
                                  p.origin.position.z + rz * lx + uz * ly - bz * lz};
            part.width = float((r.x1 - r.x0) / W * plateW * s);
            part.height = float((r.y1 - r.y0) / H * plateH * s);
        };
        for (int i = 0; i < 4; ++i) add(scaled[i], hudElems_[size_t(i) + 1].size, hudElems_[size_t(i) + 1].x, hudElems_[size_t(i) + 1].y);
        // the rest, in bands between the elements' top and bottom edges
        std::vector<int32_t> ys{0, int32_t(H)};
        for (const auto& r : scaled) { ys.push_back(r.y0); ys.push_back(r.y1); }
        std::sort(ys.begin(), ys.end());
        ys.erase(std::unique(ys.begin(), ys.end()), ys.end());
        for (size_t k = 0; k + 1 < ys.size(); ++k) {
            const int32_t y0 = ys[k], y1 = ys[k + 1];
            std::vector<std::pair<int32_t, int32_t>> covered;
            for (const auto& r : scaled) if (r.y0 < y1 && y0 < r.y1) covered.push_back({r.x0, r.x1});
            std::sort(covered.begin(), covered.end());
            int32_t xAt = 0;
            for (const auto& c : covered) { add({xAt, y0, c.first, y1}, 1, 0, 0); xAt = std::max(xAt, c.second); }
            add({xAt, y0, int32_t(W), y1}, 1, 0, 0);
        }
    }

    void note(const char* text) { say(text); }

    // Steady (R2): the menu drawn into one eye's image, right after momotori's eye copy (layer/native_xr.hpp, beside his aim
    // mark and spell panel), with his EyePanel and the eye's own pose and field of view: the plane where the quad would stand,
    // seen through this eye. Returns the new `drawn` (the image is in attachment layout once something was drawn).
    // His UI (HUD, plates) at the place in his frame where it is still his to read: a copy for the next frames' eyes.
    template <class Client>
    void noteUi(Client& xr, uint32_t uiIndex, const evr::UiQuadPlacement& placement) noexcept {
        try {
            if (xr.uiSwapchain().width && xr.uiSwapchain().height) { uiWidth_ = xr.uiSwapchain().width; uiHeight_ = xr.uiSwapchain().height; }
            if (steadyHudFailed_ || !picture::steady()) { steadyHud_.notReady(); return; }
            const auto& target = xr.uiSwapchain();
            if (uiIndex >= target.images.size()) { steadyHud_.notReady(); return; }
            steadyHud_.noteUi(xr.vk, xr.queueLock, target.images[uiIndex].image, target.width, target.height, xr.uiSwapchainFormat(), placement);
            if (steadyHud_.copies() == 1) say("Steady: momotori's UI copied for the eyes (" + std::to_string(target.width) + " x " + std::to_string(target.height) + ")");
        } catch (const std::exception& e) {
            steadyHudFailed_ = true;
            steadyHud_.notReady();
            say(std::string("Steady failed for momotori's UI, it stays panels: ") + e.what());
        } catch (...) {
            steadyHudFailed_ = true;
            steadyHud_.notReady();
        }
    }
    bool steadyDraw(VkCommandBuffer cmd, const evr::TransferImage& dst, const std::array<XrView, 2>& views, size_t eye, evr::Vulkan& vk, VkFormat format, bool drawn) noexcept {
        if (eye > 1) return drawn;
        const XrView& view = views[eye];
        // Steady with the mod menu open: the HUD would show through the menu's text, so it is left out until the menu closes, as
        // in Panel (append). Not on the HUD tab: there you see what you are moving.
        if (!steadyHudFailed_ && picture::steady() && !menuHidesHud_.load()) {
            try {
                const unsigned n = steadyHud_.draw(cmd, dst, views, eye, format, drawn);
                if (n && (++steadyHudDraws_ <= 2 || steadyHudDraws_ % 3600 == 0))
                    say("Steady: momotori's UI in an eye image, " + std::to_string(n) + " quad(s) (draws " + std::to_string(steadyHudDraws_) + ")");
            } catch (const std::exception& e) {
                steadyHudFailed_ = true;
                steadyHud_.notReady();
                say(std::string("Steady failed for momotori's UI, it stays panels: ") + e.what());
            }
        }
        try {
            if (steadyFailed_ || disabled_ || !picture::steady()) return drawn;
            std::vector<uint8_t> straight;
            XrPosef pose;
            float width;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                if (!visible_ || steadyPixels_.empty()) return drawn;
                pose = pose_;
                width = width_;
                if (steadySerial_ != steadyUploaded_) {
                    straight = steadyPixels_;
                    steadyUploaded_ = steadySerial_;
                }
            }
            if (!steadyPanel_) {
                steadyPanel_ = std::make_unique<evr::EyePanel>(vk, format);
                say("Steady: menu drawn into the eye images (format " + std::to_string(int(format)) + ")");
            }
            if (!straight.empty()) {   // premultiplied (Painter) to straight alpha (EyePanel)
                for (size_t i = 0; i + 3 < straight.size(); i += 4) {
                    const unsigned a = straight[i + 3];
                    if (a == 0 || a == 255) continue;
                    for (int c = 0; c < 3; ++c) straight[i + c] = uint8_t(std::min(255u, (straight[i + c] * 255u + a / 2) / a));
                }
                steadyPanel_->setPicture(straight, kWidth, kHeight);
            }
            if (!steadyPanel_->hasPicture()) return drawn;
            // the quad's plane: its centre, right and up from the pose; the picture's (0, 0) is its top left corner
            const auto& q = pose.orientation;
            const evr::Vec3 right{1 - 2 * (q.y * q.y + q.z * q.z), 2 * (q.x * q.y + q.w * q.z), 2 * (q.x * q.z - q.w * q.y)};
            const evr::Vec3 up{2 * (q.x * q.y - q.w * q.z), 1 - 2 * (q.x * q.x + q.z * q.z), 2 * (q.y * q.z + q.w * q.x)};
            const float h = width * float(kHeight) / float(kWidth);
            evr::aim::PanelQuad quad;
            quad.valid = true;
            quad.origin = {pose.position.x - right.x * width / 2 + up.x * h / 2, pose.position.y - right.y * width / 2 + up.y * h / 2,
                           pose.position.z - right.z * width / 2 + up.z * h / 2};
            quad.u = {right.x * width, right.y * width, right.z * width};
            quad.v = {-up.x * h, -up.y * h, -up.z * h};
            evr::EyePanelParams params;
            std::array<float, 4> box{};
            if (!evr::aim::panelInEye(quad, view.pose, view.fov.angleLeft, view.fov.angleRight, view.fov.angleUp, view.fov.angleDown,
                                      dst.width, dst.height, params.h, box)) return drawn;
            params.x0 = std::max(0.f, box[0]); params.y0 = std::max(0.f, box[1]);
            params.x1 = std::min(float(dst.width), box[2]); params.y1 = std::min(float(dst.height), box[3]);
            if (!(params.x1 > params.x0) || !(params.y1 > params.y0)) return drawn;
            params.strength = 1;
            steadyPanel_->record(cmd, dst, params, drawn);
            if (++steadyFrames_ <= 2 || steadyFrames_ % 1800 == 0) {
                char line[200];
                std::snprintf(line, sizeof line, "Steady: menu in an eye image, box %.0f %.0f %.0f %.0f of %u x %u (draws %llu)",
                              params.x0, params.y0, params.x1, params.y1, dst.width, dst.height, (unsigned long long)steadyFrames_);
                say(line);
            }
            return true;
        } catch (const std::exception& e) {
            steadyFailed_ = true;
            say(std::string("Steady failed, the menu stays a panel: ") + e.what());
            picture::setting = picture::Panel;
            return drawn;
        } catch (...) {
            steadyFailed_ = true;
            picture::setting = picture::Panel;
            return drawn;
        }
    }

private:
    static XrPosef levelPose(const XrPosef& head) {
        const auto& q = head.orientation;
        float fx = -2 * (q.x * q.z + q.w * q.y), fz = -(1 - 2 * (q.x * q.x + q.y * q.y));
        const float len = std::sqrt(fx * fx + fz * fz);
        XrPosef out{{0, 0, 0, 1}, head.position};
        if (len < 1e-4f) return out;
        const float yaw = std::atan2(-fx / len, -fz / len);
        out.orientation = {0, std::sin(yaw / 2), 0, std::cos(yaw / 2)};
        return out;
    }
    void fail(const char* why) noexcept {
        try {
            say(std::string("menu failed and is off for this start: ") + why);
        } catch (...) {
        }
        disabled_ = true;
        visible_ = false;
        menuHidesHud_ = false;
        blockPad = false;
        blockKeys = false;
    }

    void say(const std::string& text) {
        if (!file_) {
            wchar_t exe[MAX_PATH * 2]{};
            const DWORD n = GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
            if (n && n < std::size(exe)) {
                std::wstring p(exe);
                p = p.substr(0, p.find_last_of(L"\\/")) + L"\\EnshroudedVR\\logs\\mod_menu.log";
                file_ = _wfsopen(p.c_str(), L"w", _SH_DENYNO);
            }
        }
        if (!file_) return;
        SYSTEMTIME t;
        GetLocalTime(&t);
        std::fprintf(file_, "%02d:%02d:%02d  %s\n", t.wHour, t.wMinute, t.wSecond, text.c_str());
        std::fflush(file_);
    }

    void first() {
        started_ = true;
        char v[8]{};
        if (GetEnvironmentVariableA("EVR_FORK_MENU", v, sizeof v) == 1 && v[0] == '0') {
            disabled_ = true;
            return;
        }
        menu_.tabs = allTabs();
        wchar_t ini[MAX_PATH * 2]{};
        const DWORD n = GetEnvironmentVariableW(L"EVR_SETTINGS_INI", ini, DWORD(std::size(ini)));
        if (n && n < std::size(ini)) iniPath_ = ini;
        loadSettings();
        installHooks();
        say("menu ready: hold both sticks 0.5 s or press Insert; settings " + std::string(iniPath_.empty() ? "not saved (no EVR_SETTINGS_INI)" : "in EnshroudedVR.ini"));
    }

    void installHooks() {
        const auto status = MH_Initialize();
        if (status != MH_OK && status != MH_ERROR_ALREADY_INITIALIZED) throw std::runtime_error("MinHook init");
        HMODULE x = LoadLibraryW(L"xinput1_4.dll");
        if (x) {
            auto get = GetProcAddress(x, "XInputGetState");
            auto ex = GetProcAddress(x, MAKEINTRESOURCEA(100));
            if (get && MH_CreateHook(reinterpret_cast<void*>(get), reinterpret_cast<void*>(&hookState), reinterpret_cast<void**>(&origState)) == MH_OK)
                MH_EnableHook(reinterpret_cast<void*>(get));
            if (ex && MH_CreateHook(reinterpret_cast<void*>(ex), reinterpret_cast<void*>(&hookStateEx), reinterpret_cast<void**>(&origStateEx)) == MH_OK)
                MH_EnableHook(reinterpret_cast<void*>(ex));
            if (!origState && get) origState = reinterpret_cast<XInputStateFn>(get);   // read the pad even without the hook
            auto caps = GetProcAddress(x, "XInputGetCapabilities");
            if (caps && MH_CreateHook(reinterpret_cast<void*>(caps), reinterpret_cast<void*>(&hookCaps), reinterpret_cast<void**>(&origCaps)) == MH_OK)
                MH_EnableHook(reinterpret_cast<void*>(caps));
        }
        HMODULE user = GetModuleHandleW(L"user32.dll");
        auto raw = user ? GetProcAddress(user, "GetRawInputData") : nullptr;
        if (raw && MH_CreateHook(reinterpret_cast<void*>(raw), reinterpret_cast<void*>(&hookRaw), reinterpret_cast<void**>(&origRaw)) == MH_OK)
            MH_EnableHook(reinterpret_cast<void*>(raw));
        say(std::string("input hooks: XInputGetState ") + (origState ? "yes" : "no") + ", XInputGetStateEx " + (origStateEx ? "yes" : "no") +
            ", GetRawInputData " + (origRaw ? "yes" : "no"));
    }

    // ---- settings ----
    std::string readIni() {
        if (iniPath_.empty()) return {};
        std::ifstream f(iniPath_, std::ios::binary);
        std::stringstream s;
        s << f.rdbuf();
        return s.str();
    }
    void loadSettings() {
        // World scale before 0.1.7 meant the opposite (200% made the world look bigger). A saved value is turned over once,
        // so the look stays the same: old 50% (a miniature) becomes 200%. [Fork] WorldScaleMeaning=2 marks it done.
        {
            const auto before = readIni();
            const auto saved = evr::settings::get(before, "Fork", "WorldScale");
            if (!iniPath_.empty() && evr::settings::get(before, "Fork", "WorldScaleMeaning") != "2") {
                double v = 1;
                try { if (!saved.empty()) v = std::stod(saved); } catch (...) { v = 1; }
                if (v > 0 && std::fabs(v - 1) > 1e-6) {
                    const double turned = std::clamp(1.0 / v, 0.25, 4.0);
                    char t[32];
                    std::snprintf(t, sizeof t, "%.4g", turned);
                    saveKey("Fork", "WorldScale", t);
                    say("world scale: the saved " + saved + " turned over to " + t + " (0.1.7 meaning: higher = you bigger, world smaller); the look stays the same");
                }
                saveKey("Fork", "WorldScaleMeaning", "2");
            }
        }
        const auto ini = readIni();
        for (auto& t : menu_.tabs)
            for (auto& r : t.rows)
                if (!r.section.empty()) loadText(r, evr::settings::get(ini, r.section, r.key));
        rebuiltGaps_ = rebuiltGapsFrom(evr::settings::get(ini, "Fork", "RebuiltGaps"));
        light_.set("eye_watch", evr::settings::get(ini, "Fork", "EyeWatch"));
        loadHudElems(ini);
        applyLive();
    }
    static const char* hudSuffix(size_t i) { static const char* s[] = {"", "Vitals", "Compass", "Quest", "Bar"}; return s[i < 5 ? i : 0]; }
    void loadHudElems(const std::string& ini) {
        for (size_t i = 0; i < hudElems_.size(); ++i) {
            auto num = [&](const char* what, double def) {
                const auto v = evr::settings::get(ini, "Fork", std::string("Hud") + hudSuffix(i) + what);
                try { return v.empty() ? def : std::stod(v); } catch (...) { return def; }
            };
            hudElems_[i] = {num("Size", 1.0), num("X", 0.0), num("Y", 0.0), num("Lock", 0.0) != 0};
        }
    }
    // the Size / Horizontal / Vertical rows edit the element chosen in "Adjust": their keys and values follow it
    void pointHudRows() {
        const Row* e = menu_.find("hud_element");
        const size_t i = e ? size_t(e->choice) : 0;
        const char* what[3] = {"Size", "X", "Y"};
        const char* ids[3] = {"hud_size", "hud_x", "hud_y"};
        for (int k = 0; k < 3; ++k)
            if (Row* r = menu_.find(ids[k])) {
                r->key = std::string("Hud") + hudSuffix(i) + what[k];
                r->number = k == 0 ? hudElems_[i].size : k == 1 ? hudElems_[i].x : hudElems_[i].y;
                r->blocked = hudElems_[i].lock ? "Locked. Set Lock to Off to change it." : "";
            }
        if (Row* l = menu_.find("hud_lock")) l->choice = hudElems_[i].lock ? 1 : 0;
    }
    void save(const Row& r) {
        if (iniPath_.empty() || r.section.empty()) return;
        auto ini = readIni();
        ini = evr::settings::set(ini, r.section, r.key, saveText(r));
        // Stereo: momotori's AlternateEyes alone would be the plain alternate eye; ours is his depth rebuild with history (EyeWarp 2)
        if (r.id == "stereo") {
            const Row* s = menu_.find("stereo");
            // method 3 (own eye first) has no menu row since 0.1.60, and a saved [Fork] AltEyeMethod is not read any more
            ini = evr::settings::set(ini, "Picture", "EyeWarp", s && s->choice == 1 ? "2" : "0");
        }
        const auto temp = iniPath_ + L".menu-new";
        {
            std::ofstream f(temp, std::ios::binary | std::ios::trunc);
            f.write(ini.data(), std::streamsize(ini.size()));
        }
        if (!MoveFileExW(temp.c_str(), iniPath_.c_str(), MOVEFILE_REPLACE_EXISTING)) say("could not save " + r.id);
    }
    // momotori's loader runs the hooks from a numbered copy (EnshroudedVR/run/evr_hooks_<n>.dll, loader.cpp), so find
    // the loaded module that carries our export instead of asking for a name. The newest such module wins.
    static HMODULE hooksModule() {
        HMODULE found = nullptr;
        HMODULE mods[1024];
        DWORD bytes = 0;
        if (!K32EnumProcessModules(GetCurrentProcess(), mods, sizeof mods, &bytes)) return nullptr;
        const DWORD n = std::min<DWORD>(bytes / sizeof(HMODULE), DWORD(std::size(mods)));
        for (DWORD i = 0; i < n; ++i)
            if (GetProcAddress(mods[i], "evrForkRequestRecenter")) found = mods[i];
        return found;
    }
    int volume() { const Row* r = menu_.find("menu_sound"); return r ? r->choice : 2; }
    // Picture (R2): the row's setting, its readout and one log line whenever the outcome changes.
    void refreshPicture() {
        const std::string line = picture::describe();
        if (Row* r = menu_.find("picture"))   // shown under the row's explanation
            r->info = !picture::known.load() ? "" : std::string("Now: ") + (picture::steady() ? "Steady" : "Panel") + (picture::setting.load() == picture::Auto ? ", picked by Auto." : ".");
        if (line != pictureLogged_ && picture::known.load()) {
            pictureLogged_ = line;
            say(line);
        }
    }
    void applyLive() {
        if (const Row* p = menu_.find("picture")) picture::setting = p->choice;
        if (const Row* d = menu_.find("developer"))
            for (size_t i = 0; i < menu_.tabs.size(); ++i)
                if (menu_.tabs[i].name == "Developer") {
                    menu_.tabs[i].hidden = d->choice == 0;
                    if (menu_.tabs[i].hidden && menu_.tab == int(i)) menu_.tab = menu_.row = 0;
                }
        applyMomotori();
        refreshPicture();
        if (const Row* c = menu_.find("controller")) {
            menu_.forcePlaystation = c->choice == 2;
            menu_.forceXbox = c->choice == 1;
            if (c->choice) menu_.playstationNames = c->choice == 2;   // follow the row at once, not at the next button
        }
        if (const Row* s = menu_.find("menu_size")) width_ = float(1.3 * s->number);
        if (const Row* p = menu_.find("pitch")) {
            using Fn = void(*)(int);
            const HMODULE hooks = hooksModule();
            if (const auto set = hooks ? reinterpret_cast<Fn>(GetProcAddress(hooks, "evrForkSetPitchLock")) : nullptr) set(p->choice);
            if (const Row* a = menu_.find("auto_recenter"))
                if (const auto set = hooks ? reinterpret_cast<Fn>(GetProcAddress(hooks, "evrForkSetAutoRecenter")) : nullptr) set(a->choice);
            using Scale = void(*)(double);
            if (const Row* w = menu_.find("world_scale"))
            {   if (const auto set = hooks ? reinterpret_cast<Scale>(GetProcAddress(hooks, "evrForkSetWorldScale")) : nullptr) set(w->number);
                // the eye rebuild's separation now follows the scale the game draws with (hooks: evrForkSetWarpWorldScale, 2026-11-18);
                // here only before the hooks have told it (no world yet)
            }
        }
    }

    // ---- input ----
    Pad readPad() {
        Pad p;
        if (!origState) return p;
        for (DWORD user = 0; user < 4; ++user) {
            XINPUT_STATE s{};
            if (origState(user, &s) != ERROR_SUCCESS) continue;
            p.buttons |= s.Gamepad.wButtons;
            p.lt = std::max(p.lt, s.Gamepad.bLeftTrigger);
            p.rt = std::max(p.rt, s.Gamepad.bRightTrigger);
            if (std::abs(int(s.Gamepad.sThumbLY)) > std::abs(int(p.ly))) p.ly = s.Gamepad.sThumbLY;
            if (std::abs(int(s.Gamepad.sThumbLX)) > std::abs(int(p.lx))) p.lx = s.Gamepad.sThumbLX;
        }
        ds::State d;   // a DS4 or DualSense the game reads over HID (fork_dualsense.hpp)
        if (ds::read(d)) {
            p.buttons |= d.buttons;
            p.lt = std::max(p.lt, d.lt);
            p.rt = std::max(p.rt, d.rt);
            if (std::abs(int(d.ly)) > std::abs(int(p.ly))) p.ly = d.ly;
            if (std::abs(int(d.lx)) > std::abs(int(p.lx))) p.lx = d.lx;
            if (d.buttons || d.lt > 30 || d.rt > 30) p.playstation = true;
        }
        return p;
    }
    static bool gameInFront() {
        const HWND f = GetForegroundWindow();
        DWORD pid = 0;
        if (f) GetWindowThreadProcessId(f, &pid);
        return pid == GetCurrentProcessId();
    }
    Keys readKeys() {
        Keys k;
        if (!gameInFront()) return k;
        auto d = [](int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; };
        k.menu = d(VK_INSERT);
        k.up = d(VK_UP); k.down = d(VK_DOWN); k.left = d(VK_LEFT); k.right = d(VK_RIGHT);
        k.enter = d(VK_RETURN); k.back = d(VK_ESCAPE) || d(VK_BACK);
        k.tabLeft = d(VK_PRIOR) || d('Q'); k.tabRight = d(VK_NEXT) || d('E');
        return k;
    }

    // ---- per game frame ----
    void tick(const XrAccess& xr) {
        if (!started_) first();
        if (disabled_) return;
        const Pad pad = readPad();
        const Keys keys = readKeys();
        const uint64_t now = GetTickCount64();
        // The hooks library arrives with the world, maybe as a new copy each time: hand it the saved values when it does.
        if (::evr::fork::eyeWatch::alarms.exchange(0)) {   // 0.1.62: the eye watch saw the eyes differ (fork_eye_watch.hpp); 0.1.63: at once, not at the 2 s check
            say("eye watch: the eyes differ, Snapshot taken by itself");
            snapshot::startEyeSnap([this](const std::string& t) { say(t); });
        }
        if (now - lastHookCheck_ >= 2000) {
            lastHookCheck_ = now;
            refreshPicture();
            if (developerOn()) labRequest();   // 1.0.0: test requests only with the Developer tab shown
            if (static HMODULE handed = nullptr; hooksModule() != handed) {   // 0.1.69: the after-loading record (fork_after_loading.hpp), for each copy of the hooks library as it comes in
                const HMODULE hk = handed = hooksModule();
                static bool rotated = false;
                if (hk && developerOn()) {   // 1.0.0: no such log for players
                    const auto file = reinterpret_cast<void (*)(const wchar_t*)>(GetProcAddress(hk, "evrForkAfterLoadingFile"));
                    wchar_t exe[MAX_PATH * 2]{};
                    const DWORD n = GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
                    if (file && n && n < std::size(exe)) {
                        std::wstring d(exe);
                        d = d.substr(0, d.find_last_of(L"\\/")) + L"\\EnshroudedVR\\logs\\";
                        if (!rotated) { rotated = true; MoveFileExW((d + L"after_loading.log").c_str(), (d + L"after_loading.old.log").c_str(), MOVEFILE_REPLACE_EXISTING); }
                        file((d + L"after_loading.log").c_str());
                    }
                    ::evr::fork::eyeWatch::loadingNote = reinterpret_cast<void (*)(const char*)>(GetProcAddress(hk, "evrForkAfterLoadingNote"));
                    ::evr::fork::eyeWatch::loadingState = reinterpret_cast<uint64_t (*)()>(GetProcAddress(hk, "evrForkAfterLoadingState"));
                    say("after-loading record: handed to the hooks library");
                } else {
                    ::evr::fork::eyeWatch::loadingNote = nullptr; ::evr::fork::eyeWatch::loadingState = nullptr;
                }
            }
            if (::evr::fork::eyeWatch::heals.exchange(0)) {   // 0.1.62: both eyes for 30 frames while the eyes differ (view_resource_probe.cpp evrForkBothEyesBurst)
                const HMODULE hk = hooksModule();
                const auto burst = hk ? reinterpret_cast<void (*)(int)>(GetProcAddress(hk, "evrForkBothEyesBurst")) : nullptr;
                if (burst) burst(30);
                say(burst ? "eye watch: both eyes drawn for 30 frames" : "eye watch: both eyes not possible (no hooks library)");
            }
            if (Row* s = menu_.find("stereo")) {   // 1.0.0: Rebuilt Stereo only while DLSS runs in the eyes (fork_dlss_state.hpp)
                const bool off = ::evr::fork::dlssState::menuBlocked.load();
                if (off != !s->blocked.empty()) {
                    s->blocked = off ? ::evr::fork::dlssState::kReason : "";
                    say(std::string(off ? "DLSS is not running in the eyes: both eyes drawn, Render Mode greyed out" : "DLSS runs in the eyes again: Render Mode free") +
                        " (the game's Anti-Aliasing: " + antiAliasingInFile() + ")");
                }
            }
            if (Row* e = menu_.find("resolution"))   // the eye size as it runs now, under the row's explanation
                if (const uint32_t w = startup::eyeW.load())
                    e->info = "Now: " + std::to_string(w) + " x " + std::to_string(startup::eyeH.load()) + " per eye (" +
                              std::to_string(int(startup::eyeScale.load() * 100 + 0.5f)) + "%). The headset asks for " +
                              std::to_string(startup::eyeAskW.load()) + " x " + std::to_string(startup::eyeAskH.load()) + ".";
            const HMODULE h = hooksModule();
            if (h && h != hooks_) {
                hooks_ = h;
                applyLive();
                say("hooks library found, saved values handed over (world scale, pitch, automatic recenter)");
            }
        }
        bool warned = false;
        const Outcome o = menu_.update(pad, keys, now);
        if (menu_.open && (o.event == Event::Opened || now - lastWarnCheck_ >= 2000)) {
            lastWarnCheck_ = now;
            warned = refreshWarning();
        }
        const bool wasBlocked = blockPad || blockKeys;
        blockPad = menu_.padBlocked();
        ds::blockGame = blockPad.load();
        blockKeys = menu_.keysBlocked();
        if (wasBlocked != (blockPad || blockKeys))
            say(wasBlocked ? "MENU input block off" : "MENU input block on (XInput, PlayStation pad reports, raw keyboard)");
        if (o.sound != Sound::None) play(o.sound, volume());
        bool redraw = o.event != Event::None || warned;
        switch (o.event) {
        case Event::Opened:
            place(xr, "open", true);
            say("menu opened by " + o.opener);
            facingAway(xr);
            {   // momotori's pause panel changes these too (and saves them): take his values, so ours never pushes old ones back
                const auto ini = readIni();
                for (const char* id : {"view_tilt", "pitch"})
                    if (Row* r = menu_.find(id)) loadText(*r, evr::settings::get(ini, r->section, r->key));
            }
            break;
        case Event::Closed:
            say("menu closed by " + o.opener + "; its quad was in " + std::to_string(submitted_) + " frames so far, " +
                std::to_string(uploads_) + " pictures uploaded; game input held back: pad reads " + std::to_string(padBlocked.load()) +
                ", key records " + std::to_string(keysBlocked.load()) + "; PlayStation pad: game handles " + std::to_string(ds::gameHandles.load()) +
                ", game reads " + std::to_string(ds::gameReads.load()) + ", blanked " + std::to_string(ds::gameBlanked.load()) +
                ", handed to the game as port 0 " + std::to_string(dsToGame.load()) + " times");
            break;
        case Event::Changed:
            if (Row* r = menu_.find(o.rowId)) {
                if (r->id == "hud_element") pointHudRows();
                if (r->id == "hud_lock") {
                    const Row* e = menu_.find("hud_element");
                    const size_t i = e ? size_t(e->choice) : 0;
                    hudElems_[i].lock = r->choice == 1;
                    saveKey("Fork", std::string("Hud") + hudSuffix(i) + "Lock", r->choice == 1 ? "1" : "0");
                    pointHudRows();
                }
                if (r->id == "hud_size" || r->id == "hud_x" || r->id == "hud_y") {
                    const Row* e = menu_.find("hud_element");
                    auto& h = hudElems_[e ? size_t(e->choice) : 0];
                    (r->id == "hud_size" ? h.size : r->id == "hud_x" ? h.x : h.y) = r->number;
                }
                save(*r);
                applyLive();
                if (o.rowId.rfind("menu_", 0) == 0) place(xr, "placement", false);
                say("set " + r->id + " = " + saveText(*r) + (r->nextLaunch ? " (next start)" : ""));
            }
            break;
        case Event::Activated:
            act(o.rowId, xr);
            break;
        case Event::AskConfirm:
            say("asks to confirm " + o.rowId);
            break;
        case Event::Refused:
            say("refused " + o.rowId);
            break;
        default:
            break;
        }
        {
            std::lock_guard<std::mutex> lock(mutex_);
            visible_ = menu_.open;
            menuHidesHud_ = menu_.open && menu_.tab >= 0 && size_t(menu_.tab) < menu_.tabs.size() && menu_.tabs[size_t(menu_.tab)].name != "HUD";
        }
        if (menu_.open && (redraw || !uploadedOnce_ || session_ != xr.session)) upload(xr);
    }

    void act(const std::string& id, const XrAccess& xr) {
        if (id == "recenter") {
            using Fn = void(*)();
            const HMODULE hooks = hooksModule();
            const auto request = hooks ? reinterpret_cast<Fn>(GetProcAddress(hooks, "evrForkRequestRecenter")) : nullptr;
            if (request) request();
            recenterHud();
            place(xr, "recenter", true);
            menu_.note = request ? "Recentered." : "Recentered the menu (the view recenters in a world only).";
            say(std::string("recenter ") + (request ? "requested" : "menu only"));
        } else if (id == "close") {
            const Outcome c = menu_.closeNow("menu row");
            if (c.sound != Sound::None) play(c.sound, volume());
            say("menu closed by its Close row");
        } else if (id == "reset_defaults") {
            resetDefaults(xr);
        } else if (id == "snapshot_now") {
            menu_.closeNow("snapshot");
            say("snapshot: the menu closed, the picture follows");
            snapshot::startEyeSnap([this](const std::string& s) { say(s); });
        } else if (id == "snapshot_series") {
            menu_.closeNow("snapshot");
            say(id + ": the menu closed, pictures follow");
            snapshot::start(true, [this](const std::string& s) { say(s); });
        } else if (id == "vr_standard") {
            for (const auto& [row, value] : standardRows())
                if (Row* r = menu_.find(row); r && loadText(*r, value)) save(*r);
            saveKey("Fork", "DlssPreset", "5");   // E, the fastest DLSS model (no row; the default when the key is missing)
            applyLive();
            menu_.note = applyGameSettings();
            say(id + ": " + menu_.note);
        }
    }
    std::string applyGameSettings();   // fork_menu_game_settings.hpp
    std::string lampShadowsInFile();                   // the same file
    std::string antiAliasingInFile();                  // the same file
    // The strip for the game's Point light shadows on its lowest step: from what the game draws with now, or its settings file.
    // Returns true when the strip changed.
    bool refreshWarning() {
        const HMODULE h = hooksModule();
        const auto tiles = h ? reinterpret_cast<int (*)()>(GetProcAddress(h, "evrForkLampTiles")) : nullptr;
        const int live = tiles ? tiles() : 0;
        const auto file = lampShadowsInFile();
        const LampWarn w = lampWarning(live, file);
        if (menu_.warnTitle == lampWarnTitle(w)) return false;
        menu_.warnTitle = lampWarnTitle(w);
        menu_.warnText = lampWarnText(w);
        say(std::string("point light shadows warning ") + (w == LampWarn::Lowest ? "on" : w == LampWarn::Reenter ? "enter the world again" : "off") + " (tiles " + std::to_string(live) + ", settings file " + (file.empty() ? "not known" : file) + ")");
        return true;
    }

    // Lab (2026-11-13): <start's log folder>/native-xr/fork-set.request holding "row_id=value" lines sets those menu rows as if
    // changed in the menu, without key presses (keys leaked into the game and moved the character in an A/B run).
    bool developerOn() {
        const Row* d = menu_.find("developer");
        return d && d->choice == 1;
    }
    void labRequest() {
        const std::wstring dir = snapshot::newestStartFolder();
        if (dir.empty()) return;
        const std::wstring path = dir + L"\\fork-set.request";
        std::ifstream in(path);
        if (!in) return;
        std::string line;
        std::vector<std::string> lines;
        while (std::getline(in, line)) lines.push_back(line);
        in.close();
        DeleteFileW(path.c_str());
        for (const auto& l : lines) {
            const auto eq = l.find('=');
            if (eq == std::string::npos) continue;
            if (l.substr(0, eq) == "eyesnap") {   // 2026-11-30 lab: the menu's Snapshot (both eyes of one frame) without key presses
                snapshot::startEyeSnap([this](const std::string& s) { say(s); });
                say("lab request: eyesnap");
                continue;
            }
            if (l.substr(0, eq) == "eye_watch_force") {   // 0.1.62 lab: tests the eye watch alarm without the fault
                ::evr::fork::eyeWatch::forceDiffer = std::atoi(l.substr(eq + 1).c_str()) != 0;
                say("lab request: " + l);
                continue;
            }
            if (l.substr(0, eq) == "hitch" || l.substr(0, eq) == "hitch_loading" || l.substr(0, eq) == "load_hold" || l.substr(0, eq) == "load_end" || l.substr(0, eq) == "teleport_reset" || l.substr(0, eq) == "eye_repeat" || l.substr(0, eq) == "burst_delay" || l.substr(0, eq) == "gi_share" || l.substr(0, eq) == "gi_trace") {   // 0.1.70 lab: the loading stretch held (fork_lab_hitch.hpp)   // 0.1.64 lab: a late frame on request (fork_lab_hitch.hpp)
                const HMODULE h = hooksModule();
                const auto set = h ? reinterpret_cast<void (*)(int)>(GetProcAddress(h, l.substr(0, eq) == "hitch" ? "evrForkLabHitch" : l.substr(0, eq) == "load_hold" ? "evrForkLabLoadHold" : l.substr(0, eq) == "load_end" ? "evrForkLabLoadEnd" : l.substr(0, eq) == "teleport_reset" ? "evrForkSetTeleportReset" : l.substr(0, eq) == "eye_repeat" ? "evrForkSetEyeRepeat" : l.substr(0, eq) == "gi_share" ? "evrForkSetGiShare" : l.substr(0, eq) == "gi_trace" ? "evrForkSetGiTrace" : l.substr(0, eq) == "burst_delay" ? "evrForkSetBurstDelay" : "evrForkLabHitchLoading")) : nullptr;
                if (set) set(std::atoi(l.substr(eq + 1).c_str()));
                say(std::string(set ? "lab request: " : "lab request refused: ") + l);
                continue;
            }
            if (l.substr(0, eq) == "light_trace") {   // 0.1.63 lab: the small-light tables frame by frame (fork_light_trace.hpp)
                ::evr::fork::eyeWatch::tableRecord = std::atoi(l.substr(eq + 1).c_str()) != 0;
                say("lab request: " + l);
                continue;
            }
            if (l.substr(0, eq) == "eye_watch_fast") {   // 0.1.70 lab: a Snapshot at the first strong difference (fork_eye_watch.hpp)
                ::evr::fork::eyeWatch::fastAlarm = std::atoi(l.substr(eq + 1).c_str()) != 0;
                say("lab request: " + l);
                continue;
            }
            if (l.substr(0, eq) == "eye_watch_log") {   // 0.1.62 lab: every check of the eye watch in the log (fork_eye_watch.hpp)
                ::evr::fork::eyeWatch::logAll = std::atoi(l.substr(eq + 1).c_str()) != 0;
                say("lab request: " + l);
                continue;
            }
            if (l.substr(0, eq) == "head_sway") {   // 0.1.62 lab: a moving head for a still test headset (fork_head_sway.hpp)
                const int v = std::atoi(l.substr(eq + 1).c_str());
                ::evr::fork::headSway::degrees = v < 0 ? 0 : v > 45 ? 45 : v;
                say("lab request: " + l);
                continue;
            }
            if (l.substr(0, eq) == "lamp_log") {   // 0.1.67 lab: the next N lamp shadow updates to lamp-update-log.bin (fork_blackbox.hpp)
                const HMODULE h = hooksModule();
                const auto log = h ? reinterpret_cast<void (*)(const wchar_t*, int)>(GetProcAddress(h, "evrForkLampLog")) : nullptr;
                if (log) log((dir + L"\\lamp-update-log.bin").c_str(), std::atoi(l.substr(eq + 1).c_str()));
                say(std::string(log ? "lab request: " : "lab request refused: ") + l);
                continue;
            }
            if (light_.set(l.substr(0, eq), l.substr(eq + 1))) {   // 0.1.78: the lighting switches without rows, for this start only
                say("lab request: " + l);
                continue;
            }
            if (l.substr(0, eq) == "burst" || l.substr(0, eq) == "lamp_grid" || l.substr(0, eq) == "lamp_static" || l.substr(0, eq) == "lamp_rays" || l.substr(0, eq) == "lamp_bits" || l.substr(0, eq) == "light_parts" || l.substr(0, eq) == "post_share" || l.substr(0, eq) == "one_bounce") {   // 2026-12-24 lab: hooks switches without a menu row (view_resource_probe.cpp forkRefreshEye, evrForkBothEyesBurst)
                const HMODULE h = hooksModule();
                const auto set = h ? reinterpret_cast<void (*)(int)>(GetProcAddress(h, l.substr(0, eq) == "burst" ? "evrForkBothEyesBurst" : l.substr(0, eq) == "lamp_grid" ? "evrForkSetLampGrid" : l.substr(0, eq) == "lamp_static" ? "evrForkSetLampStatic" : l.substr(0, eq) == "lamp_rays" ? "evrForkSetLampRays" : l.substr(0, eq) == "lamp_bits" ? "evrForkSetLampBits" : l.substr(0, eq) == "light_parts" ? "evrForkSetLightParts" : l.substr(0, eq) == "post_share" ? "evrForkSetPostShare" : l.substr(0, eq) == "one_bounce" ? "evrForkSetOneBounce" : l.substr(0, eq) == "lamp_fix" ? "evrForkSetLampFix" : "evrForkSetRefreshEye")) : nullptr;
                if (set) set(std::atoi(l.substr(eq + 1).c_str()));
                say(std::string(set ? "lab request: " : "lab request refused: ") + l);
                continue;
            }
            if (l.substr(0, eq) == "rebuilt_gaps" || l.substr(0, eq) == "motion_fix") {   // 0.1.60: no menu rows any more; not saved
                const int v = std::atoi(l.substr(eq + 1).c_str());
                if (l.substr(0, eq) == "rebuilt_gaps") {
                    rebuiltGaps_ = v;
                    setRebuiltGaps(v);
                } else if (const HMODULE h = hooksModule())
                    if (const auto set = reinterpret_cast<void (*)(int)>(GetProcAddress(h, "evrForkSetMotionFix"))) set(v);
                say("lab request: " + l);
                continue;
            }
            Row* r = menu_.find(l.substr(0, eq));
            if (!r || !loadText(*r, l.substr(eq + 1))) { say("lab request refused: " + l); continue; }
            save(*r);
            say("lab request: " + l);
        }
        applyLive();
    }
    // 0.1.7: Stereo during play, and momotori's own VR settings.
    void applyMomotori() {
        const HMODULE hooks = hooksModule();
        if (const Row* s = menu_.find("stereo")) {
            using Set = int (*)(int);
            const auto set = hooks ? reinterpret_cast<Set>(GetProcAddress(hooks, "evrForkSetAlternateEyes")) : nullptr;
            const int r = set ? set(s->choice) : -2;
            if (r != stereoLive_ || s->choice != stereoChoice_) {
                stereoLive_ = r;
                stereoChoice_ = s->choice;
                if (r == 0) say(std::string("Stereo now ") + (s->choice ? "Rebuilt Stereo" : "Native") + " (during play)");
                else if (r == -1) say("Stereo: this world started without the eye-skip policy; it applies at the next start");
            }
            if (Row* row = menu_.find("stereo")) row->nextLaunch = r == -1;
        }
        if (const Row* r = menu_.find("reticle")) ::evr::fork::reticle::mode = std::atoi(saveText(*r).c_str());   // 2026-11-18: live (fork_reticle.hpp)
        if (const Row* a = menu_.find("hud_autofade")) {   // 2026-11-16: live, the layer's fade (fork_hud_prompt.hpp)
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&snapshot::busy), &self);
            using Fade = void (*)(int);
            if (const auto set = self ? reinterpret_cast<Fade>(GetProcAddress(self, "evrForkSetHudFade")) : nullptr) set(a->choice);
        }
        setRebuiltGaps(rebuiltGaps_);
        // The lighting switches: fixed values since 0.1.78 (fork_menu.hpp LightValues), changed only by a lab request.
        ::evr::fork::eyeWatch::enabled = light_.eyeWatch != 0;
        ::evr::fork::eyeWatch::heal = light_.eyeWatch == 2;
        if (hooks) {
            const auto give = [&](const char* name, int v) {
                const auto set = reinterpret_cast<void (*)(int)>(GetProcAddress(hooks, name));
                if (set) set(v);
                return set != nullptr;
            };
            give("evrForkSetLightTest", light_.lightTestBits());
            give("evrForkSetLampFix", light_.lampFix);
            give("evrForkSetRefreshEye", light_.refreshEye);
            if (give("evrForkSetFixedEye", light_.rebuiltEyes)) ::evr::forkDrawnOnly.store(light_.rebuiltEyes ? 1 : 0);
            give("evrForkSetJumpRefresh", light_.afterJump);
        }
        // his pause-menu rows: view tilt and third / first person (pad styles only)
        if (hooks) {
            using Set = void (*)(int);
            if (const Row* t = menu_.find("view_tilt"))
                if (const auto set = reinterpret_cast<Set>(GetProcAddress(hooks, "evrForkSetTilt"))) set(int(t->number));
            if (const auto set = reinterpret_cast<Set>(GetProcAddress(hooks, "evrForkSetThirdPerson"))) set(1);   // 1.0.0: third person only
        }
        // The motion-controller rows act only in [Mode] Style=Motion; in the pad styles they are greyed out with the reason.
        const bool motion = evr::settings::get(readIni(), "Mode", "Style") == "Motion";
        for (const char* id : {"real_crouch", "crouch_drop", "swing_speed", "arm_swim", "hit_stop", "snap_turn", "snap_angle"})
            if (Row* r = menu_.find(id)) r->blocked = motion ? "" : "For motion controllers (Style=Motion in EnshroudedVR.ini). This game plays with a pad.";
        for (const char* id : {"view_tilt"})
            if (Row* r = menu_.find(id)) r->blocked = motion ? "For pad play (Style PadThird); with motion controllers it does not apply." : "";
        if (motion && hooks) {
            using Body = void (*)(int, int, int, int, int, int, int);
            const auto body = reinterpret_cast<Body>(GetProcAddress(hooks, "evrForkSetBody"));
            auto c = [&](const char* id, int d) { const Row* r = menu_.find(id); return r ? r->choice : d; };
            auto n = [&](const char* id, double d) { const Row* r = menu_.find(id); return int(r ? r->number : d); };
            if (body) body(c("real_crouch", 1), n("crouch_drop", 30), n("swing_speed", 100), c("arm_swim", 1), c("hit_stop", 1), c("snap_turn", 0), n("snap_angle", 30));
        }
    }

    // How Rebuilt Stereo fills the band neither eye saw (fork_warp_scale.hpp forkSplatExtra). No menu row since 0.1.60.
    static void setRebuiltGaps(int flags) {
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&snapshot::busy), &self);
        if (const auto set = self ? reinterpret_cast<void (*)(int)>(GetProcAddress(self, "evrForkSetSplatExtra")) : nullptr) set(flags);
    }

    // One ini key outside a row (the HUD parts' Lock and places).
    void saveKey(const std::string& section, const std::string& key, const std::string& value) {
        if (iniPath_.empty()) return;
        auto ini = evr::settings::set(readIni(), section, key, value);
        const auto temp = iniPath_ + L".menu-new";
        { std::ofstream f(temp, std::ios::binary | std::ios::trunc); f.write(ini.data(), std::streamsize(ini.size())); }
        if (!MoveFileExW(temp.c_str(), iniPath_.c_str(), MOVEFILE_REPLACE_EXISTING)) say("could not save " + key);
    }
    // Reset to defaults: every saved row of this menu and every HUD part back to its default; the game's settings stay.
    void resetDefaults(const XrAccess& xr) {
        const auto fresh = allTabs();
        int n = 0;
        for (auto& t : menu_.tabs)
            for (auto& r : t.rows) {
                if (r.section.empty() || r.kind == Kind::Action || r.kind == Kind::Info) continue;
                for (const auto& ft : fresh)
                    for (const auto& fr : ft.rows)
                        if (fr.id == r.id) { r.choice = fr.choice; r.number = fr.number; save(r); ++n; }
            }
        for (size_t i = 0; i < hudElems_.size(); ++i) {
            hudElems_[i] = HudElem{};
            for (const char* what : {"Size", "X", "Y"}) saveKey("Fork", std::string("Hud") + hudSuffix(i) + what, std::string(what) == "Size" ? "1" : "0");
            saveKey("Fork", std::string("Hud") + hudSuffix(i) + "Lock", "0");
        }
        if (Row* e = menu_.find("hud_element")) e->choice = 0;
        pointHudRows();
        applyLive();
        place(xr, "placement (defaults)", false);
        recenterHud();
        menu_.note = "Done. " + std::to_string(n) + " settings and the HUD parts back to their defaults.";
        say("reset to defaults: " + std::to_string(n) + " rows and " + std::to_string(hudElems_.size()) + " HUD parts");
    }
    // Opening the menu while facing well away from the fixed HUD (over 60 degrees) recenters the HUD too. The menu itself always opens in front of the head.
    void facingAway(const XrAccess& xr) {
        const Row* mode = menu_.find("hud_mode");
        if (!mode || mode->choice != 0 || !hudPlaced_) return;
        if ((xr.head.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) == 0) return;
        auto yawOf = [](const XrQuaternionf& q) { return std::atan2(-2 * (q.x * q.z + q.w * q.y), -(1 - 2 * (q.x * q.x + q.y * q.y))); };
        float d = yawOf(xr.head.pose.orientation) - yawOf(hudOrigin_.orientation);
        while (d > 3.14159265f) d -= 6.2831853f;
        while (d < -3.14159265f) d += 6.2831853f;
        if (std::fabs(d) <= 1.0472f) return;
        recenterHud();
        say("menu opened facing " + std::to_string(int(std::fabs(d) * 57.2958f)) + " degrees away from the HUD: HUD recentered");
    }

    // Where the menu opens: ahead of the head's heading (level, yaw only), distance, height and side from Mod Menu.
    // fresh: from the head as it is now (opening, recenter). Otherwise from the head it was last placed by, so changing a
    // placement row moves the menu by that row only, wherever the player looks.
    void place(const XrAccess& xr, const char* cause, bool fresh) {
        if (fresh || !placeHeadKnown_) {
            if ((xr.head.locationFlags & (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)) !=
                (XR_SPACE_LOCATION_POSITION_VALID_BIT | XR_SPACE_LOCATION_ORIENTATION_VALID_BIT)) return;
            placeHead_ = xr.head.pose;
            placeHeadKnown_ = true;
        }
        const auto& q = placeHead_.orientation;
        // forward = q * (0,0,-1); keep the yaw only
        float fx = -2 * (q.x * q.z + q.w * q.y), fz = -(1 - 2 * (q.x * q.x + q.y * q.y));
        const float len = std::sqrt(fx * fx + fz * fz);
        if (len < 1e-4f) return;
        fx /= len; fz /= len;
        const Row* d = menu_.find("menu_distance");
        const Row* h = menu_.find("menu_y");
        const Row* s = menu_.find("menu_x");
        const float dist = d ? float(d->number) : 1.6f, up = h ? float(h->number) : -0.15f, side = s ? float(s->number) : 0;
        const float rx = -fz, rz = fx;   // right of the heading
        std::lock_guard<std::mutex> lock(mutex_);
        pose_.position = {placeHead_.position.x + fx * dist + rx * side, placeHead_.position.y + up, placeHead_.position.z + fz * dist + rz * side};
        const float yaw = std::atan2(-fx, -fz);   // facing back to the head
        pose_.orientation = {0, std::sin(yaw / 2), 0, std::cos(yaw / 2)};
        char line[128];
        snprintf(line, sizeof line, "MENU placed: %s, at %.2f %.2f %.2f", cause, pose_.position.x, pose_.position.y, pose_.position.z);
        say(line);
    }

    // ---- the picture into the swapchain ----
    void upload(const XrAccess& xr) {
        if (!xr.vk || !xr.queueLock || !xr.session || !xr.createSwapchain) return;
        if (!painter_) painter_ = std::make_unique<Painter>();
        const auto pixels = painter_->draw(menu_, std::string("v") + evr::fork::kVersion, "Insert");
        {
            std::lock_guard<std::mutex> lock(mutex_);
            steadyPixels_ = pixels;
            ++steadySerial_;
        }
        if (session_ != xr.session || !swapchain_) create(xr);
        auto& v = *xr.vk;
        std::memcpy(mapped_, pixels.data(), pixels.size());
        uint32_t index = 0;
        XrSwapchainImageAcquireInfo ai{XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO};
        if (XR_FAILED(xr.acquireImage(swapchain_, &ai, &index))) throw std::runtime_error("menu acquire");
        XrSwapchainImageWaitInfo wi{XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO};
        wi.timeout = 100000000;
        if (XR_FAILED(xr.waitImage(swapchain_, &wi))) throw std::runtime_error("menu wait");
        {
            std::lock_guard<std::recursive_mutex> q(*xr.queueLock);
            vkCheck(v.vkWaitForFences(v.device, 1, &fence_, VK_TRUE, 2000000000ull), "menu previous copy");
            v.vkResetFences(v.device, 1, &fence_);
            v.vkResetCommandBuffer(cmd_, 0);
            VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
            vkCheck(v.vkBeginCommandBuffer(cmd_, &bi), "menu begin");
            const VkImage image = images_[index].image;
            auto barrier = [&](VkImageLayout from, VkImageLayout to, VkAccessFlags src, VkAccessFlags dst) {
                VkImageMemoryBarrier b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
                b.oldLayout = from; b.newLayout = to; b.srcAccessMask = src; b.dstAccessMask = dst;
                b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
                b.image = image; b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
                v.vkCmdPipelineBarrier(cmd_, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &b);
            };
            barrier(VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT);
            VkBufferImageCopy region{};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            region.imageExtent = {kWidth, kHeight, 1};
            copyBufferToImage_(cmd_, staging_, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
            barrier(VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT,
                    VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
            vkCheck(v.vkEndCommandBuffer(cmd_), "menu end");
            VkSubmitInfo s{VK_STRUCTURE_TYPE_SUBMIT_INFO};
            s.commandBufferCount = 1;
            s.pCommandBuffers = &cmd_;
            vkCheck(v.vkQueueSubmit(v.queue, 1, &s, fence_), "menu submit");
            vkCheck(v.vkWaitForFences(v.device, 1, &fence_, VK_TRUE, 2000000000ull), "menu copy");
        }
        XrSwapchainImageReleaseInfo ri{XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
        if (XR_FAILED(xr.releaseImage(swapchain_, &ri))) throw std::runtime_error("menu release");
        std::lock_guard<std::mutex> lock(mutex_);
        uploadedOnce_ = true;
        ++uploads_;
        if (uploads_ == 1) {
            say("menu picture uploaded (1024 x 800, its own quad in the room)");
            char v[8]{};
            if (GetEnvironmentVariableA("EVR_FORK_MENU_DUMP", v, sizeof v) == 1 && v[0] == '1') dump(pixels);   // lab only
        }
    }

    // Lab only: the picture as uploaded, EnshroudedVR\logs\mod_menu.bmp (the test PC's Headset Window does not show quads).
    void dump(const std::vector<uint8_t>& rgba) {
        wchar_t exe[MAX_PATH * 2]{};
        const DWORD n = GetModuleFileNameW(nullptr, exe, DWORD(std::size(exe)));
        if (!n || n >= std::size(exe)) return;
        std::wstring p(exe);
        p = p.substr(0, p.find_last_of(L"\\/")) + L"\\EnshroudedVR\\logs\\mod_menu.bmp";
        std::ofstream f(p, std::ios::binary);
        uint8_t h[54]{'B', 'M'};
        const uint32_t size = 54 + uint32_t(rgba.size()), off = 54, info = 40, w = kWidth, planes = 1 | (32 << 16), img = uint32_t(rgba.size());
        const int32_t hh = -kHeight;
        std::memcpy(h + 2, &size, 4); std::memcpy(h + 10, &off, 4); std::memcpy(h + 14, &info, 4); std::memcpy(h + 18, &w, 4);
        std::memcpy(h + 22, &hh, 4); std::memcpy(h + 26, &planes, 4); std::memcpy(h + 34, &img, 4);
        f.write(reinterpret_cast<const char*>(h), 54);
        std::vector<uint8_t> bgra(rgba.size());
        for (size_t i = 0; i < rgba.size(); i += 4) { bgra[i] = rgba[i + 2]; bgra[i + 1] = rgba[i + 1]; bgra[i + 2] = rgba[i]; bgra[i + 3] = 255; }
        f.write(reinterpret_cast<const char*>(bgra.data()), std::streamsize(bgra.size()));
        say("menu picture written to logs\\mod_menu.bmp (EVR_FORK_MENU_DUMP=1)");
    }

    void create(const XrAccess& xr) {
        auto& v = *xr.vk;
        if (!copyBufferToImage_) {
            copyBufferToImage_ = reinterpret_cast<PFN_vkCmdCopyBufferToImage>(v.vkGetDeviceProcAddr(v.device, "vkCmdCopyBufferToImage"));
            if (!copyBufferToImage_) throw std::runtime_error("vkCmdCopyBufferToImage");
            VkCommandPoolCreateInfo pi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
            pi.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
            pi.queueFamilyIndex = v.family;
            vkCheck(v.vkCreateCommandPool(v.device, &pi, nullptr, &pool_), "menu pool");
            VkCommandBufferAllocateInfo ci{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
            ci.commandPool = pool_; ci.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; ci.commandBufferCount = 1;
            vkCheck(v.vkAllocateCommandBuffers(v.device, &ci, &cmd_), "menu command buffer");
            VkFenceCreateInfo fi{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
            fi.flags = VK_FENCE_CREATE_SIGNALED_BIT;
            vkCheck(v.vkCreateFence(v.device, &fi, nullptr, &fence_), "menu fence");
            VkBufferCreateInfo b{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            b.size = VkDeviceSize(kWidth) * kHeight * 4;
            b.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
            vkCheck(v.vkCreateBuffer(v.device, &b, nullptr, &staging_), "menu staging");
            VkMemoryRequirements req{};
            v.vkGetBufferMemoryRequirements(v.device, staging_, &req);
            VkMemoryAllocateInfo mi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            mi.allocationSize = req.size;
            mi.memoryTypeIndex = v.memoryType(req.memoryTypeBits, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
            vkCheck(v.vkAllocateMemory(v.device, &mi, nullptr, &memory_), "menu staging memory");
            vkCheck(v.vkBindBufferMemory(v.device, staging_, memory_, 0), "menu staging bind");
            vkCheck(v.vkMapMemory(v.device, memory_, 0, VK_WHOLE_SIZE, 0, &mapped_), "menu staging map");
        }
        XrSwapchainCreateInfo sc{XR_TYPE_SWAPCHAIN_CREATE_INFO};
        sc.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
        sc.format = VK_FORMAT_R8G8B8A8_SRGB;
        sc.width = kWidth; sc.height = kHeight;
        sc.sampleCount = sc.faceCount = sc.arraySize = sc.mipCount = 1;
        XrSwapchain next = XR_NULL_HANDLE;
        if (XR_FAILED(xr.createSwapchain(xr.session, &sc, &next))) throw std::runtime_error("menu swapchain");
        uint32_t n = 0;
        xr.enumerateImages(next, 0, &n, nullptr);
        std::vector<XrSwapchainImageVulkanKHR> images(n, {XR_TYPE_SWAPCHAIN_IMAGE_VULKAN_KHR});
        xr.enumerateImages(next, n, &n, reinterpret_cast<XrSwapchainImageBaseHeader*>(images.data()));
        std::lock_guard<std::mutex> lock(mutex_);
        swapchain_ = next;   // a swapchain of an ended session went with it
        images_ = std::move(images);
        session_ = xr.session;
        uploadedOnce_ = false;
        say("menu swapchain made: " + std::to_string(n) + " images");
    }

    std::mutex mutex_;
    Menu menu_;
    std::unique_ptr<Painter> painter_;
    std::wstring iniPath_;
    FILE* file_ = nullptr;
    bool started_ = false, disabled_ = false, visible_ = false, uploadedOnce_ = false, hudPlaced_ = false;
    std::atomic<bool> hudRecenter_{false};
    std::atomic<bool> menuHidesHud_{false};   // menu open on another tab than HUD
    HMODULE hooks_ = nullptr;
    int hudLogged_ = -1;
    std::array<HudElem, 5> hudElems_{};
    uint32_t uiWidth_ = 1920, uiHeight_ = 1080;
    std::string pictureLogged_;
    int stereoLive_ = -3, stereoChoice_ = -1;   // 0.1.7: what the live Stereo call last did
    uint64_t lastWarnCheck_ = 0;
    LightValues light_;                             // fork_menu.hpp
    int rebuiltGaps_ = kRebuiltGaps;                // fork_menu.hpp rebuiltGapsFrom
    std::vector<uint8_t> steadyPixels_;
    uint64_t steadySerial_ = 0, steadyUploaded_ = 0, steadyFrames_ = 0;
    std::unique_ptr<evr::EyePanel> steadyPanel_;
    bool steadyFailed_ = false;
    evr::fork::steady::SteadyHud steadyHud_;
    std::atomic<bool> steadyHudFailed_{false};
    std::atomic<uint64_t> steadyHudDraws_{0};
    bool steadyHudDropLogged_ = false;
    bool menuCoverLogged_ = false;
    uint64_t lastHookCheck_ = 0;
    XrPosef hudOrigin_{{0, 0, 0, 1}, {0, 0, 0}};
    XrSession session_ = XR_NULL_HANDLE;
    XrSwapchain swapchain_ = XR_NULL_HANDLE;
    std::vector<XrSwapchainImageVulkanKHR> images_;
    XrPosef pose_{{0, 0, 0, 1}, {0, 0, -1.6f}};
    XrPosef placeHead_{{0, 0, 0, 1}, {0, 0, 0}};   // the head the menu was last placed by
    bool placeHeadKnown_ = false;
    float width_ = 1.3f;
    XrCompositionLayerQuad quad_{XR_TYPE_COMPOSITION_LAYER_QUAD};
    VkCommandPool pool_ = VK_NULL_HANDLE;
    VkCommandBuffer cmd_ = VK_NULL_HANDLE;
    VkFence fence_ = VK_NULL_HANDLE;
    VkBuffer staging_ = VK_NULL_HANDLE;
    VkDeviceMemory memory_ = VK_NULL_HANDLE;
    void* mapped_ = nullptr;
    PFN_vkCmdCopyBufferToImage copyBufferToImage_ = nullptr;
    uint64_t uploads_ = 0, submitted_ = 0;
};

inline LayerMenu& layerMenu() {
    static LayerMenu m;
    return m;
}
inline void layerAppend(const XrAccess& xr, const XrCompositionLayerBaseHeader** layers, uint32_t& count, uint32_t capacity, bool gameThread) {
    layerMenu().append(xr, layers, count, capacity, gameThread);
}

}  // namespace evr::fork::menu
