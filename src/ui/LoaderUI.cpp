#include "LoaderUI.h"
#include "Theme.h"
#include "../audio/SoundFX.h"
#include "imgui.h"
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace UI {

namespace {
float Clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
float Lerp(float a, float b, float t) { return a + (b - a) * Clamp01(t); }

ImU32 StatusColor(PanelStatus st, int alpha = 255) {
    switch (st) {
    case PanelStatus::Online:   return IM_COL32(52, 211, 153, alpha);
    case PanelStatus::Updating: return IM_COL32(251, 191, 36, alpha);
    case PanelStatus::Offline:  return IM_COL32(248, 113, 113, alpha);
    }
    return IM_COL32(52, 211, 153, alpha);
}

// Frames tall transparent Free Fire character portraits cleanly from head down
void DrawCharacterPortrait(ImDrawList* dl, const CardTexture& tex, const ImVec2& p0, const ImVec2& p1, ImU32 col, float rounding) {
    if (!tex.srv || tex.size.x <= 0.0f || tex.size.y <= 0.0f) return;
    const float boxW = p1.x - p0.x;
    const float boxH = p1.y - p0.y;
    if (boxW <= 0.0f || boxH <= 0.0f) return;

    const float texAspect = tex.size.x / tex.size.y;
    const float boxAspect = boxW / boxH;

    ImVec2 uv0(0.0f, 0.0f), uv1(1.0f, 1.0f);
    if (texAspect > boxAspect) {
        const float keep = boxAspect / texAspect;
        const float pad = (1.0f - keep) * 0.5f;
        uv0.x = pad;
        uv1.x = 1.0f - pad;
    } else {
        const float keep = texAspect / boxAspect;
        uv0.y = 0.02f; // anchor near head
        uv1.y = (std::min)(1.0f, 0.02f + keep);
    }

    if (rounding > 0.0f) {
        dl->AddImageRounded(reinterpret_cast<ImTextureID>(tex.srv), p0, p1, uv0, uv1, col, rounding);
    } else {
        dl->AddImage(reinterpret_cast<ImTextureID>(tex.srv), p0, p1, uv0, uv1, col);
    }
}

ImVec2 SamplePerimeter(const ImVec2& p0, const ImVec2& p1, float t) {
    t = std::fmod(t, 1.0f);
    if (t < 0.0f) t += 1.0f;
    const float w = p1.x - p0.x;
    const float h = p1.y - p0.y;
    const float perim = 2.0f * (w + h);
    float d = t * perim;
    if (d <= w) return ImVec2(p0.x + d, p0.y);
    d -= w;
    if (d <= h) return ImVec2(p1.x, p0.y + d);
    d -= h;
    if (d <= w) return ImVec2(p1.x - d, p1.y);
    d -= w;
    return ImVec2(p0.x, p1.y - d);
}
} // namespace

float LoaderUI::ExpLerp(float cur, float target, float speed, float dt) {
    const float t = 1.0f - std::exp(-speed * dt);
    return cur + (target - cur) * t;
}

float LoaderUI::Smooth(const std::string& key, float target, float speed, float dt) {
    auto it = m_anim.find(key);
    if (it == m_anim.end()) {
        m_anim[key] = target;
        return target;
    }
    it->second = ExpLerp(it->second, target, speed, dt);
    return it->second;
}

ImVec4 LoaderUI::LerpColor(const ImVec4& a, const ImVec4& b, float t) {
    t = Clamp01(t);
    return ImVec4(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, a.w + (b.w - a.w) * t);
}

LoaderUI::LoaderUI() {
    m_panels = {{
        { "Silent Kill", "ALOK",    "v3.0", "Ghost Vector",  "Precision",  IM_COL32(244, 63, 94, 255),  PanelStatus::Online, true,  true,  true,  1, VK_F4, 68.0f, 34.0f, false, false, 0.0f },
        { "Rapid Kill",  "HAYATO",  "v3.0", "Burst Engine",  "Velocity",   IM_COL32(239, 68, 68, 255),  PanelStatus::Online, false, true,  false, 1, VK_F5, 74.0f, 28.0f, false, false, 0.0f },
        { "Shadow Kill", "KELLY",   "v3.0", "Phantom Core",  "Stealth",    IM_COL32(220, 38, 38, 255),  PanelStatus::Online, false, true,  true,  0, VK_F6, 48.0f, 62.0f, false, false, 0.0f },
        { "Brutal Kill", "ORION",   "v3.0", "Overdrive Max", "Aggressive", IM_COL32(255, 59, 48, 255),  PanelStatus::Online, false, false, true,  2, VK_F7, 92.0f, 14.0f, false, false, 0.0f },
        { "Apex Kill",   "TATSUYA", "v3.0", "Lock Assist",   "Tracking",   IM_COL32(251, 113, 133, 255),PanelStatus::Online, true,  true,  false, 1, VK_F8, 64.0f, 40.0f, false, false, 0.0f },
        { "FPS Boost",   "WUKONG",  "v3.0", "Frame Engine",  "Optimizer",  IM_COL32(249, 115, 22, 255), PanelStatus::Online, true,  true,  true,  0, VK_F9, 78.0f, 24.0f, false, false, 0.0f },
    }};
}

void LoaderUI::InitSystem(ID3D11Device* device) {
    m_sysMon.Init(device);

    Core::AppConfig cfg{};
    if (Core::ConfigManager::Load(cfg)) {
        m_selectedPanel = cfg.selectedPanel;
        m_emberTheme    = cfg.altBlueTheme;
        Audio::SoundFX::SetMuted(cfg.audioMuted);
        if (!cfg.savedLicense.empty()) {
            std::snprintf(m_licenseKey, sizeof(m_licenseKey), "%s", cfg.savedLicense.c_str());
            if (IsLicenseValid(m_licenseKey)) m_sessionVerified = true;
        }
        for (int i = 0; i < 6; ++i) {
            const auto& sp = cfg.panels[static_cast<size_t>(i)];
            auto& dp = m_panels[static_cast<size_t>(i)];
            dp.enabled     = sp.enabled;
            dp.stealthMode = sp.stealthMode;
            dp.autoInject  = sp.autoInject;
            dp.profileMode = sp.profileMode;
            dp.hotkeyCode  = sp.hotkeyCode ? sp.hotkeyCode : (VK_F4 + i);
            dp.intensity   = std::clamp(sp.intensity, 0.0f, 100.0f);
            dp.smoothing   = std::clamp(sp.smoothing, 0.0f, 100.0f);
        }
    }

    m_dispCpu    = m_sysMon.Get().cpuPercent;
    m_dispRam    = m_sysMon.Get().ramPercent;
}

void LoaderUI::MarkConfigDirty() {
    m_configDirty = true;
    m_saveDebounce = 0.55f;
}

void LoaderUI::SavePersistentConfig() {
    m_configDirty = false;
    Core::AppConfig cfg{};
    cfg.selectedPanel = m_selectedPanel;
    cfg.altBlueTheme  = m_emberTheme;
    cfg.audioMuted    = Audio::SoundFX::IsMuted();
    cfg.savedLicense  = m_licenseKey;
    for (int i = 0; i < 6; ++i) {
        const auto& dp = m_panels[static_cast<size_t>(i)];
        auto& sp = cfg.panels[static_cast<size_t>(i)];
        sp.enabled     = dp.enabled;
        sp.stealthMode = dp.stealthMode;
        sp.autoInject  = dp.autoInject;
        sp.profileMode = dp.profileMode;
        sp.hotkeyCode  = dp.hotkeyCode;
        sp.intensity   = dp.intensity;
        sp.smoothing   = dp.smoothing;
    }
    Core::ConfigManager::Save(cfg);
}

void LoaderUI::SetCardTextures(const std::array<CardTexture, 6>& textures) {
    m_cardTextures = textures;
}

void LoaderUI::ShowToast(const std::string& msg) {
    m_toastMessage = msg;
    m_toastTimer = 2.8f;
}

bool LoaderUI::IsLicenseValid(const char* key) {
    if (!key) return false;
    size_t len = 0;
    int alnumCount = 0;
    for (; key[len] != '\0'; ++len) {
        const unsigned char ch = static_cast<unsigned char>(key[len]);
        if (std::isalnum(ch)) ++alnumCount;
        else if (ch != '-' && ch != '_') return false;
    }
    return (len >= 4 && alnumCount >= 3);
}

void LoaderUI::ApplyModePreset(PanelInfo& panel, int mode) {
    panel.profileMode = mode;
    if (mode == 0) { panel.intensity = 35.0f; panel.smoothing = 75.0f; panel.stealthMode = true; }
    else if (mode == 1) { panel.intensity = 65.0f; panel.smoothing = 42.0f; panel.stealthMode = true; }
    else { panel.intensity = 92.0f; panel.smoothing = 14.0f; }
    MarkConfigDirty();
}

void LoaderUI::DrawLightStrokeRect(ImDrawList* dl, const ImVec2& p0, const ImVec2& p1, float time, ImU32 strokeCol, float speed, float thickness) {
    const ImVec4 c = ImGui::ColorConvertU32ToFloat4(strokeCol);
    const float head = std::fmod(time * speed, 1.0f);
    constexpr int trailSteps = 16;
    constexpr float trailSpan = 0.16f;

    for (int i = 0; i < trailSteps; ++i) {
        const float f0 = static_cast<float>(i) / static_cast<float>(trailSteps);
        const float f1 = static_cast<float>(i + 1) / static_cast<float>(trailSteps);
        const ImVec2 a = SamplePerimeter(p0, p1, head - f0 * trailSpan);
        const ImVec2 b = SamplePerimeter(p0, p1, head - f1 * trailSpan);
        if (std::abs(a.x - b.x) + std::abs(a.y - b.y) > 80.0f) continue;

        const float fade = (1.0f - f0) * (1.0f - f0);
        const ImU32 glowCol = ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * fade * 0.45f));
        const ImU32 coreCol = ImGui::ColorConvertFloat4ToU32(ImVec4(
            Lerp(c.x, 1.0f, (1.0f - f0) * 0.65f),
            Lerp(c.y, 0.92f, (1.0f - f0) * 0.55f),
            Lerp(c.z, 0.94f, (1.0f - f0) * 0.55f),
            c.w * fade));
        dl->AddLine(a, b, glowCol, thickness * 3.0f);
        dl->AddLine(a, b, coreCol, thickness);
    }

    const float head2 = std::fmod(head + 0.5f, 1.0f);
    for (int i = 0; i < 10; ++i) {
        const float f0 = static_cast<float>(i) / 10.0f;
        const float f1 = static_cast<float>(i + 1) / 10.0f;
        const ImVec2 a = SamplePerimeter(p0, p1, head2 - f0 * 0.10f);
        const ImVec2 b = SamplePerimeter(p0, p1, head2 - f1 * 0.10f);
        if (std::abs(a.x - b.x) + std::abs(a.y - b.y) > 80.0f) continue;
        const float fade = (1.0f - f0) * (1.0f - f0);
        dl->AddLine(a, b, ImGui::ColorConvertFloat4ToU32(ImVec4(c.x, c.y, c.z, c.w * fade * 0.85f)), thickness);
    }
}

