#pragma once
#include "imgui.h"
#include <vector>

namespace UI {

class AnimatedBg {
public:
    AnimatedBg() = default;
    void Init(int particleCount = 65);
    void Render(ImDrawList* drawList, const ImVec2& origin, const ImVec2& size, float deltaTime);

private:
    struct Particle {
        ImVec2 pos;
        ImVec2 vel;
        float radius;
        float alpha;
        float phase;
    };

    std::vector<Particle> m_particles;
    ImVec2 m_lastSize{0.0f, 0.0f};
    float m_time = 0.0f;
    bool m_initialized = false;

    void SpawnParticles(const ImVec2& size);
};

} // namespace UI
