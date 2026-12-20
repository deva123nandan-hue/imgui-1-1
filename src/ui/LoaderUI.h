#pragma once
#include "TextureGen.h"
#include "../core/ConfigManager.h"
#include "../core/SystemMonitor.h"
#include <array>
#include <d3d11.h>
#include <string>
#include <unordered_map>

namespace UI {

enum class PanelStatus {
    Online,
    Updating,
    Offline
};

struct PanelInfo {
    const char* name;
    const char* charName;
    const char* version;
    const char* modeType;
    const char* category;
    ImU32 accentColor;
    PanelStatus status;
    bool enabled;
    bool stealthMode;
    bool autoInject;
    int profileMode;   // 0: Safe, 1: Balanced, 2: Turbo
    int hotkeyCode;    // Win32 VK code
    float intensity;
    float smoothing;
    bool isRunning;
    bool isPaused;
    float uptimeSec;
};

class LoaderUI {
public:
    LoaderUI();
    void InitSystem(ID3D11Device* device);
    void SetCardTextures(const std::array<CardTexture, 6>& textures);

    // Returns false when the user clicks the Close button
    bool Render(float deltaTime, bool& requestMinimize, bool& isDraggingTitleBar);
    bool IsArcticBlueTheme() const { return m_emberTheme; }

private:
    enum class AppView {
        BootSplash,
        Main
    };

    AppView m_view = AppView::BootSplash;
    float m_bootProgress = 0.0f;
    float m_bootDispProgress = 0.0f;
    float m_viewFade = 1.0f;
    float m_totalTime = 0.0f;
    bool m_emberTheme = false;

    Core::SystemMonitor m_sysMon;
    std::array<CardTexture, 6> m_cardTextures{};
    std::array<PanelInfo, 6> m_panels{};
    int m_selectedPanel = 0;

    // Smooth animation state
    std::unordered_map<std::string, float> m_anim;
    float m_dispCpu = 0.0f;
    float m_dispRam = 0.0f;

    // Side auth, hotkey capture, auto-save & inject overlay
    char m_licenseKey[64] = "";
    bool m_sessionVerified = false;
    bool m_isVerifying = false;
    float m_verifyTimer = 0.0f;
    bool m_configDirty = false;
    float m_saveDebounce = 0.0f;

    bool m_showLaunchOverlay = false;
    float m_launchProgress = 0.0f;
    float m_launchDispProgress = 0.0f;
    float m_overlayAlpha = 0.0f;

    std::string m_toastMessage;
    float m_toastTimer = 0.0f;
    float m_toastAlpha = 0.0f;

    float Smooth(const std::string& key, float target, float speed, float dt);
    static float ExpLerp(float cur, float target, float speed, float dt);
    static ImVec4 LerpColor(const ImVec4& a, const ImVec4& b, float t);

    void ShowToast(const std::string& msg);
    void MarkConfigDirty();
    void SavePersistentConfig();
    void ApplyModePreset(PanelInfo& panel, int mode);

    static bool IsLicenseValid(const char* key);

    void RenderBootSplash(float dt, bool& shouldClose, bool& isDraggingTitleBar);
    void RenderMainPage(float dt, bool& shouldClose, bool& requestMinimize, bool& isDraggingTitleBar);
    void RenderTopBar(float dt, bool& shouldClose, bool& requestMinimize, bool& isDraggingTitleBar);
    void RenderBottomStrip();
    void RenderLaunchOverlay(float dt);
    void RenderToast(const ImVec2& vpPos, const ImVec2& vpSize, float dt);

    bool DrawCircleIconBtn(const char* id, const ImVec2& pos, float radius, ImU32 bgCol, ImU32 hoverCol, float dt);
    bool DrawTogglePill(const char* id, bool* v, const ImVec2& pos, float dt, bool* outChanged = nullptr);

    static void DrawVectorArrow(ImDrawList* dl, const ImVec2& center, bool right, float size, ImU32 col);
    static void DrawCrimsonReactor(ImDrawList* dl, const ImVec2& center, float radius, float time, int alpha = 255);
    static void DrawLightStrokeRect(ImDrawList* dl, const ImVec2& p0, const ImVec2& p1, float time, ImU32 strokeCol, float speed = 0.28f, float thickness = 2.0f);
    static void DrawGlassCard(ImDrawList* dl, const ImVec2& p0, const ImVec2& p1, float rounding, int bgAlpha, bool accent = false, ImU32 accentCol = IM_COL32(249, 62, 88, 195));
    static void DrawSpeakerIcon(ImDrawList* dl, const ImVec2& c, bool muted, ImU32 col);
};

} // namespace UI