bool LoaderUI::DrawCircleIconBtn(const char* id, const ImVec2& center, float radius, ImU32 bgCol, ImU32 hoverCol, float dt) {
    ImGui::SetCursorScreenPos(ImVec2(center.x - radius, center.y - radius));
    ImGui::InvisibleButton(id, ImVec2(radius * 2.0f, radius * 2.0f));
    const bool hov = ImGui::IsItemHovered(), clk = ImGui::IsItemClicked();
    const float h = Smooth(std::string("cbtn_") + id, hov ? 1.0f : 0.0f, 16.0f, dt);

    ImVec4 c0 = ImGui::ColorConvertU32ToFloat4(bgCol), c1 = ImGui::ColorConvertU32ToFloat4(hoverCol);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddCircleFilled(center, radius + 1.2f * h, ImGui::ColorConvertFloat4ToU32(LerpColor(c0, c1, h)), 28);
    dl->AddCircle(center, radius + 1.2f * h, IM_COL32(253, 113, 133, static_cast<int>(45 + 135 * h)), 28, 1.0f);
    return clk;
}

bool LoaderUI::DrawTogglePill(const char* id, bool* v, const ImVec2& pos, float dt, bool* outChanged) {
    ImGui::SetCursorScreenPos(pos);
    constexpr float w = 40.0f, h = 20.0f, r = 10.0f;
    ImGui::InvisibleButton(id, ImVec2(w, h));
    const bool hov = ImGui::IsItemHovered(), clicked = ImGui::IsItemClicked();
    if (clicked) {
        *v = !*v;
        if (outChanged) *outChanged = true;
        Audio::SoundFX::PlayClick();
    }

    const float anim = Smooth(std::string("tog_") + id, *v ? 1.0f : 0.0f, 16.0f, dt);
    const float hovA = Smooth(std::string("togh_") + id, hov ? 1.0f : 0.0f, 14.0f, dt);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (anim > 0.05f || hovA > 0.05f) {
        dl->AddRectFilled(ImVec2(pos.x - 2.0f, pos.y - 2.0f), ImVec2(pos.x + w + 2.0f, pos.y + h + 2.0f),
                          IM_COL32(249, 62, 88, static_cast<int>(50 * (std::max)(anim, hovA * 0.6f))), r + 2.0f);
    }
    const ImVec4 offCol(0.14f, 0.04f, 0.07f, 0.95f), onCol(0.863f, 0.149f, 0.235f, 1.0f);
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), ImGui::ColorConvertFloat4ToU32(LerpColor(offCol, onCol, anim)), r);
    dl->AddRect(pos, ImVec2(pos.x + w, pos.y + h), IM_COL32(253, 113, 133, static_cast<int>(55 + 140 * anim)), r);
    const float kx = pos.x + r + (w - r * 2.0f) * anim;
    dl->AddCircleFilled(ImVec2(kx, pos.y + r), r - 3.0f, IM_COL32(253, 244, 246, 255), 18);
    return clicked;
}

void LoaderUI::DrawVectorArrow(ImDrawList* dl, const ImVec2& c, bool right, float sz, ImU32 col) {
    const float dir = right ? 1.0f : -1.0f;
    dl->AddLine(ImVec2(c.x - sz * 0.5f, c.y), ImVec2(c.x + sz * 0.5f, c.y), col, 1.6f);
    dl->AddLine(ImVec2(c.x + dir * sz * 0.5f, c.y), ImVec2(c.x + dir * sz * 0.1f, c.y - sz * 0.35f), col, 1.6f);
    dl->AddLine(ImVec2(c.x + dir * sz * 0.5f, c.y), ImVec2(c.x + dir * sz * 0.1f, c.y + sz * 0.35f), col, 1.6f);
}

