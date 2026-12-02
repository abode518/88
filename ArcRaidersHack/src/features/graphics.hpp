// graphics.hpp — post-process / graphics overrides via UE5 console + memory writes
// Sends console commands to UEngine and writes post-process component values
#pragma once
#include "../sdk/ue5.hpp"
#include "config.hpp"
#include <string>

namespace gfx {

// UEngine console vars — sent as ProcessConsoleExec via vtable
// ArcRaiders uses standard UE5 console infrastructure
// Offset for GEngine: scan "GEngine" export or pattern
// "48 8B 05 ? ? ? ? 48 85 C0 74 ? 48 8B 80 ? ? ? ?" in engine module

inline uintptr_t g_engine = 0; // GEngine* — FILL via pattern scan

// UEngine::Exec vtable index = 90 (UE5) — FILL: verify in IDA
constexpr int VFUNC_EXEC = 90;

using ExecFn = void*(__fastcall*)(uintptr_t, const wchar_t*, void*);

inline void exec_cmd(const wchar_t* cmd) {
    if (!g_engine) return;
    uintptr_t vtable = mem::read<uintptr_t>(g_engine);
    ExecFn fn = mem::read<ExecFn>(vtable + VFUNC_EXEC * 8);
    // calling game-side function — this requires in-process execution (use DLL injection or remote thread)
    // For external cheat: write cmd via WriteProcessMemory and call via CreateRemoteThread
    // FILL: implement remote thread exec if needed, or use external NtSetContextThread approach
    (void)fn; (void)cmd;
}

// Simpler external approach: patch post-process values directly in UWorld's post-process volume
namespace pp_off {
    // UPostProcessComponent / APostProcessVolume offsets — FILL from CE
    constexpr uint32_t BLOOM_INTENSITY  = 0x0310;
    constexpr uint32_t FOG_DENSITY      = 0x0330;
    constexpr uint32_t BRIGHTNESS       = 0x0320;
    constexpr uint32_t SATURATION_R     = 0x0340;
}

inline uintptr_t g_pp_volume = 0; // located via GObjects scan for APostProcessVolume

inline void apply_postprocess() {
    if (!g_cfg.gfx_enabled || !g_pp_volume) return;

    if (g_cfg.gfx_no_fog)
        mem::write<float>(g_pp_volume + pp_off::FOG_DENSITY, 0.0f);

    mem::write<float>(g_pp_volume + pp_off::BRIGHTNESS, g_cfg.gfx_brightness);
}

// FOV lock — write to PlayerCameraManager::DefaultFOV
inline void apply_fov(uintptr_t cam_mgr) {
    if (!g_cfg.gfx_fov_lock || !cam_mgr) return;
    // UPlayerCameraManager::DefaultFOV offset
    constexpr uint32_t DEFAULT_FOV = 0x03AC; // FILL: verify
    mem::write<float>(cam_mgr + DEFAULT_FOV, g_cfg.gfx_fov_override);
}

// No-recoil: zero out recoil component each frame
// FILL: Arc Raiders recoil component offset
inline void apply_no_recoil(uintptr_t local_pawn) {
    if (!g_cfg.no_recoil || !local_pawn) return;
    constexpr uint32_t RECOIL_COMP = 0x0; // FILL
    if (RECOIL_COMP)
        mem::write<FVector>(local_pawn + RECOIL_COMP, {0,0,0});
}

} // namespace gfx
