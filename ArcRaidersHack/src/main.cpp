// main.cpp — Arc Raiders External Cheat
// target:   ArcRaiders-Win64-Shipping.exe | UE5.4 | BattlEye
// platform: Windows 10/11 | MSVC C++17 | x64
// build:    Visual Studio 2022, Release x64
//           dependencies: imgui (docking branch), d3d11, dxgi (system)

#include <Windows.h>
#include <TlHelp32.h>
#include <thread>
#include <atomic>
#include <cstdio>

// imgui
#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx11.h>

#include "memory/mem.hpp"
#include "sdk/ue5.hpp"
#include "sdk/offsets.hpp"
#include "features/config.hpp"
#include "features/game.hpp"
#include "features/aimbot.hpp"
#include "features/graphics.hpp"
#include "render/overlay.hpp"
#include "render/draw.hpp"
#include "menu/menu.hpp"

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static std::atomic<bool> g_running = true;
static uintptr_t g_pid = 0;
static uintptr_t g_base = 0;
static uintptr_t g_local_pc = 0;

// ── game module size from PE header ──────────────────────────────────────────
static size_t get_module_size(DWORD pid, uintptr_t base) {
    // read SizeOfImage from PE header
    uint32_t e_lfanew = mem::read<uint32_t>(base + 0x3C);
    return mem::read<uint32_t>(base + e_lfanew + 0x50); // OptionalHeader.SizeOfImage
}

// ── logic thread: update game state @ ~128Hz ─────────────────────────────────
static void logic_thread() {
    while (g_running) {
        if (!g_base) { Sleep(100); continue; }

        update_game_state(
            static_cast<float>(overlay::g_width),
            static_cast<float>(overlay::g_height));

        // aimbot (runs on logic thread to match update cadence)
        aim::update(g_local_pc);

        // graphics patches
        {
            std::lock_guard lock(g_state_mtx);
            gfx::apply_postprocess();
            if (g_local_pc) {
                uintptr_t cam_mgr = mem::read<uintptr_t>(g_local_pc + OFF::PC_CAMERA_MGR);
                gfx::apply_fov(cam_mgr);
                gfx::apply_no_recoil(g_state.local_pawn);
            }
        }

        Sleep(7); // ~128Hz
    }
}

// ── window proc (forward to imgui) ───────────────────────────────────────────
static WNDPROC g_orig_wndproc = nullptr;
LRESULT CALLBACK hooked_wndproc(HWND h, UINT m, WPARAM w, LPARAM l) {
    // toggle menu
    if (m == WM_KEYDOWN && w == (WPARAM)g_cfg.menu_key) {
        g_cfg.show_menu = !g_cfg.show_menu;
        overlay::set_clickthrough(!g_cfg.show_menu);
    }
    if (g_cfg.show_menu && ImGui_ImplWin32_WndProcHandler(h, m, w, l))
        return 1;
    return CallWindowProcW(g_orig_wndproc, h, m, w, l);
}