void LoaderUI::DrawCrimsonReactor(ImDrawList* dl, const ImVec2& center, float radius, float time, int alpha) {
    dl->AddCircleFilled(center, radius * 1.55f, IM_COL32(239, 68, 68, static_cast<int>(alpha * 0.12f)), 32);
    ImVec2 pts[6];
    for (int i = 0; i < 6; ++i) {
        const float a = time * 0.6f + static_cast<float>(i) * (6.283185f / 6.0f);
        pts[i] = ImVec2(center.x + std::cos(a) * radius, center.y + std::sin(a) * radius);
    }
    dl->AddPolyline(pts, 6, IM_COL32(249, 62, 88, alpha), ImDrawFlags_Closed, 2.0f);

    ImVec2 tri[3];
    for (int i = 0; i < 3; ++i) {
        const float a = -time * 1.15f + static_cast<float>(i) * (6.283185f / 3.0f);
        tri[i] = ImVec2(center.x + std::cos(a) * (radius * 0.60f), center.y + std::sin(a) * (radius * 0.60f));
    }
    dl->AddPolyline(tri, 3, IM_COL32(255, 165, 175, alpha), ImDrawFlags_Closed, 1.8f);
    dl->AddCircleFilled(center, radius * 0.18f, IM_COL32(255, 245, 247, alpha), 12);
}

void LoaderUI::DrawGlassCard(ImDrawList* dl, const ImVec2& p0, const ImVec2& p1, float rounding, int bgAlpha, bool accent, ImU32 accentCol) {
    dl->AddRectFilled(p0, p1, IM_COL32(18, 6, 10, bgAlpha), rounding);
    dl->AddRect(p0, p1, accent ? accentCol : IM_COL32(185, 65, 85, 52), rounding, 0, accent ? 1.4f : 1.0f);
    dl->AddLine(ImVec2(p0.x + rounding, p0.y + 1.0f), ImVec2(p1.x - rounding, p0.y + 1.0f),
                IM_COL32(255, 185, 198, accent ? 115 : 42), 1.0f);
}

void LoaderUI::DrawSpeakerIcon(ImDrawList* dl, const ImVec2& c, bool muted, ImU32 col) {
    ImVec2 cone[4] = {
        ImVec2(c.x - 5.0f, c.y - 2.2f), ImVec2(c.x - 1.5f, c.y - 2.2f),
        ImVec2(c.x + 2.0f, c.y - 5.0f), ImVec2(c.x + 2.0f, c.y + 5.0f)
    };
    dl->AddTriangleFilled(cone[0], cone[2], cone[3], col);
    dl->AddRectFilled(ImVec2(c.x - 5.5f, c.y - 2.2f), ImVec2(c.x - 1.5f, c.y + 2.2f), col);
    if (muted) {
        dl->AddLine(ImVec2(c.x + 3.5f, c.y - 3.0f), ImVec2(c.x + 7.5f, c.y + 3.0f), IM_COL32(251, 191, 36, 240), 1.4f);
        dl->AddLine(ImVec2(c.x + 7.5f, c.y - 3.0f), ImVec2(c.x + 3.5f, c.y + 3.0f), IM_COL32(251, 191, 36, 240), 1.4f);
    } else {
        dl->PathArcTo(ImVec2(c.x + 2.5f, c.y), 3.6f, -0.8f, 0.8f, 8);
        dl->PathStroke(col, 0, 1.3f);
        dl->PathArcTo(ImVec2(c.x + 2.5f, c.y), 6.0f, -0.8f, 0.8f, 8);
        dl->PathStroke(col, 0, 1.3f);
    }
}

bool LoaderUI::Render(float deltaTime, bool& requestMinimize, bool& isDraggingTitleBar) {
    const float dt = std::clamp(deltaTime, 0.0001f, 0.05f);
    m_totalTime += dt;
    m_viewFade = ExpLerp(m_viewFade, 1.0f, 11.0f, dt);

    m_sysMon.Update(dt);

    m_dispCpu = ExpLerp(m_dispCpu, m_sysMon.Get().cpuPercent, 6.0f, dt);
    m_dispRam = ExpLerp(m_dispRam, m_sysMon.Get().ramPercent, 6.0f, dt);

    if (m_configDirty) {
        m_saveDebounce -= dt;
        if (m_saveDebounce <= 0.0f) SavePersistentConfig();
    }

    for (auto& p : m_panels) {
        if (p.isRunning && !p.isPaused) p.uptimeSec += dt;
    }

    bool open = true;
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);

    constexpr ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar |
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoBackground;

    ImGui::PushFont(Theme::Fonts.regular);
    ImGui::Begin("##VortexRedRoot", &open, flags);

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 winPos = vp->Pos, winSize = vp->Size;

    dl->AddRectFilledMultiColor(
        winPos, ImVec2(winPos.x + winSize.x, winPos.y + winSize.y),
        IM_COL32(14, 4, 7, 125), IM_COL32(22, 6, 10, 95),
        IM_COL32(10, 3, 5, 160), IM_COL32(10, 3, 5, 160)
    );
    dl->AddRect(winPos, ImVec2(winPos.x + winSize.x, winPos.y + winSize.y), IM_COL32(249, 62, 88, 65), 12.0f, 0, 1.0f);
    DrawLightStrokeRect(dl, ImVec2(winPos.x + 1.0f, winPos.y + 1.0f),
                        ImVec2(winPos.x + winSize.x - 1.0f, winPos.y + winSize.y - 1.0f),
                        m_totalTime, IM_COL32(255, 72, 96, 255), 0.16f, 2.0f);

    bool shouldClose = false;
    if (m_view == AppView::BootSplash) {
        RenderBootSplash(dt, shouldClose, isDraggingTitleBar);
    } else {
        RenderMainPage(dt, shouldClose, requestMinimize, isDraggingTitleBar);
    }

    if (m_showLaunchOverlay || m_overlayAlpha > 0.01f) {
        RenderLaunchOverlay(dt);
    }
    RenderToast(winPos, winSize, dt);

    ImGui::End();
    ImGui::PopFont();
    return !shouldClose;
}

