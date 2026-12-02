ARC RAIDERS EXTERNAL CHEAT — BUILD GUIDE
=========================================

DEPENDENCIES
------------
1. ImGui (docking branch):
   git clone https://github.com/ocornut/imgui --branch docking deps/imgui

2. DirectX 11 — included with Windows SDK (VS 2022)

BUILD
-----
1. Open ArcRaidersHack.vcxproj in Visual Studio 2022
2. Set Configuration: Release | x64
3. Build (F7)
   Output: bin\x64\Release\ArcRaidersHack.exe

BEFORE FIRST RUN
----------------
- Launch Arc Raiders first, wait until in-game
- Run ArcRaidersHack.exe as normal user (no admin needed)
- Watch console: pattern scan results printed on attach

IF PATTERNS FAIL (game updated)
---------------------------------
Open src/sdk/offsets.hpp
Re-derive with IDA/x64dbg on ArcRaiders-Win64-Shipping.exe:

  GObjects:  search "FUObjectArray::AllocateUObjectIndex", find the
             LEA or MOV [rip+?] referencing the array

  GNames:    search "FNamePool::Store", find LEA rcx,[rip+?]
             Or: search wide string "None" in .data, find xref

  GWorld:    search "GWorld", or find "Failed to route" string xref
             near a MOV rax,[rip+?]

FILL MARKERS
------------
Search "FILL:" in source for values that need game-specific derivation:
  - Bone indices (src/sdk/ue5.hpp, Bone namespace)
  - Player health/team offsets (src/features/game.hpp, game_off namespace)
  - Loot rarity/extraction offsets (same file)
  - Recoil component offset (src/features/graphics.hpp)
  - Camera viewinfo offset (src/sdk/ue5.hpp, OFF::CAM_VIEWINFO)
  - Aimbot sensitivity (src/features/aimbot.hpp, smooth_move)

HOTKEYS
-------
INSERT  — toggle menu
END     — close cheat
RMB     — aimbot (hold)

FEATURES
--------
[ESP]       Player box, corner-box, skeleton, name, distance, health bar, snapline
[Loot]      Item ESP by rarity (epic/rare/common/ammo), extraction point markers
[Aimbot]    FOV circle, smooth/silent aim, bone selection (head/chest), visible-only
[Graphics]  Remove fog, fullbright, brightness/saturation, FOV override
[Radar]     Mini-map radar, range + size configurable
[Misc]      Stream-proof overlay (WDA_EXCLUDEFROMCAPTURE)
