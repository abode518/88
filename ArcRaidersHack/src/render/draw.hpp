// draw.hpp — ImGui draw helpers (boxes, skeletons, text, radar)
#pragma once
#include <imgui.h>
#include "../sdk/ue5.hpp"
#include "../features/game.hpp"
#include "../features/config.hpp"

namespace draw {

inline ImU32 to_u32(const ImVec4& c) { return ImGui::ColorConvertFloat4ToU32(c); }

// ── 2D box from head/feet screen positions ────────────────────────────────────
inline void box(ImDrawList* dl, const FVector2D& head, const FVector2D& feet, const ImVec4& col, float thicc=1.5f) {
    float h = fabsf(feet.y - head.y);
    float w = h * 0.4f;
    float cx = head.x;
    float top = min(head.y, feet.y);
    ImVec2 tl{cx - w/2, top};
    ImVec2 br{cx + w/2, top + h};
    dl->AddRect(tl, br, to_u32(col), 0, 0, thicc);
    // corner-box style
    float cs = w * 0.25f;
    ImU32 cc = to_u32(col);
    // top-left
    dl->AddLine({tl.x, tl.y}, {tl.x+cs, tl.y}, cc, thicc+0.5f);
    dl->AddLine({tl.x, tl.y}, {tl.x, tl.y+cs}, cc, thicc+0.5f);
    // top-right
    dl->AddLine({br.x, tl.y}, {br.x-cs, tl.y}, cc, thicc+0.5f);
    dl->AddLine({br.x, tl.y}, {br.x, tl.y+cs}, cc, thicc+0.5f);
    // bottom-left
    dl->AddLine({tl.x, br.y}, {tl.x+cs, br.y}, cc, thicc+0.5f);
    dl->AddLine({tl.x, br.y}, {tl.x, br.y-cs}, cc, thicc+0.5f);
    // bottom-right
    dl->AddLine({br.x, br.y}, {br.x-cs, br.y}, cc, thicc+0.5f);
    dl->AddLine({br.x, br.y}, {br.x, br.y-cs}, cc, thicc+0.5f);
}

// ── health bar (left side of box) ────────────────────────────────────────────
inline void health_bar(ImDrawList* dl, const FVector2D& head, const FVector2D& feet, float hp, float maxhp) {
    float h = fabsf(feet.y - head.y);
    float w = h * 0.4f;
    float top = min(head.y, feet.y);
    float cx = head.x;
    float bar_x = cx - w/2 - 6;
    float pct = (maxhp > 0) ? (hp / maxhp) : 1.0f;
    pct = max(0.0f, min(1.0f, pct));
    float filled = h * pct;
    // background
    dl->AddRectFilled({bar_x-2, top}, {bar_x, top+h}, IM_COL32(0,0,0,180));
    // hp fill: green→red gradient
    ImU32 col = IM_COL32((int)((1-pct)*255), (int)(pct*220), 30, 255);
    dl->AddRectFilled({bar_x-2, top+h-filled}, {bar_x, top+h}, col);
}

// ── skeleton ─────────────────────────────────────────────────────────────────
struct BoneEdge { int a, b; };
// bone index order: 0=head,1=neck,2=chest,3=pelvis,4=lsh,5=lelbow,6=lhand,7=rsh,8=relbow,9=rhand,
//                   10=lhip,11=lknee,12=lfoot,13=rhip,14=rknee
static constexpr BoneEdge EDGES[] = {
    {0,1},{1,2},{2,3},         // spine
    {2,4},{4,5},{5,6},         // left arm
    {2,7},{7,8},{8,9},         // right arm
    {3,10},{10,11},{11,12},    // left leg
    {3,13},{13,14}             // right leg
};

inline void skeleton(ImDrawList* dl, const PlayerEntry& p,
                     const CameraInfo& cam, float sw, float sh, const ImVec4& col)
{
    std::array<FVector2D,15> scr{};
    std::array<bool,15> vis{};
    for (int i = 0; i < 15; ++i)
        vis[i] = w2s(p.bone_ws[i], scr[i], cam, sw, sh);

    ImU32 c = to_u32(col);
    for (auto& e : EDGES) {
        if (vis[e.a] && vis[e.b])
            dl->AddLine({scr[e.a].x,scr[e.a].y},{scr[e.b].x,scr[e.b].y}, c, 1.2f);
    }
}

// ── centered text with shadow ─────────────────────────────────────────────────
inline void text_centered(ImDrawList* dl, float x, float y, ImU32 col, const char* fmt, ...) {
    char buf[256];
    va_list args; va_start(args, fmt); vsnprintf(buf, sizeof(buf), fmt, args); va_end(args);
    ImVec2 sz = ImGui::CalcTextSize(buf);
    dl->AddText({x - sz.x/2 + 1, y + 1}, IM_COL32(0,0,0,200), buf); // shadow
    dl->AddText({x - sz.x/2,     y    }, col,                   buf);
}

// ── snapline ─────────────────────────────────────────────────────────────────
inline void snapline(ImDrawList* dl, float cx, float cy, float tx, float ty, ImU32 col) {
    dl->AddLine({cx, cy}, {tx, ty}, col, 1.0f);
}

// ── radar ─────────────────────────────────────────────────────────────────────
inline void radar(ImDrawList* dl, const GameState& st) {
    if (!g_cfg.radar_enabled) return;
    float rx = g_cfg.radar_pos.x;
    float ry = g_cfg.radar_pos.y;
    float rs = g_cfg.radar_size;
    float cx = rx + rs/2;
    float cy = ry + rs/2;

    // background
    dl->AddRectFilled({rx,ry},{rx+rs,ry+rs}, IM_COL32(0,0,0,160), 4.0f);
    dl->AddRect({rx,ry},{rx+rs,ry+rs}, IM_COL32(80,80,80,200), 4.0f, 0, 1.5f);
    // crosshairs
    dl->AddLine({cx,ry+2},{cx,ry+rs-2}, IM_COL32(50,50,50,150), 1.0f);
    dl->AddLine({rx+2,cy},{rx+rs-2,cy}, IM_COL32(50,50,50,150), 1.0f);
    // range circle
    dl->AddCircle({cx,cy}, rs/2-4, IM_COL32(50,50,50,150), 64, 1.0f);

    // local player dot
    dl->AddCircleFilled({cx,cy}, 3.0f, IM_COL32(255,255,255,255));

    float scale = (rs/2) / g_cfg.radar_range;
    float cam_yaw = st.camera.rotation.yaw * 0.017453292f;

    for (auto& p : st.players) {
        if (p.is_local) continue;
        FVector delta = vec_sub(p.root_ws, st.camera.location);
        // rotate to camera-relative
        float rx2 =  delta.x * cosf(-cam_yaw) - delta.y * sinf(-cam_yaw);
        float ry2 =  delta.x * sinf(-cam_yaw) + delta.y * cosf(-cam_yaw);
        float px = cx + ry2 * scale;
        float py = cy - rx2 * scale;
        // clamp to circle
        float dx = px-cx, dy = py-cy;
        float d = sqrtf(dx*dx+dy*dy);
        float rmax = rs/2 - 5;
        if (d > rmax) { px = cx + dx/d*rmax; py = cy + dy/d*rmax; }
        dl->AddCircleFilled({px,py}, 4.0f, IM_COL32(255,60,60,255));
    }
}

// ── FOV circle ───────────────────────────────────────────────────────────────
inline void fov_circle(ImDrawList* dl, float sw, float sh) {
    if (!g_cfg.aim_enabled || !g_cfg.aim_draw_fov) return;
    float cx = sw/2, cy = sh/2;
    float rad = tanf(g_cfg.aim_fov * 0.00872664f) * (sh/2) / tanf(g_cfg.camera.fov * 0.00872664f) * 1000.0f;
    // simplification: use pixel radius estimate
    float r = g_cfg.aim_fov * (sh / g_cfg.camera.fov);
    dl->AddCircle({cx,cy}, r, to_u32(g_cfg.col_fov_circle), 64, 1.0f);
}

} // namespace draw