void LoaderUI::RenderBootSplash(float dt, bool& shouldClose, bool& isDraggingTitleBar) {
    m_bootProgress += dt * 0.72f; // Fast snappy boot (~1.4s)
    m_bootDispProgress = ExpLerp(m_bootDispProgress, Clamp01(m_bootProgress), 16.0f, dt);

    if (m_bootProgress >= 1.0f) {
        m_bootProgress = 1.0f;
        Audio::SoundFX::PlayTransition();
        m_view = AppView::Main;
        m_viewFade = 0.0f;
        return;
    }

    const ImVec2 vp = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    const ImVec2 sndC(vp.x + sz.x - 66.0f, vp.y + 28.0f);
    if (DrawCircleIconBtn("##BootSnd", sndC, 13.0f, IM_COL32(28, 8, 14, 190), IM_COL32(220, 38, 38, 200), dt)) {
        Audio::SoundFX::SetMuted(!Audio::SoundFX::IsMuted());
        SavePersistentConfig();
    }
    DrawSpeakerIcon(dl, sndC, Audio::SoundFX::IsMuted(), IM_COL32(253, 224, 230, 240));

    const ImVec2 clsC(vp.x + sz.x - 30.0f, vp.y + 28.0f);
    if (DrawCircleIconBtn("##BootCls", clsC, 13.0f, IM_COL32(28, 8, 14, 190), IM_COL32(239, 68, 68, 235), dt)) {
        shouldClose = true;
    }
    dl->AddLine(ImVec2(clsC.x - 4.0f, clsC.y - 4.0f), ImVec2(clsC.x + 4.0f, clsC.y + 4.0f), IM_COL32(253, 235, 240, 240), 1.5f);
    dl->AddLine(ImVec2(clsC.x + 4.0f, clsC.y - 4.0f), ImVec2(clsC.x - 4.0f, clsC.y + 4.0f), IM_COL32(253, 235, 240, 240), 1.5f);

    ImGui::SetCursorScreenPos(vp);
    ImGui::InvisibleButton("##BootDrag", ImVec2(sz.x - 90.0f, sz.y));
    isDraggingTitleBar = ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left);

    constexpr float cardW = 540.0f, cardH = 340.0f;
    const ImVec2 cp0(vp.x + (sz.x - cardW) * 0.5f, vp.y + (sz.y - cardH) * 0.5f);
    const ImVec2 cp1(cp0.x + cardW, cp0.y + cardH);
    DrawGlassCard(dl, cp0, cp1, 16.0f, 195, true, IM_COL32(249, 62, 88, 150));
    DrawLightStrokeRect(dl, cp0, cp1, m_totalTime, IM_COL32(255, 80, 105, 255), 0.32f, 2.2f);

    const ImVec2 coreC(vp.x + sz.x * 0.5f, cp0.y + 106.0f);
    for (int r = 0; r < 2; ++r) {
        const float phase = std::fmod(m_totalTime * 0.70f + static_cast<float>(r) * 0.5f, 1.0f);
        const float rad = 28.0f + phase * 62.0f;
        dl->AddCircle(coreC, rad, IM_COL32(249, 62, 88, static_cast<int>((1.0f - phase) * 140.0f)), 36, 1.5f);
    }
    DrawCrimsonReactor(dl, coreC, 36.0f, m_totalTime, 255);

    ImGui::PushFont(Theme::Fonts.splash);
    const ImVec2 v1 = ImGui::CalcTextSize("AURA ");
    const ImVec2 v2 = ImGui::CalcTextSize("XITERS");
    const float vx = vp.x + (sz.x - (v1.x + v2.x)) * 0.5f;
    const float vy = cp0.y + 168.0f;
    dl->AddText(ImVec2(vx, vy), IM_COL32(253, 244, 246, 255), "AURA ");
    dl->AddText(ImVec2(vx + v1.x, vy), IM_COL32(249, 62, 88, 255), "XITERS");
    ImGui::PopFont();

    const char* stage = "IGNITING CRIMSON SHADER";
    if (m_bootDispProgress > 0.65f)      stage = "LOADING FREE FIRE CHARACTERS";
    else if (m_bootDispProgress > 0.30f) stage = "VERIFYING HWID & AUDIO";

    ImGui::PushFont(Theme::Fonts.mono);
    const ImVec2 stSz = ImGui::CalcTextSize(stage);
    dl->AddText(ImVec2(vp.x + (sz.x - stSz.x) * 0.5f, cp1.y - 84.0f), IM_COL32(253, 164, 175, 240), stage);
    ImGui::PopFont();

    constexpr float barPad = 42.0f, barH = 6.0f;
    const float barW = cardW - barPad * 2.0f;
    const ImVec2 bar0(cp0.x + barPad, cp1.y - 52.0f), bar1(bar0.x + barW, bar0.y + barH);
    dl->AddRectFilled(bar0, bar1, IM_COL32(42, 12, 20, 210), 3.0f);

    const float eased = m_bootDispProgress * m_bootDispProgress * (3.0f - 2.0f * m_bootDispProgress);
    const float fillW = (std::max)(8.0f, barW * eased);
    dl->AddRectFilledMultiColor(bar0, ImVec2(bar0.x + fillW, bar1.y),
                                IM_COL32(190, 18, 60, 255), IM_COL32(255, 85, 68, 255),
                                IM_COL32(255, 85, 68, 255), IM_COL32(190, 18, 60, 255));
    dl->AddCircleFilled(ImVec2(bar0.x + fillW, bar0.y + barH * 0.5f), 6.5f, IM_COL32(255, 90, 110, 110), 14);
    dl->AddCircleFilled(ImVec2(bar0.x + fillW, bar0.y + barH * 0.5f), 3.0f, IM_COL32(255, 245, 247, 255), 12);

    char pctBuf[48];
    std::snprintf(pctBuf, sizeof(pctBuf), "%d%%  ·  %s", static_cast<int>(m_bootDispProgress * 100.0f), m_sysMon.Get().hwidTag.c_str());
    ImGui::PushFont(Theme::Fonts.mono);
    const ImVec2 pSz = ImGui::CalcTextSize(pctBuf);
    dl->AddText(ImVec2(vp.x + (sz.x - pSz.x) * 0.5f, cp1.y - 34.0f), IM_COL32(245, 205, 215, 225), pctBuf);
    ImGui::PopFont();
}

