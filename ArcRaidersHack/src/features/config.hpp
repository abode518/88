// config.hpp — runtime settings, written by menu, read by features
#pragma once
#include <array>
#include <imgui.h>

struct Config {
    // ── ESP ──────────────────────────────────────────────────────────────────
    bool esp_enabled     = true;
    bool esp_boxes       = true;
    bool esp_skeleton    = true;
    bool esp_name        = true;
    bool esp_distance    = true;
    bool esp_health      = true;
    bool esp_snapline    = false;
    float esp_max_dist   = 500.0f; // meters
    ImVec4 col_enemy     = {1.0f, 0.2f, 0.2f, 1.0f};
    ImVec4 col_team      = {0.2f, 1.0f, 0.2f, 1.0f};
    ImVec4 col_skeleton  = {1.0f, 1.0f, 1.0f, 0.7f};

    // ── Loot ESP ─────────────────────────────────────────────────────────────
    bool loot_enabled    = true;
    bool loot_epic       = true;
    bool loot_rare       = true;
    bool loot_common     = false;
    bool loot_ammo       = false;
    bool loot_extraction = true;
    float loot_max_dist  = 150.0f;
    ImVec4 col_loot_epic  = {0.63f, 0.13f, 0.94f, 1.0f};
    ImVec4 col_loot_rare  = {0.0f,  0.44f, 0.87f, 1.0f};
    ImVec4 col_loot_common= {0.7f,  0.7f,  0.7f,  1.0f};
    ImVec4 col_extraction  = {0.0f, 1.0f,  0.4f,  1.0f};

    // ── Aimbot ───────────────────────────────────────────────────────────────
    bool aim_enabled     = true;
    bool aim_hold        = true;   // require key hold
    int  aim_key         = VK_RBUTTON;
    float aim_fov        = 8.0f;   // degrees
    float aim_smooth     = 6.0f;   // higher = smoother (slower)
    int  aim_bone        = 8;      // 8=head, 5=chest
    bool aim_draw_fov    = true;
    bool aim_silent      = false;
    bool aim_visible_only= true;
    ImVec4 col_fov_circle= {1.0f, 1.0f, 1.0f, 0.4f};

    // ── No recoil / spread ───────────────────────────────────────────────────
    bool no_recoil       = true;
    bool no_spread       = false;

    // ── Graphics overrides ───────────────────────────────────────────────────
    bool gfx_enabled     = false;
    float gfx_gamma      = 2.2f;
    float gfx_brightness = 1.0f;
    float gfx_saturation = 1.0f;
    float gfx_fog_density= 0.0f;   // 0 = remove fog
    bool gfx_no_fog      = true;
    bool gfx_fullbright  = false;  // env component intensity → 10
    float gfx_fov_override = 90.0f;
    bool gfx_fov_lock    = false;

    // ── Radar ────────────────────────────────────────────────────────────────
    bool radar_enabled   = true;
    float radar_scale    = 1.5f;
    float radar_range    = 300.0f;
    ImVec2 radar_pos     = {20.0f, 20.0f};
    float radar_size     = 220.0f;

    // ── Misc ─────────────────────────────────────────────────────────────────
    bool stream_proof    = true; // SetWindowDisplayAffinity(WDA_EXCLUDEFROMCAPTURE)
    bool show_menu       = false;
    int  menu_key        = VK_INSERT;
};

inline Config g_cfg;
