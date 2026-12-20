#include "Theme.h"

namespace UI::Theme {

void Apply() {
    ImGuiStyle& style = ImGui::GetStyle();

    // Crisp geometry & breathing room
    style.WindowRounding    = 12.0f;
    style.ChildRounding     = 10.0f;
    style.FrameRounding     = 7.0f;
    style.PopupRounding     = 8.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 6.0f;
    style.TabRounding       = 7.0f;

    style.WindowBorderSize  = 1.0f;
    style.ChildBorderSize   = 1.0f;
    style.FrameBorderSize   = 1.0f;
    style.PopupBorderSize   = 1.0f;

    style.WindowPadding     = ImVec2(0.0f, 0.0f);
    style.FramePadding      = ImVec2(12.0f, 8.0f);
    style.ItemSpacing       = ImVec2(10.0f, 9.0f);
    style.ItemInnerSpacing  = ImVec2(8.0f, 6.0f);
    style.ScrollbarSize     = 6.0f;
    style.GrabMinSize       = 10.0f;
    style.AntiAliasedLines  = true;
    style.AntiAliasedFill   = true;

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_Text]                  = TextPrimary;
    colors[ImGuiCol_TextDisabled]          = TextMuted;
    colors[ImGuiCol_WindowBg]              = BgDarkest;
    colors[ImGuiCol_ChildBg]               = BgPanel;
    colors[ImGuiCol_PopupBg]               = BgCardElevated;
    colors[ImGuiCol_Border]                = BorderSubtle;
    colors[ImGuiCol_BorderShadow]          = ImVec4(0.0f, 0.0f, 0.0f, 0.0f);

    colors[ImGuiCol_FrameBg]               = ImVec4(0.110f, 0.039f, 0.059f, 0.95f);
    colors[ImGuiCol_FrameBgHovered]        = ImVec4(0.165f, 0.055f, 0.086f, 1.00f);
    colors[ImGuiCol_FrameBgActive]         = ImVec4(0.215f, 0.070f, 0.110f, 1.00f);

    colors[ImGuiCol_TitleBg]               = BgDarkest;
    colors[ImGuiCol_TitleBgActive]         = BgDarkest;
    colors[ImGuiCol_TitleBgCollapsed]      = BgDarkest;

    colors[ImGuiCol_ScrollbarBg]           = ImVec4(0.043f, 0.016f, 0.024f, 0.30f);
    colors[ImGuiCol_ScrollbarGrab]         = ImVec4(0.550f, 0.150f, 0.220f, 0.60f);
    colors[ImGuiCol_ScrollbarGrabHovered]  = AccentBlue;
    colors[ImGuiCol_ScrollbarGrabActive]   = AccentBright;

    colors[ImGuiCol_CheckMark]             = AccentBright;
    colors[ImGuiCol_SliderGrab]            = AccentBright;
    colors[ImGuiCol_SliderGrabActive]      = AccentGlow;

    colors[ImGuiCol_Button]                = AccentBlue;
    colors[ImGuiCol_ButtonHovered]         = AccentBright;
    colors[ImGuiCol_ButtonActive]          = AccentDeep;

    colors[ImGuiCol_Header]                = AccentSubtle;
    colors[ImGuiCol_HeaderHovered]         = ImVec4(0.863f, 0.149f, 0.235f, 0.28f);
    colors[ImGuiCol_HeaderActive]          = ImVec4(0.863f, 0.149f, 0.235f, 0.44f);

    colors[ImGuiCol_Separator]             = BorderSubtle;
    colors[ImGuiCol_SeparatorHovered]      = AccentBright;
    colors[ImGuiCol_SeparatorActive]       = AccentGlow;

    colors[ImGuiCol_PlotHistogram]         = AccentBright;
    colors[ImGuiCol_TextSelectedBg]        = AccentSubtle;
}

} // namespace UI::Theme