void LoaderUI::RenderTopBar(float dt, bool& shouldClose, bool& requestMinimize, bool& isDraggingTitleBar) {
    const ImVec2 vp = ImGui::GetWindowPos();
    const float winW = ImGui::GetWindowWidth();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    constexpr float topH = 58.0f;
    const ImVec2 b0(vp.x, vp.y), b1(vp.x + winW, vp.y + topH);
    dl->AddRectFilled(b0, b1, IM_COL32(16, 5, 9, 205), 12.0f, ImDrawFlags_RoundCornersTop);
    dl->AddLine(ImVec2(vp.x + 14.0f, b1.y), ImVec2(vp.x + winW - 14.0f, b1.y), IM_COL32(249, 62, 88, 70), 1.0f);

    DrawCrimsonReactor(dl, ImVec2(vp.x + 32.0f, vp.y + 29.0f), 11.5f, m_totalTime, 255);
    ImGui::PushFont(Theme::Fonts.title);
    dl->AddText(ImVec2(vp.x + 54.0f, vp.y + 16.0f), IM_COL32(253, 244, 246, 255), "AURA");
    const float vw = ImGui::CalcTextSize("AURA ").x;
    dl->AddText(ImVec2(vp.x + 54.0f + vw, vp.y + 16.0f), IM_COL32(249, 62, 88, 255), "XITERS");
    ImGui::PopFont();

    // Live Telemetry Badge
    char telBuf[48];
    std::snprintf(telBuf, sizeof(telBuf), "%.0f FPS · CPU %.0f%% · RAM %.0f%%",
                  ImGui::GetIO().Framerate, m_dispCpu, m_dispRam);
    ImGui::PushFont(Theme::Fonts.caption);
    const float pillW = ImGui::CalcTextSize(telBuf).x + 34.0f;
    const ImVec2 fp0(vp.x + winW - pillW - 156.0f, vp.y + 16.0f);
    DrawGlassCard(dl, fp0, ImVec2(fp0.x + pillW, fp0.y + 26.0f), 13.0f, 185, false);
    dl->AddCircleFilled(ImVec2(fp0.x + 13.0f, fp0.y + 13.0f), 3.2f, IM_COL32(52, 211, 153, 255), 10);
    dl->AddText(ImVec2(fp0.x + 22.0f, fp0.y + 5.0f), IM_COL32(253, 224, 230, 255), telBuf);
    ImGui::PopFont();

    const ImVec2 thmC(vp.x + winW - 134.0f, vp.y + 29.0f);
    if (DrawCircleIconBtn("##TopTheme", thmC, 13.0f, IM_COL32(34, 10, 16, 210), IM_COL32(220, 38, 38, 205), dt)) {
        m_emberTheme = !m_emberTheme;
        Audio::SoundFX::PlayClick();
        SavePersistentConfig();
        ShowToast(m_emberTheme ? "Solar Ember Shader Active" : "Crimson Silk Shader Active");
    }
    dl->AddCircleFilled(thmC, 4.5f, IM_COL32(253, 164, 175, 240), 12);
    dl->AddCircleFilled(ImVec2(thmC.x + 2.2f, thmC.y - 1.5f), 3.4f, IM_COL32(34, 10, 16, 255), 12);

    const ImVec2 sndC(vp.x + winW - 100.0f, vp.y + 29.0f);
    if (DrawCircleIconBtn("##TopSnd", sndC, 13.0f, IM_COL32(34, 10, 16, 210), IM_COL32(220, 38, 38, 205), dt)) {
        Audio::SoundFX::SetMuted(!Audio::SoundFX::IsMuted());
        if (!Audio::SoundFX::IsMuted()) Audio::SoundFX::PlayClick();
        SavePersistentConfig();
        ShowToast(Audio::SoundFX::IsMuted() ? "Audio Muted" : "Audio Enabled");
    }
    DrawSpeakerIcon(dl, sndC, Audio::SoundFX::IsMuted(), IM_COL32(253, 224, 230, 245));

    const ImVec2 minC(vp.x + winW - 66.0f, vp.y + 29.0f);
    if (DrawCircleIconBtn("##TopMin", minC, 13.0f, IM_COL32(34, 10, 16, 210), IM_COL32(220, 38, 38, 205), dt)) {
        Audio::SoundFX::PlayClick();
        requestMinimize = true;
    }
    dl->AddLine(ImVec2(minC.x - 4.5f, minC.y), ImVec2(minC.x + 4.5f, minC.y), IM_COL32(253, 235, 240, 255), 1.4f);

    const ImVec2 clsC(vp.x + winW - 32.0f, vp.y + 29.0f);
    if (DrawCircleIconBtn("##TopCls", clsC, 13.0f, IM_COL32(34, 10, 16, 210), IM_COL32(239, 68, 68, 240), dt)) {
        SavePersistentConfig();
        shouldClose = true;
    }
    dl->AddLine(ImVec2(clsC.x - 4.0f, clsC.y - 4.0f), ImVec2(clsC.x + 4.0f, clsC.y + 4.0f), IM_COL32(253, 235, 240, 255), 1.4f);
    dl->AddLine(ImVec2(clsC.x + 4.0f, clsC.y - 4.0f), ImVec2(clsC.x - 4.0f, clsC.y + 4.0f), IM_COL32(253, 235, 240, 255), 1.4f);

    ImGui::SetCursorScreenPos(b0);
    ImGui::InvisibleButton("##TopDrag", ImVec2(winW - pillW - 170.0f, topH));
    isDraggingTitleBar = ImGui::IsItemActive() && ImGui::IsMouseDragging(ImGuiMouseButton_Left);
}

void LoaderUI::RenderBottomStrip() {
    const ImVec2 vp = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    constexpr float botH = 34.0f;
    const ImVec2 s0(vp.x, vp.y + sz.y - botH), s1(vp.x + sz.x, vp.y + sz.y);
    dl->AddRectFilled(s0, s1, IM_COL32(14, 4, 8, 215), 12.0f, ImDrawFlags_RoundCornersBottom);
    dl->AddLine(ImVec2(vp.x + 14.0f, s0.y), ImVec2(vp.x + sz.x - 14.0f, s0.y), IM_COL32(249, 62, 88, 55), 1.0f);

    const auto& sys = m_sysMon.Get();
    const auto& sel = m_panels[static_cast<size_t>(m_selectedPanel)];

    dl->AddCircleFilled(ImVec2(vp.x + 22.0f, s0.y + 17.0f), 3.6f,
                        m_sessionVerified ? IM_COL32(52, 211, 153, 255) : IM_COL32(251, 191, 36, 255), 10);
    ImGui::PushFont(Theme::Fonts.mono);
    char leftBuf[160];
    std::snprintf(leftBuf, sizeof(leftBuf), "%s  |  %s  |  SELECTED: %s (%s)",
                  m_sessionVerified ? "VERIFIED" : "ENTER KEY", sys.hwidTag.c_str(),
                  sel.name, sel.charName);
    dl->AddText(ImVec2(vp.x + 34.0f, s0.y + 9.0f), IM_COL32(235, 200, 210, 235), leftBuf);

    const ImVec2 rsz = ImGui::CalcTextSize(sys.gpuName.c_str());
    dl->AddText(ImVec2(vp.x + sz.x - rsz.x - 20.0f, s0.y + 9.0f), IM_COL32(253, 164, 175, 220), sys.gpuName.c_str());
    ImGui::PopFont();
}

