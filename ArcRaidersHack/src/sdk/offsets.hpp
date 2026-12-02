// offsets.hpp — Arc Raiders pattern resolver
// Run once at startup; populates global addresses
// Patterns from UE5.4 — re-verify on each game update
#pragma once
#include "../memory/mem.hpp"
#include <cstdio>

namespace offsets {

inline uintptr_t g_base   = 0;
inline size_t    g_size   = 0;

inline uintptr_t GObjects = 0; // FUObjectArray*
inline uintptr_t GNames   = 0; // FNamePool*
inline uintptr_t GWorld   = 0; // UWorld**

// pattern source: UE5.3/5.4 ArcRaiders-Win64-Shipping (may shift ±bytes on updates)
// re-derive with: strings + IDA/x64dbg searching "FUObjectArray::AllocateUObjectIndex"
inline bool resolve(uintptr_t base, size_t image_size) {
    g_base = base;
    g_size = image_size;

    // GObjects — FUObjectArray::AllocateUObjectIndex references it
    // "48 8B 05 ? ? ? ? 48 8B 0C C8 48 8D 04 D1" → rip-relative → FUObjectArray
    uintptr_t gobj_ref = mem::scan(base, image_size,
        "48 8B 05 ? ? ? ? 48 8B 0C C8 48 8D 04 D1");
    if (!gobj_ref) {
        // fallback: alternate pattern
        gobj_ref = mem::scan(base, image_size,
            "48 03 D8 48 8B 05 ? ? ? ? 48");
        if (gobj_ref) gobj_ref += 3;
    }
    if (gobj_ref) GObjects = mem::rip_rel(gobj_ref, 3, 7);

    // GNames — FNamePool
    // "48 8D 1D ? ? ? ? EB ? 48 8B 1D ? ? ? ?" → first rip-rel
    uintptr_t gnames_ref = mem::scan(base, image_size,
        "48 8D 1D ? ? ? ? EB ? 48 8B 1D");
    if (!gnames_ref) {
        gnames_ref = mem::scan(base, image_size,
            "E8 ? ? ? ? 48 8B ? 48 85 C0 74 ? 48 8D 0D ? ? ? ?");
        if (gnames_ref) {
            // follow call, then find lea rcx,[rip+...]
            // FILL: manual derivation if pattern fails
        }
    }
    if (gnames_ref) GNames = mem::rip_rel(gnames_ref, 3, 7);

    // GWorld
    // "48 8B 1D ? ? ? ? 25 ? ? ? ? 3D" or simpler:
    // "48 8B 05 ? ? ? ? 48 85 C0 74 ? 4C 8B 00"
    uintptr_t gworld_ref = mem::scan(base, image_size,
        "48 8B 1D ? ? ? ? 48 85 DB 74 ? 48 8B 5B");
    if (!gworld_ref)
        gworld_ref = mem::scan(base, image_size,
            "48 8B 05 ? ? ? ? 48 85 C0 74 ? 4C 8B 00");
    if (gworld_ref) GWorld = mem::rip_rel(gworld_ref, 3, 7);

    printf("[offsets] GObjects=%p  GNames=%p  GWorld=%p\n",
        (void*)GObjects, (void*)GNames, (void*)GWorld);
    return GObjects && GNames && GWorld;
}

} // namespace offsets
