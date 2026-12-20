#pragma once
#include <d3d11.h>
#include <string>

namespace Core {

struct SystemTelemetry {
    float cpuPercent = 0.0f;
    float ramPercent = 0.0f;
    unsigned long long ramUsedMB = 0;
    unsigned long long ramTotalMB = 0;
    std::string gpuName = "DirectX 11 GPU";
    std::string hwidTag = "HWID-0000-0000";
};

class SystemMonitor {
public:
    void Init(ID3D11Device* device);
    void Update(float deltaTime);
    const SystemTelemetry& Get() const { return m_telemetry; }

private:
    SystemTelemetry m_telemetry{};
    float m_sampleAccum = 0.0f;
    unsigned long long m_prevIdle = 0;
    unsigned long long m_prevKernel = 0;
    unsigned long long m_prevUser = 0;
    bool m_hasPrevCpu = false;

    void SampleCpuAndRam();
};

} // namespace Core
