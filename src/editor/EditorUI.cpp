#include "EditorUI.h"
#include "CodeExporter.h"
#include "imgui.h"
#include <algorithm>
#include <cstring>

namespace Editor {

EditorUI::EditorUI() {
    AddWidget(WidgetType::EmbeddedText);
    AddWidget(WidgetType::TextBox);
    AddWidget(WidgetType::Button);
    AddWidget(WidgetType::TabBar);
    m_selectedIndex = 0;
}

void EditorUI::AddWidget(WidgetType type) {
    UIWidget w;
    w.id = m_nextId++;
    w.type = type;

    switch (type) {
    case WidgetType::TextBox:
        w.name = "TextBox_" + std::to_string(w.id);
        w.text = "Username";
        w.placeholder = "Type here...";
        break;
    case WidgetType::Button:
        w.name = "Button_" + std::to_string(w.id);
        w.text = "Action Button";
        break;
    case WidgetType::TabBar:
        w.name = "TabBar_" + std::to_string(w.id);
        w.tabs = {
            {"General", false, "[GEN]", "General settings panel."},
            {"Streamed", true, "[LIVE]", "Streamed tab with icon badge."}
        };
        break;
    case WidgetType::Image:
        w.name = "Image_" + std::to_string(w.id);
        w.imageLabel = "banner_01";
        break;
    case WidgetType::EmbeddedText:
        w.name = "EmbeddedText_" + std::to_string(w.id);
        w.text = "Status: Connected";
        w.embedImageInText = true;
        w.imageLabel = "ICON";
        break;
    }

    m_widgets.push_back(w);
    m_selectedIndex = static_cast<int>(m_widgets.size()) - 1;
}

void EditorUI::Render() {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->Pos);
    ImGui::SetNextWindowSize(vp->Size);

    ImGui::Begin("##ImGuiEditorRoot", nullptr,
                 ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                 ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse);

    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float leftW = 220.0f;
    const float rightW = 340.0f;
    const float centerW = std::max(200.0f, avail.x - leftW - rightW - 16.0f);

    RenderHierarchyPane(leftW, avail.y);
    ImGui::SameLine();
    RenderCanvasPane(centerW, avail.y);
    ImGui::SameLine();
    RenderInspectorPane(rightW, avail.y);

    ImGui::End();
}

void EditorUI::RenderHierarchyPane(float width, float height) {
    ImGui::BeginChild("##Hierarchy", ImVec2(width, height), true);
    ImGui::Text("ADD COMPONENTS");
    ImGui::Separator();

    if (ImGui::Button("+ TextBox", ImVec2(-1, 0))) AddWidget(WidgetType::TextBox);
    if (ImGui::Button("+ Button", ImVec2(-1, 0))) AddWidget(WidgetType::Button);
    if (ImGui::Button("+ TabBar (Streamed)", ImVec2(-1, 0))) AddWidget(WidgetType::TabBar);
    if (ImGui::Button("+ Image", ImVec2(-1, 0))) AddWidget(WidgetType::Image);
    if (ImGui::Button("+ Embedded Text", ImVec2(-1, 0))) AddWidget(WidgetType::EmbeddedText);

    ImGui::Spacing();
    ImGui::Text("HIERARCHY");
    ImGui::Separator();

    for (int i = 0; i < static_cast<int>(m_widgets.size()); ++i) {
        const bool selected = (m_selectedIndex == i);
        if (ImGui::Selectable(m_widgets[static_cast<size_t>(i)].name.c_str(), selected)) {
            m_selectedIndex = i;
        }
    }

    if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_widgets.size())) {
        ImGui::Spacing();
        if (ImGui::Button("Delete Selected", ImVec2(-1, 0))) {
            m_widgets.erase(m_widgets.begin() + m_selectedIndex);
            m_selectedIndex = m_widgets.empty() ? -1 : std::min(m_selectedIndex, static_cast<int>(m_widgets.size()) - 1);
        }
    }

    ImGui::EndChild();
}