void LoaderUI::RenderMainPage(float dt, bool& shouldClose, bool& requestMinimize, bool& isDraggingTitleBar) {
    RenderTopBar(dt, shouldClose, requestMinimize, isDraggingTitleBar);
    RenderBottomStrip();

    const ImVec2 vp = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();

    constexpr float topH = 58.0f, botH = 34.0f, pad = 16.0f, gap = 16.0f;
    const ImVec2 origin(vp.x + pad, vp.y + topH + pad);
    const ImVec2 area(sz.x - pad * 2.0f, sz.y - topH - botH - pad * 2.0f);

    PanelInfo& cur = m_panels[static_cast<size_t>(m_selectedPanel)];

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, m_viewFade);

    // =========================================================================
    // LEFT SIDE: Selected Panel -> Enter Key -> Load (Clean & Direct)
    // =========================================================================
    constexpr float leftW = 356.0f;
    const ImVec2 lc0(origin.x, origin.y), lc1(origin.x + leftW, origin.y + area.y);
    DrawGlassCard(dl, lc0, lc1, 14.0f, 198, true, cur.accentColor);
    DrawLightStrokeRect(dl, lc0, lc1, m_totalTime, cur.accentColor, 0.22f, 1.8f);

    // 1. Selected Panel Spotlight
    constexpr float spotH = 216.0f;
    const ImVec2 sp0(lc0.x + 14.0f, lc0.y + 14.0f), sp1(lc1.x - 14.0f, lc0.y + 14.0f + spotH);
    dl->AddRectFilledMultiColor(sp0, sp1,
                                IM_COL32(48, 10, 18, 220), IM_COL32(28, 6, 12, 220),
                                IM_COL32(14, 4, 8, 242), IM_COL32(14, 4, 8, 242));
    dl->AddRect(sp0, sp1, cur.accentColor, 11.0f, 0, 1.2f);

    const CardTexture& selTex = m_cardTextures[static_cast<size_t>(m_selectedPanel)];
    if (selTex.srv) {
        DrawCharacterPortrait(dl, selTex, ImVec2(sp0.x + 8.0f, sp0.y + 6.0f), ImVec2(sp0.x + 138.0f, sp1.y - 4.0f),
                              IM_COL32(255, 255, 255, 255), 8.0f);
    }

    const float infoX = sp0.x + 148.0f;
    ImGui::PushFont(Theme::Fonts.caption);
    dl->AddText(ImVec2(infoX, sp0.y + 20.0f), cur.accentColor, cur.charName);
    ImGui::PopFont();
    ImGui::PushFont(Theme::Fonts.title);
    dl->AddText(ImVec2(infoX, sp0.y + 42.0f), IM_COL32(253, 244, 246, 255), cur.name);
    ImGui::PopFont();
    ImGui::PushFont(Theme::Fonts.caption);
    dl->AddText(ImVec2(infoX, sp0.y + 76.0f), IM_COL32(194, 158, 166, 245), cur.modeType);
    ImGui::PopFont();

    // Status pill inside Spotlight
    const ImVec2 stPos(infoX, sp1.y - 48.0f);
    DrawGlassCard(dl, stPos, ImVec2(stPos.x + 150.0f, stPos.y + 30.0f), 8.0f, 215, cur.isRunning, IM_COL32(52, 211, 153, 220));
    dl->AddCircleFilled(ImVec2(stPos.x + 14.0f, stPos.y + 15.0f), 3.6f,
                        cur.isRunning ? IM_COL32(52, 211, 153, 255) : StatusColor(cur.status), 10);
    ImGui::PushFont(Theme::Fonts.mono);
    dl->AddText(ImVec2(stPos.x + 25.0f, stPos.y + 7.0f),
                cur.isRunning ? IM_COL32(52, 211, 153, 255) : IM_COL32(235, 200, 210, 240),
                cur.isRunning ? "LOADED LIVE" : "READY TO LOAD");
    ImGui::PopFont();

    // 2. Clean Quick Summary Card
    const float infoCardY = sp1.y + 18.0f;
    const ImVec2 ic0(lc0.x + 14.0f, infoCardY), ic1(lc1.x - 14.0f, infoCardY + 132.0f);
    DrawGlassCard(dl, ic0, ic1, 10.0f, 175, false);

    auto drawSpecRow = [&](float y, const char* k, const char* v, ImU32 vCol) {
        ImGui::PushFont(Theme::Fonts.caption);
        dl->AddText(ImVec2(ic0.x + 14.0f, y), IM_COL32(185, 145, 155, 235), k);
        const ImVec2 vsz = ImGui::CalcTextSize(v);
        dl->AddText(ImVec2(ic1.x - 14.0f - vsz.x, y), vCol, v);
        ImGui::PopFont();
    };
    drawSpecRow(ic0.y + 16.0f, "MODULE TYPE",  cur.category,                  IM_COL32(253, 232, 238, 255));
    drawSpecRow(ic0.y + 44.0f, "PROTECTION",   "Kernel Guard · Undetected",   IM_COL32(52, 211, 153, 255));
    drawSpecRow(ic0.y + 72.0f, "BUILD",        cur.version,                   IM_COL32(253, 164, 175, 255));
    drawSpecRow(ic0.y + 100.0f,"HWID",         m_sysMon.Get().hwidTag.c_str(),IM_COL32(235, 200, 210, 240));

    // 3. Direct License Key Input + DEMO + Paste + LOAD Button
    const float licY = lc1.y - 126.0f;
    const bool keyValid = IsLicenseValid(m_licenseKey);
    ImGui::PushFont(Theme::Fonts.caption);
    dl->AddText(ImVec2(lc0.x + 16.0f, licY - 22.0f),
                keyValid ? IM_COL32(52, 211, 153, 255) : IM_COL32(253, 164, 175, 245),
                keyValid ? "KEY READY · CLICK LOAD" : "LICENSE KEY");
    ImGui::PopFont();

    ImGui::SetCursorScreenPos(ImVec2(lc0.x + 14.0f, licY));
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(24, 8, 13, 230));
    ImGui::PushStyleColor(ImGuiCol_Border, keyValid ? IM_COL32(52, 211, 153, 155) : IM_COL32(249, 62, 88, 95));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 9.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12.0f, 10.0f));
    ImGui::SetNextItemWidth(leftW - 122.0f);
    if (ImGui::InputTextWithHint("##SideLic", "Enter License Key...", m_licenseKey, sizeof(m_licenseKey))) {
        m_sessionVerified = IsLicenseValid(m_licenseKey);
        MarkConfigDirty();
    }
    if (ImGui::IsItemClicked()) {
        Audio::SoundFX::PlayClick();
    }
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(2);

    const ImVec2 demoP(lc1.x - 100.0f, licY);
    ImGui::SetCursorScreenPos(demoP);
    ImGui::InvisibleButton("##SideDemo", ImVec2(44.0f, 36.0f));
    if (ImGui::IsItemClicked()) {
        std::snprintf(m_licenseKey, sizeof(m_licenseKey), "VRTX-RED-2026-X99");
        m_sessionVerified = true;
        MarkConfigDirty();
        Audio::SoundFX::PlayClick();
        ShowToast("Demo key filled");
    }
    DrawGlassCard(dl, demoP, ImVec2(demoP.x + 44.0f, demoP.y + 36.0f), 9.0f, 200, ImGui::IsItemHovered());
    ImGui::PushFont(Theme::Fonts.caption);
    dl->AddText(ImVec2(demoP.x + 7.0f, demoP.y + 10.0f), IM_COL32(253, 164, 175, 255), "DEMO");
    ImGui::PopFont();

    const ImVec2 pasteP(lc1.x - 50.0f, licY);
    ImGui::SetCursorScreenPos(pasteP);
    ImGui::InvisibleButton("##SidePaste", ImVec2(36.0f, 36.0f));
    if (ImGui::IsItemClicked()) {
        Audio::SoundFX::PlayClick();
        const char* clip = ImGui::GetClipboardText();
        if (clip && clip[0] != '\0') {
            std::snprintf(m_licenseKey, sizeof(m_licenseKey), "%s", clip);
            m_sessionVerified = IsLicenseValid(m_licenseKey);
            MarkConfigDirty();
            ShowToast("Key pasted");
        } else {
            ShowToast("Clipboard empty");
        }
    }
    DrawGlassCard(dl, pasteP, ImVec2(pasteP.x + 36.0f, pasteP.y + 36.0f), 9.0f, 200, ImGui::IsItemHovered());
    // Clipboard icon
    dl->AddRect(ImVec2(pasteP.x + 12.0f, pasteP.y + 11.0f), ImVec2(pasteP.x + 24.0f, pasteP.y + 26.0f), IM_COL32(253, 210, 220, 240), 2.0f, 0, 1.3f);
    dl->AddRectFilled(ImVec2(pasteP.x + 15.0f, pasteP.y + 9.0f), ImVec2(pasteP.x + 21.0f, pasteP.y + 13.0f), IM_COL32(253, 164, 175, 255), 1.5f);

    const ImVec2 goPos(lc0.x + 14.0f, lc1.y - 66.0f);
    const float goW = leftW - 28.0f;
    ImGui::SetCursorScreenPos(goPos);
    ImGui::InvisibleButton("##SideInject", ImVec2(goW, 50.0f));
    const float goHov = Smooth("side_inj", ImGui::IsItemHovered() ? 1.0f : 0.0f, 15.0f, dt);
    if (ImGui::IsItemClicked() && !m_showLaunchOverlay) {
        Audio::SoundFX::PlayClick();
        if (cur.isRunning) {
            cur.isRunning = false; cur.isPaused = false; cur.uptimeSec = 0.0f;
            ShowToast(std::string(cur.name) + " unloaded");
        } else if (!IsLicenseValid(m_licenseKey)) {
            ShowToast("Pehle key daalo ya DEMO dabao");
        } else {
            m_sessionVerified = true;
            SavePersistentConfig();
            m_showLaunchOverlay = true; m_launchProgress = 0.0f; m_launchDispProgress = 0.0f;
        }
    }

    dl->AddRectFilledMultiColor(
        goPos, ImVec2(goPos.x + goW, goPos.y + 50.0f),
        cur.isRunning ? IM_COL32(153, 27, 27, 240) : IM_COL32(205 + static_cast<int>(45 * goHov), 28 + static_cast<int>(30 * goHov), 54 + static_cast<int>(30 * goHov), 255),
        cur.isRunning ? IM_COL32(185, 28, 28, 240) : IM_COL32(249, 62 + static_cast<int>(25 * goHov), 88 + static_cast<int>(20 * goHov), 255),
        cur.isRunning ? IM_COL32(185, 28, 28, 240) : IM_COL32(249, 62 + static_cast<int>(25 * goHov), 88 + static_cast<int>(20 * goHov), 255),
        cur.isRunning ? IM_COL32(153, 27, 27, 240) : IM_COL32(205 + static_cast<int>(45 * goHov), 28 + static_cast<int>(30 * goHov), 54 + static_cast<int>(30 * goHov), 255)
    );
    if (!cur.isRunning) DrawLightStrokeRect(dl, goPos, ImVec2(goPos.x + goW, goPos.y + 50.0f), m_totalTime, IM_COL32(255, 210, 218, 255), 0.55f, 1.6f);

    ImGui::PushFont(Theme::Fonts.bold);
    std::string btnTxt = cur.isRunning ? (std::string("UNLOAD ") + cur.name)
                                       : (std::string("LOAD ") + cur.name);
    for (auto& ch : btnTxt) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    const ImVec2 bsz = ImGui::CalcTextSize(btnTxt.c_str());
    dl->AddText(ImVec2(goPos.x + (goW - bsz.x) * 0.5f, goPos.y + 16.0f), IM_COL32(255, 255, 255, 255), btnTxt.c_str());
    ImGui::PopFont();

    // =========================================================================
    // RIGHT SIDE: 3x2 Tall Portrait Free Fire Character Panel Cards
    // =========================================================================
    const float rightX = lc1.x + gap;
    const float rightW = area.x - leftW - gap;
    const float cardW = (rightW - gap * 2.0f) / 3.0f;
    const float cardH = (area.y - gap) / 2.0f;

    for (int i = 0; i < 6; ++i) {
        const auto& pi = m_panels[static_cast<size_t>(i)];
        const int row = i / 3, col = i % 3;
        const ImVec2 baseP0(rightX + static_cast<float>(col) * (cardW + gap),
                            origin.y + static_cast<float>(row) * (cardH + gap));

        ImGui::SetCursorScreenPos(baseP0);
        ImGui::InvisibleButton((std::string("##FFCard_") + std::to_string(i)).c_str(), ImVec2(cardW, cardH));
        const bool hov = ImGui::IsItemHovered();
        const bool sel = (i == m_selectedPanel);
        if (ImGui::IsItemClicked()) {
            Audio::SoundFX::PlayClick();
            if (!sel) {
                m_selectedPanel = i;
                MarkConfigDirty();
            }
        }

        const float h = Smooth("ffcard_" + std::to_string(i), (hov || sel) ? 1.0f : 0.0f, 15.0f, dt);
        const ImVec2 p0(baseP0.x, baseP0.y - 4.0f * h);
        const ImVec2 p1(baseP0.x + cardW, baseP0.y + cardH - 4.0f * h);

        // Rich dark crimson gradient backdrop inside each character card
        dl->AddRectFilledMultiColor(
            p0, p1,
            IM_COL32(34, 8, 15, 215), IM_COL32(52, 12, 22, 215),
            IM_COL32(16, 4, 8, 240),  IM_COL32(16, 4, 8, 240)
        );
        // Soft radial aura behind the character PNG
        const ImVec2 auraC(p0.x + cardW * 0.5f, p0.y + cardH * 0.42f);
        dl->AddCircleFilled(auraC, cardW * 0.36f, IM_COL32(249, 62, 88, static_cast<int>(28 + 38 * h)), 28);

        const CardTexture& tex = m_cardTextures[static_cast<size_t>(i)];
        if (tex.srv) {
            DrawCharacterPortrait(dl, tex,
                                  ImVec2(p0.x + 8.0f, p0.y + 24.0f),
                                  ImVec2(p1.x - 8.0f, p1.y - 40.0f),
                                  IM_COL32(255, 255, 255, static_cast<int>(220 + 35 * h)), 8.0f);
        }

        // Bottom dark scrim for clean panel title
        dl->AddRectFilledMultiColor(
            ImVec2(p0.x, p1.y - 78.0f), p1,
            IM_COL32(14, 4, 8, 0), IM_COL32(14, 4, 8, 0),
            IM_COL32(12, 3, 6, 242), IM_COL32(12, 3, 6, 242)
        );
        dl->AddRect(p0, p1,
                    pi.isRunning ? IM_COL32(52, 211, 153, 245) : (sel ? pi.accentColor : IM_COL32(249, 62, 88, static_cast<int>(55 + 160 * h))),
                    13.0f, 0, (sel || pi.isRunning) ? 1.8f : 1.0f);

        if (sel || hov) {
            DrawLightStrokeRect(dl, p0, p1, m_totalTime + static_cast<float>(i) * 0.2f, pi.accentColor, 0.35f, 1.8f);
        }

        // Top badge: Character Name (+ LOADED badge when active)
        ImGui::PushFont(Theme::Fonts.caption);
        const float cw = ImGui::CalcTextSize(pi.charName).x + 16.0f;
        DrawGlassCard(dl, ImVec2(p0.x + 10.0f, p0.y + 10.0f), ImVec2(p0.x + 10.0f + cw, p0.y + 28.0f), 8.0f, 200, false);
        dl->AddText(ImVec2(p0.x + 18.0f, p0.y + 11.0f), IM_COL32(253, 185, 198, 255), pi.charName);

        if (pi.isRunning) {
            const float aw = ImGui::CalcTextSize("LOADED").x + 14.0f;
            DrawGlassCard(dl, ImVec2(p1.x - 10.0f - aw, p0.y + 10.0f), ImVec2(p1.x - 10.0f, p0.y + 28.0f), 8.0f, 200, true, IM_COL32(52, 211, 153, 220));
            dl->AddText(ImVec2(p1.x - 10.0f - aw + 7.0f, p0.y + 11.0f), IM_COL32(52, 211, 153, 255), "LOADED");
        }
        ImGui::PopFont();

        // Bottom Panel Name & Subtitle
        dl->AddCircleFilled(ImVec2(p0.x + 16.0f, p1.y - 38.0f), 3.6f,
                            pi.isRunning ? IM_COL32(52, 211, 153, 255) : StatusColor(pi.status), 10);
        ImGui::PushFont(Theme::Fonts.bold);
        dl->AddText(ImVec2(p0.x + 26.0f, p1.y - 47.0f), IM_COL32(253, 244, 246, 255), pi.name);
        ImGui::PopFont();

        ImGui::PushFont(Theme::Fonts.caption);
        dl->AddText(ImVec2(p0.x + 16.0f, p1.y - 24.0f), IM_COL32(194, 158, 166, 235),
                    pi.isRunning ? "RUNNING LIVE" : pi.modeType);
        ImGui::PopFont();
    }

    ImGui::PopStyleVar();
}

