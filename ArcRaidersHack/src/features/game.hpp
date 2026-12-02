// game.hpp — game state reader: players, loot, camera
// Updated each frame by logic thread; consumed by render thread via atomic swap
#pragma once
#include "../sdk/ue5.hpp"
#include "../sdk/offsets.hpp"
#include <vector>
#include <atomic>
#include <mutex>

struct BonePos { FVector2D screen; bool valid; };

struct PlayerEntry {
    uintptr_t actor      = 0;
    FVector   head_ws    = {};
    FVector   root_ws    = {};
    float     health     = 0;
    float     max_health = 100;
    float     dist_m     = 0;
    char      name[64]   = {};
    bool      is_local   = false;
    bool      visible    = false;
    std::array<FVector, 15> bone_ws = {}; // world-space bone positions
};

struct LootEntry {
    uintptr_t actor = 0;
    FVector   pos   = {};
    float     dist_m= 0;
    int       rarity= 0; // 0=common,1=uncommon,2=rare,3=epic,4=legendary
    char      name[64] = {};
    bool      is_extraction = false;
};

// Arc Raiders-specific offsets — FILL from binary or CE after first run
namespace game_off {
    constexpr uint32_t PLAYER_HEALTH    = 0x1A80; // FILL: component holding HP
    constexpr uint32_t PLAYER_MAXHP     = 0x1A84;
    constexpr uint32_t PLAYER_TEAM      = 0x1A90; // FILL
    constexpr uint32_t LOOT_RARITY      = 0x0530; // FILL
    constexpr uint32_t LOOT_IS_EXTRACT  = 0x0538; // FILL
}

struct GameState {
    CameraInfo            camera   = {};
    std::vector<PlayerEntry> players = {};
    std::vector<LootEntry>   loot    = {};
    uintptr_t local_pawn = 0;
    float     screen_w   = 1920;
    float     screen_h   = 1080;
};

inline std::mutex       g_state_mtx;
inline GameState        g_state;

// ── get world-space bone position ────────────────────────────────────────────
inline FVector get_bone_ws(uintptr_t mesh, int bone_idx) {
    uintptr_t bone_arr = mem::read<uintptr_t>(mesh + OFF::SKEL_BONES);
    if (!bone_arr) return {};
    FTransform bone_tr = mem::read<FTransform>(bone_arr + bone_idx * sizeof(FTransform));
    FTransform comp_tr = mem::read<FTransform>(mesh + OFF::SKEL_COMPONENT_TR);
    // combine: bone_world = comp_world * bone_local
    FMatrix bm = bone_tr.to_matrix();
    FMatrix cm = comp_tr.to_matrix();
    // simplified: just use translation for now (full matrix multiply for accuracy)
    FVector bone_local = bone_tr.translation;
    // rotate by component
    FMatrix full = cm;
    FVector ws = full.transform(bone_local);
    ws.x += cm.m[3][0]; ws.y += cm.m[3][1]; ws.z += cm.m[3][2];
    return ws;
}

// ── read camera from PlayerCameraManager ─────────────────────────────────────
inline CameraInfo read_camera(uintptr_t pc) {
    CameraInfo info{};
    uintptr_t cam_mgr = mem::read<uintptr_t>(pc + OFF::PC_CAMERA_MGR);
    if (!cam_mgr) return info;
    info.location = mem::read<FVector>(cam_mgr + OFF::CAM_VIEWINFO + OFF::VIEWINFO_LOC);
    info.rotation = mem::read<FRotator>(cam_mgr + OFF::CAM_VIEWINFO + OFF::VIEWINFO_ROT);
    info.fov      = mem::read<float>(cam_mgr + OFF::CAM_VIEWINFO + OFF::VIEWINFO_FOV);
    return info;
}

// ── main update ───────────────────────────────────────────────────────────────
inline void update_game_state(float screen_w, float screen_h) {
    GameState ns;
    ns.screen_w = screen_w;
    ns.screen_h = screen_h;

    // read GWorld
    uintptr_t world = mem::read<uintptr_t>(offsets::GWorld);
    if (!world) return;

    // local player + camera
    uintptr_t game_inst = mem::read<uintptr_t>(world + OFF::WORLD_GAME_INSTANCE);
    uintptr_t lp_arr    = mem::read<uintptr_t>(game_inst + OFF::GI_LOCAL_PLAYERS);
    uintptr_t lp        = mem::read<uintptr_t>(lp_arr);
    uintptr_t pc        = mem::read<uintptr_t>(lp + OFF::LP_VIEWPORT); // local PC
    // actually ULocalPlayer stores PC at 0x30
    pc = mem::read<uintptr_t>(lp + 0x30);
    if (!pc) return;

    ns.local_pawn = mem::read<uintptr_t>(pc + OFF::PC_ACK_PAWN);
    ns.camera     = read_camera(pc);

    // persistent level actors
    uintptr_t pers_level = mem::read<uintptr_t>(world + OFF::WORLD_PERS_LEVEL);
    uintptr_t actor_arr  = mem::read<uintptr_t>(pers_level + OFF::LEVEL_ACTORS);
    int32_t   actor_cnt  = mem::read<int32_t>(pers_level + OFF::LEVEL_ACTORS_COUNT);
    if (actor_cnt <= 0 || actor_cnt > 4096) return;

    for (int32_t i = 0; i < actor_cnt; ++i) {
        uintptr_t actor = mem::read<uintptr_t>(actor_arr + i * 8);
        if (!actor) continue;

        uintptr_t actor_class = mem::read<uintptr_t>(actor + OFF::OBJ_CLASS);
        if (!actor_class) continue;

        // class name check for characters
        uint32_t class_name_idx = mem::read<uint32_t>(actor_class + OFF::OBJ_NAME);
        // FILL: check class name against known Arc Raiders player/loot class names
        // For now we try to read mesh — if has valid skeletal mesh, treat as character
        uintptr_t mesh = mem::read<uintptr_t>(actor + OFF::CHAR_MESH);
        if (mesh) {
            uintptr_t bone_arr = mem::read<uintptr_t>(mesh + OFF::SKEL_BONES);
            int32_t   bone_cnt = mem::read<int32_t>(mesh + OFF::SKEL_BONES_COUNT);
            if (bone_arr && bone_cnt > 5 && bone_cnt < 500) {
                PlayerEntry pe;
                pe.actor     = actor;
                pe.is_local  = (actor == ns.local_pawn);
                pe.root_ws   = get_bone_ws(mesh, Bone::Pelvis);
                pe.head_ws   = get_bone_ws(mesh, Bone::Head);
                pe.dist_m    = vec_dist(pe.head_ws, ns.camera.location);
                // bone positions
                static const int bone_indices[] = {
                    Bone::Head, Bone::Neck, Bone::Chest, Bone::Pelvis,
                    Bone::LShoulder, Bone::LElbow, Bone::LHand,
                    Bone::RShoulder, Bone::RElbow, Bone::RHand,
                    Bone::LHip, Bone::LKnee, Bone::LFoot,
                    Bone::RHip, Bone::RKnee
                };
                for (int j = 0; j < 15; ++j)
                    pe.bone_ws[j] = get_bone_ws(mesh, bone_indices[j]);
                ns.players.push_back(pe);
            }
        }
        // loot detection — FILL: check actor class for loot/item types
    }

    std::lock_guard lock(g_state_mtx);
    g_state = std::move(ns);
}