// ── main ─────────────────────────────────────────────────────────────────────
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    // wait for game
    printf("[+] waiting for ArcRaiders-Win64-Shipping.exe...\n");
    while (!mem::attach(L"ArcRaiders-Win64-Shipping.exe")) Sleep(1000);
    g_pid = mem::find_pid(L"ArcRaiders-Win64-Shipping.exe");
    printf("[+] attached PID %lu\n", g_pid);

    g_base = mem::get_base(g_pid, L"ArcRaiders-Win64-Shipping.exe");
    printf("[+] base = %p\n", (void*)g_base);

    size_t img_size = get_module_size(g_pid, g_base);
    printf("[+] image size = %zu bytes\n", img_size);

    if (!offsets::resolve(g_base, img_size)) {
        printf("[-] pattern scan failed — game may have updated\n");
        MessageBoxA(nullptr, "Pattern scan failed.\nCheck offsets.hpp and re-derive patterns.", "ARC Hack", MB_ICONERROR);
        return 1;
    }

    // ── overlay ──────────────────────────────────────────────────────────────
    if (!overlay::create_overlay()) {
        MessageBoxA(nullptr, "Could not create overlay.\nIs Arc Raiders running?", "ARC Hack", MB_ICONERROR);
        return 1;
    }

    // hook overlay window proc for key input
    g_orig_wndproc = reinterpret_cast<WNDPROC>(
        SetWindowLongPtrW(overlay::g_hwnd, GWLP_WNDPROC,
        reinterpret_cast<LONG_PTR>(hooked_wndproc)));

    // ── imgui init ───────────────────────────────────────────────────────────
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // no imgui.ini

    menu::style_dark();
    ImGui_ImplWin32_Init(overlay::g_hwnd);
    ImGui_ImplDX11_Init(overlay::g_device, overlay::g_ctx);

    // start logic thread
    std::thread lt(logic_thread);
    lt.detach();

    printf("[+] running. INSERT = toggle menu\n");

    // ── render loop ───────────────────────────────────────────────────────────
    MSG msg{};
    while (g_running) {
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
            if (msg.message == WM_QUIT) g_running = false;
        }

        // kill switch
        if (GetAsyncKeyState(VK_END) & 1) g_running = false;
        // game still running?
        if (!overlay::g_target || !IsWindow(overlay::g_target)) g_running = false;

        overlay::sync_position();
        overlay::begin_frame();

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // ── draw ESP ─────────────────────────────────────────────────────────
        ImDrawList* dl = ImGui::GetBackgroundDrawList();
        {
            std::lock_guard lock(g_state_mtx);
            auto& st = g_state;
            float sw = static_cast<float>(overlay::g_width);
            float sh = static_cast<float>(overlay::g_height);

            if (g_cfg.esp_enabled) {
                for (auto& p : st.players) {
                    if (p.is_local) continue;
                    if (p.dist_m > g_cfg.esp_max_dist) continue;

                    FVector2D head_s{}, feet_s{};
                    bool hv = w2s(p.head_ws, head_s, st.camera, sw, sh);
                    bool fv = w2s(p.root_ws, feet_s, st.camera, sw, sh);
                    if (!hv || !fv) continue;

                    ImVec4 col = g_cfg.col_enemy;

                    if (g_cfg.esp_boxes)
                        draw::box(dl, head_s, feet_s, col);
                    if (g_cfg.esp_health)
                        draw::health_bar(dl, head_s, feet_s, p.health, p.max_health);
                    if (g_cfg.esp_skeleton)
                        draw::skeleton(dl, p, st.camera, sw, sh, g_cfg.col_skeleton);
                    if (g_cfg.esp_name && p.name[0])
                        draw::text_centered(dl, head_s.x, head_s.y - 14,
                            IM_COL32(255,255,255,230), "%s", p.name);
                    if (g_cfg.esp_distance)
                        draw::text_centered(dl, feet_s.x, feet_s.y + 2,
                            IM_COL32(200,200,200,200), "%.0fm", p.dist_m);
                    if (g_cfg.esp_snapline)
                        draw::snapline(dl, sw/2, sh, head_s.x, head_s.y,
                            draw::to_u32(col));
                }
            }

            // loot ESP
            if (g_cfg.loot_enabled) {
                for (auto& l : st.loot) {
                    if (l.dist_m > g_cfg.loot_max_dist) continue;
                    FVector2D s{};
                    if (!w2s(l.pos, s, st.camera, sw, sh)) continue;
                    ImVec4 lc = (l.rarity >= 3) ? g_cfg.col_loot_epic :
                                (l.rarity >= 2) ? g_cfg.col_loot_rare  :
                                                  g_cfg.col_loot_common;
                    if (l.is_extraction) lc = g_cfg.col_extraction;
                    dl->AddCircleFilled({s.x,s.y}, 4.0f, draw::to_u32(lc));
                    draw::text_centered(dl, s.x, s.y - 12,
                        draw::to_u32(lc), "%s [%.0fm]", l.name, l.dist_m);
                }
            }

            // radar
            draw::radar(dl, st);

            // fov circle
            draw::fov_circle(dl, sw, sh);
        }

        // menu
        menu::draw();

        ImGui::Render();
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        overlay::end_frame();

        // frame cap: ~200 FPS max
        Sleep(5);
    }

    // cleanup
    g_running = false;
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    overlay::shutdown();
    return 0;
}
