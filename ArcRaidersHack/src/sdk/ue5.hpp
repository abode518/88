// ue5.hpp — Unreal Engine 5 SDK structures for Arc Raiders
// All reads go through mem::read<T>() — no local pointers dereferenced
#pragma once
#include "../memory/mem.hpp"
#include <string>
#include <vector>
#include <array>

// ── Math ──────────────────────────────────────────────────────────────────────
struct FVector  { float x, y, z; };
struct FVector2D{ float x, y; };
struct FRotator { float pitch, yaw, roll; };
struct FQuat    { float x, y, z, w; };

struct FMatrix {
    float m[4][4];
    FVector transform(const FVector& v) const {
        return {
            v.x*m[0][0] + v.y*m[1][0] + v.z*m[2][0] + m[3][0],
            v.x*m[0][1] + v.y*m[1][1] + v.z*m[2][1] + m[3][1],
            v.x*m[0][2] + v.y*m[1][2] + v.z*m[2][2] + m[3][2]
        };
    }
};

struct FTransform {
    FQuat  rotation;    // 0x00
    FVector translation; // 0x10
    float  pad;
    FVector scale;      // 0x20
    float  pad2;
    FMatrix to_matrix() const {
        float x2=rotation.x*2, y2=rotation.y*2, z2=rotation.z*2;
        float xx=rotation.x*x2, yy=rotation.y*y2, zz=rotation.z*z2;
        float xy=rotation.x*y2, xz=rotation.x*z2, yz=rotation.y*z2;
        float wx=rotation.w*x2, wy=rotation.w*y2, wz=rotation.w*z2;
        FMatrix M{};
        M.m[0][0]=(1-(yy+zz))*scale.x; M.m[0][1]=(xy+wz)*scale.x;    M.m[0][2]=(xz-wy)*scale.x;
        M.m[1][0]=(xy-wz)*scale.y;     M.m[1][1]=(1-(xx+zz))*scale.y; M.m[1][2]=(yz+wx)*scale.y;
        M.m[2][0]=(xz+wy)*scale.z;     M.m[2][1]=(yz-wx)*scale.z;     M.m[2][2]=(1-(xx+yy))*scale.z;
        M.m[3][0]=translation.x;        M.m[3][1]=translation.y;        M.m[3][2]=translation.z;
        M.m[3][3]=1.0f;
        return M;
    }
};

inline float vec_dist(const FVector& a, const FVector& b) {
    float dx=a.x-b.x, dy=a.y-b.y, dz=a.z-b.z;
    return sqrtf(dx*dx+dy*dy+dz*dz) / 100.0f; // cm → m
}

inline FVector vec_sub(const FVector& a, const FVector& b) { return {a.x-b.x,a.y-b.y,a.z-b.z}; }
inline FVector vec_add(const FVector& a, const FVector& b) { return {a.x+b.x,a.y+b.y,a.z+b.z}; }
inline float   vec_len(const FVector& v) { return sqrtf(v.x*v.x+v.y*v.y+v.z*v.z); }

// ── GNames ────────────────────────────────────────────────────────────────────
struct FNameEntry {
    uint16_t header; // bit0..5 = len, bit6 = wide
    // bytes follow directly after header
};

struct FNamePool {
    uintptr_t base = 0;

    // FNamePool: array of chunk pointers (2MB each), stride 0x20000
    std::string get(uint32_t comparison_index) const {
        if (!base) return "";
        uint32_t block = comparison_index >> 16;
        uint32_t offset = (comparison_index & 0xFFFF) * 2; // each entry header=2 bytes, then data
        uintptr_t chunk = mem::read<uintptr_t>(base + block * 8);
        if (!chunk) return "";
        uint16_t hdr = mem::read<uint16_t>(chunk + offset);
        uint32_t len = hdr >> 6;
        bool wide = hdr & 1;
        if (!len || len > 256) return "";
        if (wide) {
            wchar_t buf[256]{};
            mem::g_NtRVM(mem::g_proc, reinterpret_cast<PVOID>(chunk+offset+2), buf, len*2, nullptr);
            char out[256]{};
            WideCharToMultiByte(CP_UTF8,0,buf,len,out,sizeof(out),nullptr,nullptr);
            return std::string(out);
        }
        char buf[256]{};
        mem::g_NtRVM(mem::g_proc, reinterpret_cast<PVOID>(chunk+offset+2), buf, len, nullptr);
        return std::string(buf, len);
    }
};

