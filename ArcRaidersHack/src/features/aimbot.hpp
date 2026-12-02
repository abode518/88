// aimbot.hpp — FOV aimbot with smoothing, bone selection, visible check
#pragma once
#include "game.hpp"
#include "config.hpp"
#include <cmath>
#include <Windows.h>

namespace aim {

inline float angle_dist(float a, float b) {
    float d = fmodf(a - b + 540.0f, 360.0f) - 180.0f;
    return d;
}

inline float get_fov_to(const FVector2D& target, float cx, float cy) {
    float dx = target.x - cx;
    float dy = target.y - cy;
    return sqrtf(dx*dx + dy*dy);
}

// Convert world-space target to required delta rotation (approximate)
inline FRotator world_to_aim_rot(const FVector& target, const CameraInfo& cam) {
    FVector delta = vec_sub(target, cam.location);
    float dist_xy = sqrtf(delta.x*delta.x + delta.y*delta.y);
    FRotator rot{};
    rot.yaw   = atan2f(delta.y, delta.x) * 57.2957795f;
    rot.pitch = atan2f(-delta.z, dist_xy) * 57.2957795f;
    return rot;
}

// Move mouse to rotate camera toward target by delta
inline void smooth_move(float dyaw, float dpitch, float smooth) {
    // degrees → pixel: approximate with current FOV (90° ≈ 1920/2 pixels)
    // actual conversion depends on game sensitivity — FILL with measured sensitivity
    float sens = 1.0f; // placeholder: 1 degree = N pixels
    float mx = (dyaw   / smooth) * sens;
    float my = (dpitch / smooth) * sens;
    // silent aim: write to PlayerController->ControlRotation directly
    // non-silent: move mouse
    INPUT inp{};
    inp.type = INPUT_MOUSE;
    inp.mi.dwFlags = MOUSEEVENTF_MOVE;
    inp.mi.dx = static_cast<LONG>(mx);
    inp.mi.dy = static_cast<LONG>(my);
    SendInput(1, &inp, sizeof(INPUT));
}

// silent aim: write control rotation directly (bypasses mouse)
// requires write access + correct PC offset
inline void silent_aim(uintptr_t pc, const FRotator& rot) {
    mem::write(pc + OFF::PC_ROTATION, rot);
}

inline void update(uintptr_t local_pc) {
    if (!g_cfg.aim_enabled) return;
    if (g_cfg.aim_hold && !GetAsyncKeyState(g_cfg.aim_key)) return;

    std::lock_guard lock(g_state_mtx);
    auto& st = g_state;
    if (st.players.empty()) return;

    float cx = st.screen_w / 2.0f;
    float cy = st.screen_h / 2.0f;
    float fov_px = tanf(g_cfg.aim_fov * 0.00872664f) * (st.screen_h / 2.0f) / tanf(st.camera.fov * 0.00872664f) * 1000.0f;

    const PlayerEntry* best = nullptr;
    float   best_fov = fov_px;
    FVector best_target{};

    for (auto& p : st.players) {
        if (p.is_local) continue;
        if (p.dist_m > g_cfg.esp_max_dist) continue;
        if (g_cfg.aim_visible_only && !p.visible) continue;

        FVector target = p.bone_ws[0]; // head
        if (g_cfg.aim_bone == 5) target = p.bone_ws[2]; // chest

        FVector2D screen{};
        if (!w2s(target, screen, st.camera, st.screen_w, st.screen_h)) continue;

        float fov = get_fov_to(screen, cx, cy);
        if (fov < best_fov) {
            best_fov   = fov;
            best       = &p;
            best_target = target;
        }
    }

    if (!best) return;

    FRotator aim_rot = world_to_aim_rot(best_target, st.camera);

    if (g_cfg.aim_silent && local_pc) {
        silent_aim(local_pc, aim_rot);
    } else {
        float dyaw   = angle_dist(aim_rot.yaw,   st.camera.rotation.yaw);
        float dpitch = angle_dist(aim_rot.pitch,  st.camera.rotation.pitch);
        smooth_move(dyaw, dpitch, g_cfg.aim_smooth);
    }
}

} // namespace aim