void LoaderUI::RenderLaunchOverlay(float dt) {
    m_overlayAlpha = ExpLerp(m_overlayAlpha, m_showLaunchOverlay ? 1.0f : 0.0f, 16.0f, dt);
    if (!m_showLaunchOverlay && m_overlayAlpha < 0.02f) return;

    if (m_showLaunchOverlay) {
        m_launchProgress += dt * 0.48f;
        m_launchDispProgress = ExpLerp(m_launchDispProgress, Clamp01(m_launchProgress), 14.0f, dt);
        if (m_launchProgress >= 1.0f) {
            m_showLaunchOverlay = false;
            m_launchProgress = 0.0f;
            auto& p = m_panels[static_cast<size_t>(m_selectedPanel)];
            p.isRunning = true; p.isPaused = false; p.enabled = true; p.uptimeSec = 0.0f;
            SavePersistentConfig();
            Audio::SoundFX::PlaySuccess();
            ShowToast(std::string(p.name) + " (" + p.charName + ") INJECTED!");
        }
    }

    const ImVec2 vp = ImGui::GetWindowPos(), sz = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetForegroundDrawList();
    const int a = static_cast<int>(255 * m_overlayAlpha);

    dl->AddRectFilled(vp, ImVec2(vp.x + sz.x, vp.y + sz.y), IM_COL32(10, 3, 5, static_cast<int>(205 * m_overlayAlpha)));

    constexpr float cardW = 460.0f, cardH = 148.0f;
    const ImVec2 cp(vp.x + (sz.x - cardW) * 0.5f, vp.y + (sz.y - cardH) * 0.5f);
    const ImVec2 cp1(cp.x + cardW, cp.y + cardH);
    DrawGlassCard(dl, cp, cp1, 14.0f, static_cast<int>(238 * m_overlayAlpha), true, IM_COL32(249, 62, 88, a));
    DrawLightStrokeRect(dl, cp, cp1, m_totalTime, IM_COL32(255, 85, 105, a), 0.45f, 2.0f);

    const float stepX[3] = { cp.x + 76.0f, cp.x + cardW * 0.5f, cp1.x - 76.0f };
    const float trackY = cp.y + 90.0f;
    const char* labels[3] = { "Checking Key", "Loading", "Loaded" };

    dl->AddLine(ImVec2(stepX[0], trackY), ImVec2(stepX[2], trackY), IM_COL32(55, 18, 28, a), 3.0f);
    dl->AddLine(ImVec2(stepX[0], trackY), ImVec2(stepX[0] + (stepX[2] - stepX[0]) * m_launchDispProgress, trackY),
                IM_COL32(249, 62, 88, a), 3.5f);

    const int curStep = (m_launchDispProgress < 0.36f) ? 0 : (m_launchDispProgress < 0.78f ? 1 : 2);
    const float pulse = 0.5f + 0.5f * std::sin(m_totalTime * 6.0f);

    for (int i = 0; i < 3; ++i) {
        const bool reached = (i <= curStep), active = (i == curStep);
        ImGui::PushFont(Theme::Fonts.caption);
        const ImVec2 lsz = ImGui::CalcTextSize(labels[i]);
        dl->AddText(ImVec2(stepX[i] - lsz.x * 0.5f, cp.y + 40.0f),
                    reached ? IM_COL32(253, 244, 246, a) : IM_COL32(160, 120, 130, a), labels[i]);
        ImGui::PopFont();

        if (active) {
            dl->AddCircleFilled(ImVec2(stepX[i], trackY), 11.0f + 3.0f * pulse, IM_COL32(249, 62, 88, static_cast<int>(80 * m_overlayAlpha)), 20);
            dl->AddCircleFilled(ImVec2(stepX[i], trackY), 7.5f, IM_COL32(253, 244, 246, a), 20);
            dl->AddCircle(ImVec2(stepX[i], trackY), 7.5f, IM_COL32(249, 62, 88, a), 20, 2.0f);
        } else if (reached) {
            dl->AddCircleFilled(ImVec2(stepX[i], trackY), 6.5f, IM_COL32(255, 110, 130, a), 16);
        } else {
            dl->AddCircleFilled(ImVec2(stepX[i], trackY), 6.0f, IM_COL32(38, 12, 20, a), 16);
        }
    }

    const char* subMsg = "Verifying license key & HWID...";
    if (curStep == 1) subMsg = "Loading selected panel...";
    else if (curStep == 2) subMsg = "Panel loaded successfully!";

    ImGui::PushFont(Theme::Fonts.caption);
    const ImVec2 smSz = ImGui::CalcTextSize(subMsg);
    dl->AddText(ImVec2(vp.x + (sz.x - smSz.x) * 0.5f, cp1.y - 30.0f), IM_COL32(253, 185, 198, a), subMsg);
    ImGui::PopFont();
}

