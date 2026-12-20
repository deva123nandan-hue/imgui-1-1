#include "AnimatedBg.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace UI {

namespace {
float RandRange(float minVal, float maxVal) {
    return minVal + static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * (maxVal - minVal);
}
} // namespace

void AnimatedBg::Init(int particleCount) {
    m_particles.resize(static_cast<size_t>(particleCount));
    m_initialized = true;
}

void AnimatedBg::SpawnParticles(const ImVec2& size) {
    for (auto& p : m_particles) {
        p.pos = ImVec2(RandRange(0.0f, size.x), RandRange(0.0f, size.y));
        p.vel = ImVec2(RandRange(-18.0f, 18.0f), RandRange(-14.0f, 14.0f));
        p.radius = RandRange(1.2f, 2.6f);
        p.alpha = RandRange(0.20f, 0.65f);
        p.phase = RandRange(0.0f, 6.283f);
    }
    m_lastSize = size;
}

void AnimatedBg::Render(ImDrawList* drawList, const ImVec2& origin, const ImVec2& size, float deltaTime) {
    if (!m_initialized) {
        Init(65);
    }
    if (size.x <= 1.0f || size.y <= 1.0f) {
        return;
    }
    if (std::abs(m_lastSize.x - size.x) > 2.0f || std::abs(m_lastSize.y - size.y) > 2.0f) {
        SpawnParticles(size);
    }

    m_time += deltaTime;

    // 1. Deep midnight vertical gradient base
    drawList->AddRectFilledMultiColor(
        origin,
        ImVec2(origin.x + size.x, origin.y + size.y),
        IM_COL32(7, 10, 19, 255),
        IM_COL32(10, 15, 30, 255),
        IM_COL32(8, 12, 24, 255),
        IM_COL32(5, 8, 15, 255)
    );

    // 2. Dual drifting aurora orbs (Cobalt Blue + Electric Cyan)
    const float pulseA = 0.5f + 0.5f * std::sin(m_time * 0.9f);
    const ImVec2 orbA(
        origin.x + size.x * (0.72f + 0.09f * std::cos(m_time * 0.35f)),
        origin.y + size.y * (0.28f + 0.08f * std::sin(m_time * 0.45f))
    );
    const float maxRA = size.x * 0.48f;
    for (int i = 5; i >= 1; --i) {
        const float r = maxRA * (static_cast<float>(i) / 5.0f);
        const float a = (0.045f + 0.018f * pulseA) * (6.0f - static_cast<float>(i)) * 0.2f;
        drawList->AddCircleFilled(orbA, r, ImGui::ColorConvertFloat4ToU32(ImVec4(0.145f, 0.388f, 0.922f, a)), 48);
    }

    const ImVec2 orbB(
        origin.x + size.x * (0.24f + 0.07f * std::sin(m_time * 0.30f)),
        origin.y + size.y * (0.78f + 0.07f * std::cos(m_time * 0.40f))
    );
    const float maxRB = size.x * 0.38f;
    for (int i = 4; i >= 1; --i) {
        const float r = maxRB * (static_cast<float>(i) / 4.0f);
        const float a = 0.025f * (5.0f - static_cast<float>(i)) * 0.22f;
        drawList->AddCircleFilled(orbB, r, ImGui::ColorConvertFloat4ToU32(ImVec4(0.133f, 0.827f, 0.933f, a)), 40);
    }

    // 3. Subtle architectural dot grid
    constexpr float gridStep = 36.0f;
    const float driftX = std::fmod(m_time * 6.0f, gridStep);
    const float driftY = std::fmod(m_time * 4.0f, gridStep);
    const ImU32 gridCol = IM_COL32(70, 125, 235, 16);
    for (float x = driftX; x < size.x; x += gridStep) {
        for (float y = driftY; y < size.y; y += gridStep) {
            drawList->AddCircleFilled(ImVec2(origin.x + x, origin.y + y), 1.0f, gridCol, 4);
        }
    }

    // 4. Update particles
    for (auto& p : m_particles) {
        p.pos.x += p.vel.x * deltaTime;
        p.pos.y += p.vel.y * deltaTime;

        if (p.pos.x < 0.0f) p.pos.x = size.x;
        if (p.pos.x > size.x) p.pos.x = 0.0f;
        if (p.pos.y < 0.0f) p.pos.y = size.y;
        if (p.pos.y > size.y) p.pos.y = 0.0f;
    }

    // Mouse interaction point
    const ImVec2 mousePos = ImGui::GetIO().MousePos;
    const bool hasMouse = (mousePos.x >= origin.x && mousePos.x <= origin.x + size.x &&
                           mousePos.y >= origin.y && mousePos.y <= origin.y + size.y);

    // 5. Constellation lines + cursor-reactive links
    constexpr float maxDist = 110.0f;
    constexpr float maxDistSq = maxDist * maxDist;
    for (size_t i = 0; i < m_particles.size(); ++i) {
        const ImVec2 p1(origin.x + m_particles[i].pos.x, origin.y + m_particles[i].pos.y);

        if (hasMouse) {
            const float mdx = p1.x - mousePos.x;
            const float mdy = p1.y - mousePos.y;
            const float mDistSq = mdx * mdx + mdy * mdy;
            if (mDistSq < 150.0f * 150.0f) {
                const float mAlpha = (1.0f - std::sqrt(mDistSq) / 150.0f) * 0.28f;
                drawList->AddLine(p1, mousePos,
                    ImGui::ColorConvertFloat4ToU32(ImVec4(0.133f, 0.827f, 0.933f, mAlpha)), 1.0f);
            }
        }

        for (size_t j = i + 1; j < m_particles.size(); ++j) {
            const float dx = m_particles[i].pos.x - m_particles[j].pos.x;
            const float dy = m_particles[i].pos.y - m_particles[j].pos.y;
            const float distSq = dx * dx + dy * dy;
            if (distSq < maxDistSq) {
                const float dist = std::sqrt(distSq);
                const float lineAlpha = (1.0f - dist / maxDist) * 0.16f;
                const ImVec2 p2(origin.x + m_particles[j].pos.x, origin.y + m_particles[j].pos.y);
                drawList->AddLine(p1, p2,
                    ImGui::ColorConvertFloat4ToU32(ImVec4(0.231f, 0.510f, 0.965f, lineAlpha)), 1.0f);
            }
        }
    }

    // 6. Twinkling glowing particles
    for (const auto& p : m_particles) {
        const float twinkle = 0.65f + 0.35f * std::sin(m_time * 2.2f + p.phase);
        const float a = std::clamp(p.alpha * twinkle, 0.08f, 0.85f);
        const ImVec2 center(origin.x + p.pos.x, origin.y + p.pos.y);
        drawList->AddCircleFilled(center, p.radius * 2.4f,
            ImGui::ColorConvertFloat4ToU32(ImVec4(0.231f, 0.510f, 0.965f, a * 0.16f)), 12);
        drawList->AddCircleFilled(center, p.radius,
            ImGui::ColorConvertFloat4ToU32(ImVec4(0.450f, 0.720f, 1.000f, a)), 12);
    }
}

} // namespace UI
