#include "SoundFX.h"
#include "ClickSoundData.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <string>

namespace Audio {

namespace {
constexpr uint32_t kSampleRate = 44100;
constexpr float kTwoPi = 6.28318530718f;

std::vector<uint8_t> BuildWav(const std::vector<float>& samples) {
    const uint32_t dataBytes = static_cast<uint32_t>(samples.size() * sizeof(int16_t));
    std::vector<uint8_t> wav(44 + dataBytes);

    auto writeU32 = [&](size_t off, uint32_t v) { std::memcpy(&wav[off], &v, 4); };
    auto writeU16 = [&](size_t off, uint16_t v) { std::memcpy(&wav[off], &v, 2); };

    std::memcpy(&wav[0], "RIFF", 4);
    writeU32(4, 36 + dataBytes);
    std::memcpy(&wav[8], "WAVE", 4);
    std::memcpy(&wav[12], "fmt ", 4);
    writeU32(16, 16);
    writeU16(20, 1); // PCM
    writeU16(22, 1); // Mono
    writeU32(24, kSampleRate);
    writeU32(28, kSampleRate * 2);
    writeU16(32, 2);
    writeU16(34, 16);
    std::memcpy(&wav[36], "data", 4);
    writeU32(40, dataBytes);

    for (size_t i = 0; i < samples.size(); ++i) {
        const float clamped = std::clamp(samples[i], -0.98f, 0.98f);
        const int16_t s = static_cast<int16_t>(clamped * 32767.0f);
        std::memcpy(&wav[44 + i * 2], &s, 2);
    }
    return wav;
}

// Lush futuristic ambient startup pad + crystalline chime (1.85s)
std::vector<uint8_t> SynthStartup() {
    constexpr float dur = 1.85f;
    const size_t n = static_cast<size_t>(kSampleRate * dur);
    std::vector<float> buf(n, 0.0f);

    // D minor 9 / lush cyber-blue chord frequencies: D3, A3, E4, F#4/A4, C#5, E5
    const float chord[5] = { 146.83f, 220.00f, 329.63f, 440.00f, 659.25f };
    for (size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float attack = std::clamp(t / 0.14f, 0.0f, 1.0f);
        const float release = std::exp(-(std::max)(0.0f, t - 0.30f) * 2.1f);
        const float env = attack * release;

        // Warm deep sub sweep
        const float subFreq = 73.42f + 18.0f * std::exp(-t * 3.0f);
        float sample = 0.24f * std::sin(kTwoPi * subFreq * t) * env;

        // Staggered crystalline harmonics
        for (int k = 0; k < 5; ++k) {
            const float delay = static_cast<float>(k) * 0.09f;
            if (t > delay) {
                const float lt = t - delay;
                const float noteEnv = std::clamp(lt / 0.05f, 0.0f, 1.0f) * std::exp(-lt * (1.8f + 0.25f * k));
                const float shimmer = 1.0f + 0.003f * std::sin(kTwoPi * 4.5f * lt);
                sample += (0.14f / (1.0f + 0.2f * k)) * std::sin(kTwoPi * chord[k] * shimmer * lt) * noteEnv;
            }
        }
        buf[i] = sample * 0.72f;
    }
    return BuildWav(buf);
}

// Load assets/click.wav beside the executable, falling back to embedded click WAV
std::vector<uint8_t> LoadCustomClickWav() {
    wchar_t exePath[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, exePath, MAX_PATH) > 0) {
        std::wstring dir(exePath);
        const size_t slash = dir.find_last_of(L"\\/");
        if (slash != std::wstring::npos) {
            const std::wstring wavPath = dir.substr(0, slash + 1) + L"assets\\click.wav";
            std::ifstream f(wavPath.c_str(), std::ios::binary | std::ios::ate);
            if (f.is_open()) {
                const auto sz = f.tellg();
                if (sz > 44) {
                    std::vector<uint8_t> buf(static_cast<size_t>(sz));
                    f.seekg(0, std::ios::beg);
                    if (f.read(reinterpret_cast<char*>(buf.data()), sz)) return buf;
                }
            }
        }
    }
    return std::vector<uint8_t>(kEmbeddedClickWav, kEmbeddedClickWav + sizeof(kEmbeddedClickWav));
}

// Smooth airy screen transition whoosh + soft ping (240ms)
std::vector<uint8_t> SynthTransition() {
    constexpr float dur = 0.24f;
    const size_t n = static_cast<size_t>(kSampleRate * dur);
    std::vector<float> buf(n, 0.0f);
    for (size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        const float env = std::sin(std::clamp(t / dur, 0.0f, 1.0f) * 3.14159f) * std::exp(-t * 5.0f);
        const float f1 = 360.0f + 320.0f * (t / dur);
        const float f2 = 720.0f + 240.0f * (t / dur);
        buf[i] = (0.16f * std::sin(kTwoPi * f1 * t) + 0.10f * std::sin(kTwoPi * f2 * t)) * env;
    }
    return BuildWav(buf);
}

// Bright dual-tone launch completion chime (550ms)
std::vector<uint8_t> SynthSuccess() {
    constexpr float dur = 0.55f;
    const size_t n = static_cast<size_t>(kSampleRate * dur);
    std::vector<float> buf(n, 0.0f);
    for (size_t i = 0; i < n; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
        float s = 0.0f;
        const float e1 = std::clamp(t / 0.015f, 0.0f, 1.0f) * std::exp(-t * 7.0f);
        s += 0.20f * std::sin(kTwoPi * 587.33f * t) * e1; // D5
        if (t > 0.10f) {
            const float lt = t - 0.10f;
            const float e2 = std::clamp(lt / 0.015f, 0.0f, 1.0f) * std::exp(-lt * 5.5f);
            s += 0.24f * std::sin(kTwoPi * 880.00f * lt) * e2; // A5
            s += 0.10f * std::sin(kTwoPi * 1174.66f * lt) * e2; // D6
        }
        buf[i] = s;
    }
    return BuildWav(buf);
}
} // namespace

void SoundFX::Init() {
    if (s_initialized) return;
    s_startupWav    = SynthStartup();
    s_clickWav      = LoadCustomClickWav();
    s_transitionWav = SynthTransition();
    s_successWav    = SynthSuccess();
    s_initialized   = true;
}

void SoundFX::SetMuted(bool muted) { s_muted = muted; }
bool SoundFX::IsMuted() { return s_muted; }

void SoundFX::PlayBuffer(const std::vector<uint8_t>& wav) {
    if (s_muted || wav.empty()) return;
    PlaySoundA(reinterpret_cast<LPCSTR>(wav.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
}

void SoundFX::PlayStartupChime() { Init(); PlayBuffer(s_startupWav); }
void SoundFX::PlayClick()        { Init(); PlayBuffer(s_clickWav); }
void SoundFX::PlayTransition()   { Init(); PlayBuffer(s_transitionWav); }
void SoundFX::PlaySuccess()      { Init(); PlayBuffer(s_successWav); }

} // namespace Audio
