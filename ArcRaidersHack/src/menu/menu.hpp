// menu.hpp — ImGui menu, INSERT to toggle
#pragma once
#include <imgui.h>
#include "../features/config.hpp"

namespace menu {

inline void style_dark() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding    = 6.0f;
    s.ChildRounding     = 4.0f;
    s.FrameRounding     = 4.0f;
    s.GrabRounding      = 3.0f;
    s.PopupRounding     = 4.0f;
    s.ScrollbarRounding = 4.0f;
    s.WindowBorderSize  = 1.0f;
    s.FramePadding      = {6,4};
    s.ItemSpacing       = {8,4};
    s.WindowTitleAlign  = {0.5f,0.5f};

    ImVec4* c = s.Colors;
    c[ImGuiCol_WindowBg]        = {0.08f,0.08f,0.09f,0.95f};
    c[ImGuiCol_TitleBg]         = {0.10f,0.10f,0.12f,1.00f};
    c[ImGuiCol_TitleBgActive]   = {0.13f,0.13f,0.16f,1.00f};
    c[ImGuiCol_Header]          = {0.20f,0.20f,0.25f,0.80f};
    c[ImGuiCol_HeaderHovered]   = {0.28f,0.28f,0.35f,0.80f};
    c[ImGuiCol_HeaderActive]    = {0.35f,0.35f,0.42f,1.00f};
    c[ImGuiCol_Button]          = {0.18f,0.18f,0.22f,1.00f};
    c[ImGuiCol_ButtonHovered]   = {0.28f,0.28f,0.35f,1.00f};
    c[ImGuiCol_ButtonActive]    = {0.38f,0.38f,0.48f,1.00f};
    c[ImGuiCol_FrameBg]         = {0.14f,0.14f,0.18f,1.00f};
    c[ImGuiCol_FrameBgHovered]  = {0.20f,0.20f,0.26f,1.00f};
    c[ImGuiCol_FrameBgActive]   = {0.24f,0.24f,0.30f,1.00f};
    c[ImGuiCol_SliderGrab]      = {0.42f,0.42f,0.86f,1.00f};
    c[ImGuiCol_SliderGrabActive]= {0.55f,0.55f,0.95f,1.00f};
    c[ImGuiCol_CheckMark]       = {0.50f,0.80f,1.00f,1.00f};
    c[ImGuiCol_Separator]       = {0.25f,0.25f,0.30f,1.00f};
    c[ImGuiCol_Tab]             = {0.14f,0.14f,0.18f,1.00f};
    c[ImGuiCol_TabHovered]      = {0.28f,0.28f,0.38f,1.00f};
    c[ImGuiCol_TabActive]       = {0.22f,0.22f,0.32f,1.00f};
    c[ImGuiCol_Text]            = {0.92f,0.92f,0.95f,1.00f};
    c[ImGuiCol_TextDisabled]    = {0.45f,0.45f,0.50f,1.00f};
    c[ImGuiCol_Border]          = {0.22f,0.22f,0.28f,1.00f};
    c[ImGuiCol_PopupBg]         = {0.10f,0.10f,0.13f,0.97f};
}

static const char* bone_names[] = { "Head", "Chest" };
static const int   bone_values[]= { 8, 5 };

