#pragma once
#include "EditorTypes.h"
#include <string>
#include <vector>

namespace Editor {

class EditorUI {
public:
    EditorUI();
    void Render();

private:
    std::vector<UIWidget> m_widgets;
    int m_selectedIndex = -1;
    int m_nextId = 1;

    ExportBackend m_backend = ExportBackend::DX11;
    char m_exportPath[128] = "exported_ui.cpp";
    std::string m_exportStatus;
    std::string m_codePreview;

    void AddWidget(WidgetType type);
    void RenderHierarchyPane(float width, float height);
    void RenderCanvasPane(float width, float height);
    void RenderInspectorPane(float width, float height);
};

} // namespace Editor