// ── UObject offsets ───────────────────────────────────────────────────────────
// Standard UE5 layout — verified against UE 5.1–5.4
namespace OFF {
    // UObject
    constexpr uint32_t OBJ_VFTABLE        = 0x00;
    constexpr uint32_t OBJ_FLAGS          = 0x08;
    constexpr uint32_t OBJ_INDEX          = 0x0C;
    constexpr uint32_t OBJ_CLASS          = 0x10;
    constexpr uint32_t OBJ_NAME           = 0x18; // FName: CompIdx(4) + Number(4)
    constexpr uint32_t OBJ_OUTER          = 0x20;

    // AActor
    constexpr uint32_t ACTOR_ROOTCOMP     = 0x138; // USceneComponent*
    constexpr uint32_t ACTOR_INSTIGATOR   = 0x228;

    // APawn
    constexpr uint32_t PAWN_CONTROLLER    = 0x238;
    constexpr uint32_t PAWN_PLAYERSTATE   = 0x250;

    // ACharacter
    constexpr uint32_t CHAR_MESH          = 0x280; // USkeletalMeshComponent*
    constexpr uint32_t CHAR_MOVCOMP       = 0x288;

    // USceneComponent
    constexpr uint32_t SCENE_TRANSFORM    = 0x11C; // FTransform (relative)
    constexpr uint32_t SCENE_WORLD_TR     = 0x1C0; // FTransform (world) — cached

    // USkeletalMeshComponent
    constexpr uint32_t SKEL_BONES         = 0x5A8; // TArray<FTransform>
    constexpr uint32_t SKEL_BONES_COUNT   = 0x5B8;
    constexpr uint32_t SKEL_COMPONENT_TR  = 0x1C0; // inherited from SceneComponent

    // APlayerController
    constexpr uint32_t PC_CAMERA_MGR      = 0x2F8;
    constexpr uint32_t PC_ACK_PAWN        = 0x2C0; // AcknowledgedPawn
    constexpr uint32_t PC_PLAYER          = 0x280; // UPlayer*
    constexpr uint32_t PC_ROTATION        = 0x340; // control rotation

    // ULocalPlayer
    constexpr uint32_t LP_VIEWPORT        = 0x70;

    // APlayerCameraManager
    constexpr uint32_t CAM_VIEWINFO       = 0x1180; // FMinimalViewInfo — may vary; pattern-verify

    // FMinimalViewInfo
    constexpr uint32_t VIEWINFO_LOC       = 0x00;
    constexpr uint32_t VIEWINFO_ROT       = 0x0C;
    constexpr uint32_t VIEWINFO_FOV       = 0x18;

    // UGameInstance
    constexpr uint32_t GI_LOCAL_PLAYERS   = 0x38; // TArray<ULocalPlayer*>

    // UWorld
    constexpr uint32_t WORLD_GAME_INSTANCE= 0x1B8;
    constexpr uint32_t WORLD_ACTOR_ARRAY  = 0xA0;  // TArray<AActor*>  — persistent level
    constexpr uint32_t WORLD_PERS_LEVEL   = 0x30;  // ULevel*

    // ULevel
    constexpr uint32_t LEVEL_ACTORS       = 0x98;  // TArray<AActor*>
    constexpr uint32_t LEVEL_ACTORS_COUNT = 0xA0;

    // FUObjectArray
    constexpr uint32_t FUOA_OBJECTS       = 0x00;
    constexpr uint32_t FUOA_OBJ_STRIDE    = 0x18;  // sizeof(FUObjectItem)
}

