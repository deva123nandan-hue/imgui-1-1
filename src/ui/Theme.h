#pragma once
#include "imgui.h"

namespace UI::Theme {

struct FontSet {
    ImFont* regular = nullptr;
    ImFont* bold    = nullptr;
    ImFont* title   = nullptr;
    ImFont* hero    = nullptr;
    ImFont* splash  = nullptr;
    ImFont* caption = nullptr;
    ImFont* mono    = nullptr;
};

inline FontSet Fonts{};

// Core Obsidian-Crimson Palette
inline constexpr ImVec4 BgDarkest      = ImVec4(0.043f, 0.016f, 0.024f, 1.00f); // #0B0406
inline constexpr ImVec4 BgPanel        = ImVec4(0.067f, 0.024f, 0.035f, 0.92f); // #110609
inline constexpr ImVec4 BgCard         = ImVec4(0.094f, 0.031f, 0.047f, 0.85f); // #18080C
inline constexpr ImVec4 BgCardElevated = ImVec4(0.125f, 0.043f, 0.063f, 0.94f); // #200B10

inline constexpr ImVec4 AccentDeep     = ImVec4(0.600f, 0.067f, 0.133f, 1.00f); // #991122
inline constexpr ImVec4 AccentBlue     = ImVec4(0.863f, 0.149f, 0.235f, 1.00f); // #DC263C (Crimson)
inline constexpr ImVec4 AccentBright   = ImVec4(0.976f, 0.243f, 0.345f, 1.00f); // #F93E58 (Neon Scarlet)
inline constexpr ImVec4 AccentGlow     = ImVec4(0.992f, 0.443f, 0.522f, 1.00f); // #FD7185
inline constexpr ImVec4 AccentCyan     = ImVec4(1.000f, 0.333f, 0.267f, 1.00f); // #FF5544
inline constexpr ImVec4 AccentSubtle   = ImVec4(0.863f, 0.149f, 0.235f, 0.18f);

inline constexpr ImVec4 TextPrimary    = ImVec4(0.992f, 0.957f, 0.965f, 1.00f); // #FDF4F6
inline constexpr ImVec4 TextSecondary  = ImVec4(0.761f, 0.620f, 0.651f, 1.00f); // #C29EA6
inline constexpr ImVec4 TextMuted      = ImVec4(0.541f, 0.392f, 0.431f, 1.00f); // #8A646E

inline constexpr ImVec4 BorderSubtle   = ImVec4(0.450f, 0.140f, 0.200f, 0.42f);
inline constexpr ImVec4 BorderGlow     = ImVec4(0.976f, 0.243f, 0.345f, 0.72f);

inline constexpr ImVec4 SuccessGreen   = ImVec4(0.133f, 0.773f, 0.369f, 1.00f); // #22C55E
inline constexpr ImVec4 WarningAmber   = ImVec4(0.961f, 0.620f, 0.043f, 1.00f); // #F59E0B
inline constexpr ImVec4 DangerRed      = ImVec4(0.937f, 0.267f, 0.267f, 1.00f); // #EF4444

void Apply();

} // namespace UI::Theme