void LoaderUI::RenderToast(const ImVec2& vpPos, const ImVec2& vpSize, float dt) {
    if (m_toastTimer > 0.0f) m_toastTimer -= dt;
    const float targetA = (m_toastTimer > 0.0f && !m_toastMessage.empty()) ? 1.0f : 0.0f;
    m_toastAlpha = ExpLerp(m_toastAlpha, targetA, 14.0f, dt);
    if (m_toastAlpha < 0.02f || m_toastMessage.empty()) return;

    ImDrawList* dl = ImGui::GetForegroundDrawList();
    ImGui::PushFont(Theme::Fonts.regular);
    const ImVec2 txtSz = ImGui::CalcTextSize(m_toastMessage.c_str());
    const float boxW = txtSz.x + 48.0f;
    constexpr float boxH = 38.0f;

    const float slide = (1.0f - m_toastAlpha) * 14.0f;
    const ImVec2 p(vpPos.x + vpSize.x - boxW - 22.0f, vpPos.y + vpSize.y - boxH - 44.0f + slide);
    const int a = static_cast<int>(255 * m_toastAlpha);
    dl->AddRectFilled(p, ImVec2(p.x + boxW, p.y + boxH), IM_COL32(24, 7, 12, static_cast<int>(235 * m_toastAlpha)), 10.0f);
    dl->AddRect(p, ImVec2(p.x + boxW, p.y + boxH), IM_COL32(249, 62, 88, static_cast<int>(195 * m_toastAlpha)), 10.0f);
    dl->AddCircleFilled(ImVec2(p.x + 18.0f, p.y + boxH * 0.5f), 4.0f, IM_COL32(52, 211, 153, a), 12);
    dl->AddText(ImVec2(p.x + 30.0f, p.y + (boxH - txtSz.y) * 0.5f), IM_COL32(253, 244, 246, a), m_toastMessage.c_str());
    ImGui::PopFont();
}

} // namespace UI