// ── GObjects ──────────────────────────────────────────────────────────────────
struct FUObjectItem {
    uintptr_t object; // 0x00
    int32_t   flags;  // 0x08
    int32_t   index;  // 0x0C
};

class GObjects {
    uintptr_t arr_base = 0; // FUObjectItem* array
    int32_t   count    = 0;
public:
    void init(uintptr_t base) {
        arr_base = mem::read<uintptr_t>(base);
        count    = mem::read<int32_t>(base + 0x14);
    }
    int32_t size() const { return count; }
    uintptr_t get(int32_t idx) const {
        return mem::read<uintptr_t>(arr_base + idx * OFF::FUOA_OBJ_STRIDE);
    }
};

// ── UObject helpers ───────────────────────────────────────────────────────────
struct UObject {
    uintptr_t ptr = 0;
    bool valid() const { return ptr != 0; }
    uintptr_t get_class()     const { return mem::read<uintptr_t>(ptr + OFF::OBJ_CLASS); }
    uint32_t  get_name_idx()  const { return mem::read<uint32_t>(ptr + OFF::OBJ_NAME); }
};

// ── Camera / View ─────────────────────────────────────────────────────────────
struct CameraInfo {
    FVector  location;
    FRotator rotation;
    float    fov = 90.0f;
};

// world_to_screen: returns false if behind camera
inline bool w2s(const FVector& world, FVector2D& screen, const CameraInfo& cam,
                float screen_w, float screen_h)
{
    // Build view matrix from camera
    // Convert rotation to radians
    float yaw   = cam.rotation.yaw   * 0.017453292f;
    float pitch = cam.rotation.pitch * 0.017453292f;
    float roll  = cam.rotation.roll  * 0.017453292f;

    FVector ax_x = { cosf(pitch)*cosf(yaw), cosf(pitch)*sinf(yaw), sinf(pitch) };
    FVector ax_y = {-sinf(roll)*sinf(pitch)*cosf(yaw) - cosf(roll)*sinf(yaw),
                    -sinf(roll)*sinf(pitch)*sinf(yaw) + cosf(roll)*cosf(yaw),
                     sinf(roll)*cosf(pitch)};
    FVector ax_z = { cosf(roll)*sinf(pitch)*cosf(yaw) - sinf(roll)*sinf(yaw),
                     cosf(roll)*sinf(pitch)*sinf(yaw) + sinf(roll)*cosf(yaw),
                    -cosf(roll)*cosf(pitch)};

    FVector delta = vec_sub(world, cam.location);
    float lx = delta.x*ax_x.x + delta.y*ax_x.y + delta.z*ax_x.z;
    float ly = delta.x*ax_y.x + delta.y*ax_y.y + delta.z*ax_y.z;
    float lz = delta.x*ax_z.x + delta.y*ax_z.y + delta.z*ax_z.z;

    if (lx < 1.0f) return false; // behind cam

    float tan_half = tanf(cam.fov * 0.00872664f); // fov/2 in rad
    screen.x = screen_w/2.0f + (ly / (tan_half * lx)) * (screen_w/2.0f);
    screen.y = screen_h/2.0f - (lz / (tan_half * lx)) * (screen_h/2.0f);
    return true;
}

// ── Bone indices for humanoid skeleton ───────────────────────────────────────
namespace Bone {
    constexpr int Head  = 8;
    constexpr int Neck  = 7;
    constexpr int Chest = 5;
    constexpr int Pelvis= 0;
    constexpr int LShoulder = 10; constexpr int LElbow = 11; constexpr int LHand = 12;
    constexpr int RShoulder = 25; constexpr int RElbow = 26; constexpr int RHand = 27;
    constexpr int LHip = 60; constexpr int LKnee = 61; constexpr int LFoot = 62;
    constexpr int RHip = 55; constexpr int RKnee = 56; constexpr int RFoot = 57;
    // FILL: verify indices against ArcRaiders-Win64-Shipping.exe bone dump
}
