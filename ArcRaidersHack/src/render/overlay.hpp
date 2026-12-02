// overlay.hpp — DX11 transparent overlay window
// Creates a layered WS_EX_TOOLWINDOW window on top of the game
// Stream-proof via SetWindowDisplayAffinity(WDA_EXCLUDEFROMCAPTURE)
#pragma once
#include <d3d11.h>
#include <dxgi.h>
#include <Windows.h>
#include <string>
#include "../features/config.hpp"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

namespace overlay {

inline HWND               g_hwnd    = nullptr;
inline HWND               g_target  = nullptr; // game window
inline ID3D11Device*      g_device  = nullptr;
inline ID3D11DeviceContext* g_ctx   = nullptr;
inline IDXGISwapChain*    g_swap    = nullptr;
inline ID3D11RenderTargetView* g_rtv= nullptr;
inline int g_width  = 1920;
inline int g_height = 1080;

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

inline HWND find_game_window() {
    // Arc Raiders window class — FILL if different
    HWND h = FindWindowA(nullptr, "Arc Raiders");
    if (!h) h = FindWindowA("UnrealWindow", nullptr);
    return h;
}

inline bool create_overlay() {
    g_target = find_game_window();
    if (!g_target) return false;

    RECT rc{};
    GetWindowRect(g_target, &rc);
    g_width  = rc.right  - rc.left;
    g_height = rc.bottom - rc.top;

    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc   = wnd_proc;
    wc.hInstance     = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"AROverlay";
    RegisterClassExW(&wc);

    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TRANSPARENT | WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"AROverlay", L"",
        WS_POPUP,
        rc.left, rc.top, g_width, g_height,
        nullptr, nullptr, wc.hInstance, nullptr);

    if (!g_hwnd) return false;

    SetLayeredWindowAttributes(g_hwnd, RGB(0,0,0), 0, LWA_COLORKEY);
    ShowWindow(g_hwnd, SW_SHOW);

    // stream-proof: hides overlay from capture / screenshots
    if (g_cfg.stream_proof)
        SetWindowDisplayAffinity(g_hwnd, 0x11); // WDA_EXCLUDEFROMCAPTURE

    // ── DX11 init ──────────────────────────────────────────────────────────
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount        = 2;
    sd.BufferDesc.Width   = g_width;
    sd.BufferDesc.Height  = g_height;
    sd.BufferDesc.Format  = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 0;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage        = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow       = g_hwnd;
    sd.SampleDesc.Count   = 1;
    sd.Windowed           = TRUE;
    sd.SwapEffect         = DXGI_SWAP_EFFECT_FLIP_DISCARD;

    D3D_FEATURE_LEVEL fl = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        &fl, 1, D3D11_SDK_VERSION,
        &sd, &g_swap, &g_device, nullptr, &g_ctx)))
        return false;

    ID3D11Texture2D* back = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    g_device->CreateRenderTargetView(back, nullptr, &g_rtv);
    back->Release();
    return true;
}

inline void resize() {
    if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
    g_swap->ResizeBuffers(0, g_width, g_height, DXGI_FORMAT_UNKNOWN, 0);
    ID3D11Texture2D* back = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&back));
    g_device->CreateRenderTargetView(back, nullptr, &g_rtv);
    back->Release();
}

// toggle input pass-through: transparent (render-only) ↔ input-active (menu)
inline void set_clickthrough(bool clickthrough) {
    LONG ex = GetWindowLongW(g_hwnd, GWL_EXSTYLE);
    if (clickthrough)
        SetWindowLongW(g_hwnd, GWL_EXSTYLE, ex |  WS_EX_TRANSPARENT);
    else
        SetWindowLongW(g_hwnd, GWL_EXSTYLE, ex & ~WS_EX_TRANSPARENT);
}

// re-align overlay with game window (handle game window move/resize)
inline void sync_position() {
    if (!g_target) return;
    RECT rc{};
    GetWindowRect(g_target, &rc);
    int nw = rc.right - rc.left;
    int nh = rc.bottom - rc.top;
    SetWindowPos(g_hwnd, HWND_TOPMOST, rc.left, rc.top, nw, nh, SWP_NOACTIVATE);
    if (nw != g_width || nh != g_height) {
        g_width = nw; g_height = nh;
        resize();
    }
}

inline void begin_frame() {
    float clear[4] = {0,0,0,0};
    g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
    g_ctx->ClearRenderTargetView(g_rtv, clear);
}

inline void end_frame() {
    g_swap->Present(0, 0);
}

inline void shutdown() {
    if (g_rtv)   { g_rtv->Release();   g_rtv   = nullptr; }
    if (g_swap)  { g_swap->Release();  g_swap  = nullptr; }
    if (g_ctx)   { g_ctx->Release();   g_ctx   = nullptr; }
    if (g_device){ g_device->Release(); g_device= nullptr; }
    if (g_hwnd)  { DestroyWindow(g_hwnd); g_hwnd = nullptr; }
}

LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_DESTROY) PostQuitMessage(0);
    return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace overlay