inline void draw() {
    if (!g_cfg.show_menu) return;

    ImGui::SetNextWindowSize({520, 420}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowPos({80, 80}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Arc Raiders   |   [INSERT] toggle", nullptr,
        ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar);

    if (ImGui::BeginTabBar("##tabs")) {

        // ── ESP tab ─────────────────────────────────────────────────────────
        if (ImGui::BeginTabItem("ESP")) {
            ImGui::Checkbox("Enable ESP",        &g_cfg.esp_enabled);
            ImGui::Separator();
            ImGui::BeginDisabled(!g_cfg.esp_enabled);
            ImGui::Checkbox("Box ESP",           &g_cfg.esp_boxes);
            ImGui::Checkbox("Skeleton",          &g_cfg.esp_skeleton);
            ImGui::Checkbox("Name",              &g_cfg.esp_name);
            ImGui::Checkbox("Distance",          &g_cfg.esp_distance);
            ImGui::Checkbox("Health Bar",        &g_cfg.esp_health);
            ImGui::Checkbox("Snapline",          &g_cfg.esp_snapline);
            ImGui::SliderFloat("Max Distance (m)", &g_cfg.esp_max_dist, 50.0f, 1000.0f, "%.0f m");
            ImGui::Separator();
            ImGui::ColorEdit4("Enemy Color",     &g_cfg.col_enemy.x,    ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Team Color",      &g_cfg.col_team.x,     ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Skeleton Color",  &g_cfg.col_skeleton.x, ImGuiColorEditFlags_NoInputs);
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }

        // ── Loot tab ─────────────────────────────────────────────────────────
        if (ImGui::BeginTabItem("Loot")) {
            ImGui::Checkbox("Enable Loot ESP",   &g_cfg.loot_enabled);
            ImGui::Separator();
            ImGui::BeginDisabled(!g_cfg.loot_enabled);
            ImGui::Checkbox("Legendary/Epic",    &g_cfg.loot_epic);
            ImGui::Checkbox("Rare",              &g_cfg.loot_rare);
            ImGui::Checkbox("Common",            &g_cfg.loot_common);
            ImGui::Checkbox("Ammo",              &g_cfg.loot_ammo);
            ImGui::Checkbox("Extraction Points", &g_cfg.loot_extraction);
            ImGui::SliderFloat("Max Distance##l",  &g_cfg.loot_max_dist, 20.0f, 500.0f, "%.0f m");
            ImGui::Separator();
            ImGui::ColorEdit4("Epic",            &g_cfg.col_loot_epic.x,  ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Rare",            &g_cfg.col_loot_rare.x,  ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Common",          &g_cfg.col_loot_common.x,ImGuiColorEditFlags_NoInputs);
            ImGui::ColorEdit4("Extraction",      &g_cfg.col_extraction.x, ImGuiColorEditFlags_NoInputs);
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }

        // ── Aimbot tab ───────────────────────────────────────────────────────
        if (ImGui::BeginTabItem("Aimbot")) {
            ImGui::Checkbox("Enable Aimbot",     &g_cfg.aim_enabled);
            ImGui::Separator();
            ImGui::BeginDisabled(!g_cfg.aim_enabled);
            ImGui::Checkbox("Hold Key",          &g_cfg.aim_hold);
            ImGui::Text("Key: RMB (right mouse)");
            ImGui::Checkbox("Visible Only",      &g_cfg.aim_visible_only);
            ImGui::Checkbox("Silent Aim",        &g_cfg.aim_silent);
            ImGui::Checkbox("Draw FOV Circle",   &g_cfg.aim_draw_fov);
            ImGui::SliderFloat("FOV (deg)",      &g_cfg.aim_fov,    0.5f, 45.0f, "%.1f");
            ImGui::SliderFloat("Smooth",         &g_cfg.aim_smooth, 1.0f, 20.0f, "%.1f");
            if (ImGui::BeginCombo("Bone##aim", bone_names[g_cfg.aim_bone == 8 ? 0 : 1])) {
                for (int i = 0; i < 2; ++i) {
                    bool sel = (g_cfg.aim_bone == bone_values[i]);
                    if (ImGui::Selectable(bone_names[i], sel))
                        g_cfg.aim_bone = bone_values[i];
                }
                ImGui::EndCombo();
            }
            ImGui::Separator();
            ImGui::Checkbox("No Recoil",         &g_cfg.no_recoil);
            ImGui::Checkbox("No Spread",         &g_cfg.no_spread);
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }

        // ── Graphics tab ─────────────────────────────────────────────────────
        if (ImGui::BeginTabItem("Graphics")) {
            ImGui::Checkbox("Enable Graphics Overrides", &g_cfg.gfx_enabled);
            ImGui::Separator();
            ImGui::BeginDisabled(!g_cfg.gfx_enabled);
            ImGui::Checkbox("Remove Fog",        &g_cfg.gfx_no_fog);
            ImGui::Checkbox("Fullbright",        &g_cfg.gfx_fullbright);
            ImGui::SliderFloat("Brightness",     &g_cfg.gfx_brightness,  0.1f, 3.0f, "%.2f");
            ImGui::SliderFloat("Saturation",     &g_cfg.gfx_saturation,  0.0f, 2.0f, "%.2f");
            ImGui::SliderFloat("Gamma",          &g_cfg.gfx_gamma,       1.0f, 3.0f, "%.2f");
            ImGui::Separator();
            ImGui::Checkbox("FOV Override",      &g_cfg.gfx_fov_lock);
            ImGui::BeginDisabled(!g_cfg.gfx_fov_lock);
            ImGui::SliderFloat("FOV##gfx",       &g_cfg.gfx_fov_override, 60.0f, 140.0f, "%.0f");
            ImGui::EndDisabled();
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }

        // ── Radar tab ────────────────────────────────────────────────────────
        if (ImGui::BeginTabItem("Radar")) {
            ImGui::Checkbox("Enable Radar",      &g_cfg.radar_enabled);
            ImGui::BeginDisabled(!g_cfg.radar_enabled);
            ImGui::SliderFloat("Scale",          &g_cfg.radar_scale, 0.5f, 3.0f,   "%.1f");
            ImGui::SliderFloat("Range (m)",      &g_cfg.radar_range, 50.0f,500.0f, "%.0f");
            ImGui::SliderFloat("Size (px)",      &g_cfg.radar_size,  100.0f,400.0f,"%.0f");
            ImGui::SliderFloat2("Position",      &g_cfg.radar_pos.x, 0, 1800,      "%.0f");
            ImGui::EndDisabled();
            ImGui::EndTabItem();
        }

        // ── Misc tab ─────────────────────────────────────────────────────────
        if (ImGui::BeginTabItem("Misc")) {
            ImGui::Checkbox("Stream Proof Overlay", &g_cfg.stream_proof);
            ImGui::Separator();
            ImGui::TextColored({0.5f,0.8f,1.0f,1.0f}, "INSERT  —  toggle menu");
            ImGui::TextColored({0.5f,0.8f,1.0f,1.0f}, "RMB     —  aimbot (hold)");
            ImGui::Separator();
            ImGui::TextDisabled("FILL: class name filters for loot/player");
            ImGui::TextDisabled("FILL: sensitivity calibration for aimbot");
            ImGui::TextDisabled("FILL: bone indices after in-game dump");
            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }
    ImGui::End();
}

} // namespace menu
