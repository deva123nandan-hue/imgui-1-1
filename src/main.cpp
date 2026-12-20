#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "audio/SoundFX.h"
#include "ui/Theme.h"
#include "ui/TextureGen.h"
#include "ui/SilkBackground.h"
#include "ui/LoaderUI.h"

#include <algorithm>
#include <chrono>
#include <d3d11.h>
#include <dwmapi.h>
#include <tchar.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace {
ID3D11Device*            g_pd3dDevice = nullptr;
ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
IDXGISwapChain*          g_pSwapChain = nullptr;
ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer = nullptr;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    if (pBackBuffer) {
        g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
        pBackBuffer->Release();
    }
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };

    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, createDeviceFlags,
        featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
        &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);

    if (res == DXGI_ERROR_UNSUPPORTED) {
        res = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, createDeviceFlags,
            featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain,
            &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    }
    if (res != S_OK) {
        return false;
    }

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) {
        return true;
    }

    switch (msg) {
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) {
            return 0;
        }
        if (g_pd3dDevice != nullptr) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, LOWORD(lParam), HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) {
            return 0;
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    WNDCLASSEXW wc{
        sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L,
        hInstance, nullptr, nullptr, nullptr, nullptr,
        L"ImGuiBlueLoaderClass", nullptr
    };
    RegisterClassExW(&wc);

    constexpr int kWidth = 1020;
    constexpr int kHeight = 700;
    const int screenW = GetSystemMetrics(SM_CXSCREEN);
    const int screenH = GetSystemMetrics(SM_CYSCREEN);

    HWND hwnd = CreateWindowExW(
        WS_EX_APPWINDOW,
        wc.lpszClassName,
        L"AURA XITERS",
        WS_POPUP | WS_VISIBLE,
        (screenW - kWidth) / 2,
        (screenH - kHeight) / 2,
        kWidth,
        kHeight,
        nullptr, nullptr, wc.hInstance, nullptr);

    // Enable Windows 11 rounded corners if supported
    const DWORD cornerPref = 2; // DWMWCP_ROUND
    DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &cornerPref, sizeof(cornerPref));

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    auto loadFont = [&](const char* path, float size) -> ImFont* {
        if (GetFileAttributesA(path) != INVALID_FILE_ATTRIBUTES) {
            return io.Fonts->AddFontFromFileTTF(path, size);
        }
        return nullptr;
    };

    UI::Theme::Fonts.regular = loadFont("C:\\Windows\\Fonts\\segoeui.ttf", 16.5f);
    if (!UI::Theme::Fonts.regular) {
        UI::Theme::Fonts.regular = io.Fonts->AddFontDefault();
    }
    UI::Theme::Fonts.bold    = loadFont("C:\\Windows\\Fonts\\segoeuib.ttf", 17.0f);
    UI::Theme::Fonts.title   = loadFont("C:\\Windows\\Fonts\\segoeuib.ttf", 23.0f);
    UI::Theme::Fonts.hero    = loadFont("C:\\Windows\\Fonts\\segoeuib.ttf", 31.0f);
    UI::Theme::Fonts.splash  = loadFont("C:\\Windows\\Fonts\\segoeuib.ttf", 56.0f);
    UI::Theme::Fonts.caption = loadFont("C:\\Windows\\Fonts\\segoeui.ttf", 13.5f);
    UI::Theme::Fonts.mono    = loadFont("C:\\Windows\\Fonts\\consola.ttf", 14.0f);

    if (!UI::Theme::Fonts.bold)    UI::Theme::Fonts.bold    = UI::Theme::Fonts.regular;
    if (!UI::Theme::Fonts.title)   UI::Theme::Fonts.title   = UI::Theme::Fonts.bold;
    if (!UI::Theme::Fonts.hero)    UI::Theme::Fonts.hero    = UI::Theme::Fonts.title;
    if (!UI::Theme::Fonts.splash)  UI::Theme::Fonts.splash  = UI::Theme::Fonts.hero;
    if (!UI::Theme::Fonts.caption) UI::Theme::Fonts.caption = UI::Theme::Fonts.regular;
    if (!UI::Theme::Fonts.mono)    UI::Theme::Fonts.mono    = UI::Theme::Fonts.regular;

    UI::Theme::Apply();

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    std::array<UI::CardTexture, 6> cardTextures{};
    UI::TextureGen::CreateCardTextures(g_pd3dDevice, cardTextures);

    UI::SilkBackground silkBg;
    silkBg.Init(g_pd3dDevice);

    Audio::SoundFX::Init();
    Audio::SoundFX::PlayStartupChime();

    UI::LoaderUI loaderUI;
    loaderUI.InitSystem(g_pd3dDevice);
    loaderUI.SetCardTextures(cardTextures);
    const auto startTime = std::chrono::steady_clock::now();
    float cursorPresence = 0.0f;
    bool running = true;
    POINT dragStartCursor{};
    RECT dragStartRect{};
    bool wasDragging = false;

    while (running) {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) {
                running = false;
            }
        }
        if (!running) {
            break;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        bool requestMinimize = false;
        bool isDraggingTitleBar = false;
        if (!loaderUI.Render(io.DeltaTime, requestMinimize, isDraggingTitleBar)) {
            running = false;
        }

        if (requestMinimize) {
            ShowWindow(hwnd, SW_MINIMIZE);
        }

        if (isDraggingTitleBar) {
            POINT cursor{};
            GetCursorPos(&cursor);
            if (!wasDragging) {
                dragStartCursor = cursor;
                GetWindowRect(hwnd, &dragStartRect);
                wasDragging = true;
            } else {
                const int dx = cursor.x - dragStartCursor.x;
                const int dy = cursor.y - dragStartCursor.y;
                SetWindowPos(hwnd, nullptr, dragStartRect.left + dx, dragStartRect.top + dy, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
            }
        } else {
            wasDragging = false;
        }

        ImGui::Render();
        RECT clientRect{};
        GetClientRect(hwnd, &clientRect);
        const float cw = static_cast<float>((std::max)(1L, clientRect.right - clientRect.left));
        const float ch = static_cast<float>((std::max)(1L, clientRect.bottom - clientRect.top));

        POINT curPos{};
        GetCursorPos(&curPos);
        ScreenToClient(hwnd, &curPos);
        const bool inside = (curPos.x >= 0 && curPos.x <= clientRect.right && curPos.y >= 0 && curPos.y <= clientRect.bottom);
        const float targetPresence = inside ? 1.0f : 0.0f;
        cursorPresence += (targetPresence - cursorPresence) * (std::min)(1.0f, io.DeltaTime * 8.0f);

        const float mouseNormX = (static_cast<float>(curPos.x) / cw) * 2.0f - 1.0f;
        const float mouseNormY = 1.0f - (static_cast<float>(curPos.y) / ch) * 2.0f;
        const float elapsedSec = std::chrono::duration<float>(std::chrono::steady_clock::now() - startTime).count();

        const float clearColor[4] = { 0.043f, 0.016f, 0.024f, 1.0f };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clearColor);
        silkBg.Render(g_pd3dDeviceContext, cw, ch, elapsedSec, mouseNormX, mouseNormY, cursorPresence, loaderUI.IsArcticBlueTheme());
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0); // VSync
    }

    silkBg.Shutdown();
    UI::TextureGen::ReleaseCardTextures(cardTextures);

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}
