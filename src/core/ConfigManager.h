#pragma once
#include <array>
#include <string>

namespace Core {

struct SavedPanelState {
    bool enabled = false;
    bool stealthMode = true;
    bool autoInject = false;
    int profileMode = 1; // 0: Safe, 1: Balanced, 2: Turbo
    int hotkeyCode = 0x73; // VK_F4
    float intensity = 60.0f;
    float smoothing = 35.0f;
};

struct AppConfig {
    int selectedPanel = 0;
    bool altBlueTheme = false;
    bool audioMuted = false;
    std::string savedLicense;
    std::array<SavedPanelState, 6> panels{};
};

class ConfigManager {
public:
    static bool Load(AppConfig& outCfg);
    static bool Save(const AppConfig& cfg);
    static std::string GetConfigPath();
};

} // namespace Core
