#include "ConfigManager.h"
#include <windows.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>

namespace Core {

std::string ConfigManager::GetConfigPath() {
    char buf[MAX_PATH]{};
    GetModuleFileNameA(nullptr, buf, MAX_PATH);
    std::string path(buf);
    const size_t pos = path.find_last_of("\\/");
    std::string dir = (pos != std::string::npos) ? path.substr(0, pos) : ".";
    return dir + "\\aether_config.ini";
}

bool ConfigManager::Load(AppConfig& outCfg) {
    std::ifstream in(GetConfigPath());
    if (!in.is_open()) {
        return false;
    }

    std::string line;
    int currentPanel = -1;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (line.front() == '[' && line.back() == ']') {
            std::string sec = line.substr(1, line.size() - 2);
            if (sec == "App") {
                currentPanel = -1;
            } else if (sec.rfind("Panel", 0) == 0) {
                const int idx = std::atoi(sec.c_str() + 5);
                currentPanel = (idx >= 0 && idx < 6) ? idx : -1;
            }
            continue;
        }

        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        const std::string val = line.substr(eq + 1);

        if (currentPanel == -1) {
            if (key == "selectedPanel") outCfg.selectedPanel = std::clamp(std::atoi(val.c_str()), 0, 5);
            else if (key == "altBlueTheme") outCfg.altBlueTheme = (val == "1");
            else if (key == "audioMuted") outCfg.audioMuted = (val == "1");
            else if (key == "savedLicense") outCfg.savedLicense = val;
        } else {
            auto& p = outCfg.panels[static_cast<size_t>(currentPanel)];
            if (key == "enabled") p.enabled = (val == "1");
            else if (key == "stealthMode") p.stealthMode = (val == "1");
            else if (key == "autoInject") p.autoInject = (val == "1");
            else if (key == "profileMode") p.profileMode = std::clamp(std::atoi(val.c_str()), 0, 2);
            else if (key == "hotkeyCode") p.hotkeyCode = std::atoi(val.c_str());
            else if (key == "intensity") p.intensity = static_cast<float>(std::atof(val.c_str()));
            else if (key == "smoothing") p.smoothing = static_cast<float>(std::atof(val.c_str()));
        }
    }
    return true;
}

bool ConfigManager::Save(const AppConfig& cfg) {
    std::ofstream out(GetConfigPath(), std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        return false;
    }

    out << "[App]\n"
        << "selectedPanel=" << cfg.selectedPanel << "\n"
        << "altBlueTheme=" << (cfg.altBlueTheme ? 1 : 0) << "\n"
        << "audioMuted=" << (cfg.audioMuted ? 1 : 0) << "\n"
        << "savedLicense=" << cfg.savedLicense << "\n\n";

    for (int i = 0; i < 6; ++i) {
        const auto& p = cfg.panels[static_cast<size_t>(i)];
        out << "[Panel" << i << "]\n"
            << "enabled=" << (p.enabled ? 1 : 0) << "\n"
            << "stealthMode=" << (p.stealthMode ? 1 : 0) << "\n"
            << "autoInject=" << (p.autoInject ? 1 : 0) << "\n"
            << "profileMode=" << p.profileMode << "\n"
            << "hotkeyCode=" << p.hotkeyCode << "\n"
            << "intensity=" << p.intensity << "\n"
            << "smoothing=" << p.smoothing << "\n\n";
    }
    return true;
}

} // namespace Core
