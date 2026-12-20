#pragma once
#include <cstdint>
#include <vector>

namespace Audio {

class SoundFX {
public:
    static void Init();
    static void SetMuted(bool muted);
    static bool IsMuted();

    static void PlayStartupChime();
    static void PlayClick();
    static void PlayTransition();
    static void PlaySuccess();

private:
    static inline bool s_muted = false;
    static inline bool s_initialized = false;

    static inline std::vector<uint8_t> s_startupWav;
    static inline std::vector<uint8_t> s_clickWav;
    static inline std::vector<uint8_t> s_transitionWav;
    static inline std::vector<uint8_t> s_successWav;

    static void PlayBuffer(const std::vector<uint8_t>& wav);
};

} // namespace Audio
