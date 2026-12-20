#pragma once
#include "EditorTypes.h"
#include <string>
#include <vector>

namespace Editor {

class CodeExporter {
public:
    static std::string GenerateUIFunction(const std::vector<UIWidget>& widgets);
    static std::string GenerateFullSource(const std::vector<UIWidget>& widgets, ExportBackend backend);
    static bool ExportToFile(const std::string& filePath, const std::vector<UIWidget>& widgets, ExportBackend backend);
};

} // namespace Editor