void EditorUI::RenderCanvasPane(float width, float height) {
    ImGui::BeginChild("##Canvas", ImVec2(width, height), true);
    ImGui::Text("LIVE PREVIEW CANVAS");
    ImGui::Separator();
    ImGui::Spacing();

    for (int i = 0; i < static_cast<int>(m_widgets.size()); ++i) {
        auto& w = m_widgets[static_cast<size_t>(i)];

        ImGui::PushStyleColor(ImGuiCol_Text, w.textColor);
        ImGui::PushStyleColor(ImGuiCol_FrameBg, w.frameColor);
        ImGui::PushStyleColor(ImGuiCol_Button, w.frameColor);
        ImGui::PushStyleColor(ImGuiCol_Border, w.borderColor);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, w.enableBorder ? w.borderSize : 0.0f);
        ImGui::SetWindowFontScale(w.scale);

        switch (w.type) {
        case WidgetType::TextBox: {
            char buf[128]{};
            std::strncpy(buf, w.placeholder.c_str(), sizeof(buf) - 1);
            if (ImGui::InputText((w.text + "##prev" + std::to_string(w.id)).c_str(), buf, sizeof(buf))) {
                w.placeholder = buf;
            }
            break;
        }
        case WidgetType::Button:
            if (ImGui::Button((w.text + "##prev" + std::to_string(w.id)).c_str())) {
                m_selectedIndex = i;
            }
            break;
        case WidgetType::Image: {
            ImVec2 sz(w.imageSize.x * w.scale, w.imageSize.y * w.scale);
            ImGui::Button(("[IMG: " + w.imageLabel + "]##prev" + std::to_string(w.id)).c_str(), sz);
            break;
        }
        case WidgetType::EmbeddedText:
            if (w.embedImageInText) {
                ImGui::TextColored(w.textColor, "[%s] %s", w.imageLabel.c_str(), w.text.c_str());
            } else {
                ImGui::TextColored(w.textColor, "%s", w.text.c_str());
            }
            break;
        case WidgetType::TabBar:
            if (ImGui::BeginTabBar(("##prevTab" + std::to_string(w.id)).c_str())) {
                for (size_t t = 0; t < w.tabs.size(); ++t) {
                    const auto& tab = w.tabs[t];
                    std::string lbl = tab.isStreamed ? (tab.iconTag + " " + tab.label) : tab.label;
                    if (ImGui::BeginTabItem((lbl + "##" + std::to_string(t)).c_str())) {
                        ImGui::TextUnformatted(tab.content.c_str());
                        ImGui::EndTabItem();
                    }
                }
                ImGui::EndTabBar();
            }
            break;
        }

        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleVar(1);
        ImGui::PopStyleColor(4);
        ImGui::Spacing();
    }

    ImGui::EndChild();
}

void EditorUI::RenderInspectorPane(float width, float height) {
    ImGui::BeginChild("##Inspector", ImVec2(width, height), true);
    ImGui::Text("INSPECTOR");
    ImGui::Separator();

    if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(m_widgets.size())) {
        UIWidget& w = m_widgets[static_cast<size_t>(m_selectedIndex)];

        char textBuf[128]{};
        std::strncpy(textBuf, w.text.c_str(), sizeof(textBuf) - 1);
        if (ImGui::InputText("Label / Text", textBuf, sizeof(textBuf))) {
            w.text = textBuf;
        }

        ImGui::SliderFloat("Scale", &w.scale, 0.5f, 2.5f, "%.2fx");
        ImGui::ColorEdit4("Text Color", &w.textColor.x);
        ImGui::ColorEdit4("Frame Color", &w.frameColor.x);
        ImGui::Checkbox("Enable Border", &w.enableBorder);
        if (w.enableBorder) {
            ImGui::SliderFloat("Border Size", &w.borderSize, 0.5f, 4.0f, "%.1f");
            ImGui::ColorEdit4("Border Color", &w.borderColor.x);
        }

        if (w.type == WidgetType::EmbeddedText || w.type == WidgetType::Image) {
            ImGui::Checkbox("Embed Image in Text", &w.embedImageInText);
            char imgBuf[64]{};
            std::strncpy(imgBuf, w.imageLabel.c_str(), sizeof(imgBuf) - 1);
            if (ImGui::InputText("Image / Icon Tag", imgBuf, sizeof(imgBuf))) {
                w.imageLabel = imgBuf;
            }
        }

        if (w.type == WidgetType::TabBar) {
            if (ImGui::Button("+ Add Streamed Tab")) {
                w.tabs.push_back({"Streamed_" + std::to_string(w.tabs.size() + 1), true, "[LIVE]", "Streamed tab content"});
            }
        }
    } else {
        ImGui::TextDisabled("Select a widget to edit.");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Text("EXPORT C++ CODE");

    int backendIdx = (m_backend == ExportBackend::DX11) ? 0 : 1;
    const char* backends[] = { "DirectX 11 (DX11)", "DirectX 9 (DX9)" };
    if (ImGui::Combo("Target Backend", &backendIdx, backends, 2)) {
        m_backend = (backendIdx == 0) ? ExportBackend::DX11 : ExportBackend::DX9;
    }

    ImGui::InputText("Output File", m_exportPath, sizeof(m_exportPath));
    if (ImGui::Button("Generate Preview", ImVec2(-1, 0))) {
        m_codePreview = CodeExporter::GenerateFullSource(m_widgets, m_backend);
    }
    if (ImGui::Button("Export to File", ImVec2(-1, 0))) {
        const bool ok = CodeExporter::ExportToFile(m_exportPath, m_widgets, m_backend);
        m_exportStatus = ok ? "Exported successfully!" : "Failed to write file.";
    }
    if (!m_exportStatus.empty()) {
        ImGui::TextUnformatted(m_exportStatus.c_str());
    }

    if (!m_codePreview.empty()) {
        ImGui::BeginChild("##CodePrev", ImVec2(-1, 160.0f), true);
        ImGui::TextUnformatted(m_codePreview.c_str());
        ImGui::EndChild();
    }

    ImGui::EndChild();
}

} // namespace Editor
