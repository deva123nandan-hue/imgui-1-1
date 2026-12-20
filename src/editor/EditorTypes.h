#pragma once
#include "imgui.h"
#include <string>
#include <vector>

namespace Editor {

enum class WidgetType {
    TextBox,
    Button,
    TabBar,
    Image,
    EmbeddedText
};

enum class ExportBackend {
    DX11,
    DX9
};

struct TabItemData {
    std::string label = "Tab";
    bool isStreamed = false;
    std::string iconTag = "[IMG]";
    std::string content = "Tab content goes here.";
};

struct UIWidget {
    int id = 0;
    WidgetType type = WidgetType::Button;
    std::string name = "Widget";
    std::string text = "Sample Text";
    std::string placeholder = "Enter text...";

    // Typography & Scaling
    int fontIndex = 0;       // 0: Default, 1: Bold/Large, 2: Monospace
    float fontSize = 16.0f;
    float scale = 1.0f;
    ImVec4 textColor = ImVec4(0.95f, 0.96f, 0.99f, 1.0f);

    // Frame & Border
    ImVec4 frameColor = ImVec4(0.14f, 0.38f, 0.92f, 1.0f);
    ImVec4 borderColor = ImVec4(0.38f, 0.65f, 0.98f, 0.85f);
    bool enableBorder = true;
    float borderSize = 1.0f;

    // Image / Embedded Image
    ImVec2 imageSize = ImVec2(64.0f, 64.0f);
    bool embedImageInText = true;
    std::string imageLabel = "icon_01";

    // TabBar
    std::vector<TabItemData> tabs;
};

} // namespace Editor
