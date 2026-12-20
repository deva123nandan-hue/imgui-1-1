#include "SystemMonitor.h"
#include <windows.h>
#include <dxgi.h>
#include <cstdio>

namespace Core {

namespace {
unsigned long long FileTimeToU64(const FILETIME& ft) {
    return (static_cast<unsigned long long>(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
}
} // namespace

void SystemMonitor::Init(ID3D11Device* device) {
    // Query real DX11 adapter name
    if (device) {
        IDXGIDevice* dxgiDevice = nullptr;
        if (SUCCEEDED(device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgiDevice)))) {
            IDXGIAdapter* adapter = nullptr;
            if (SUCCEEDED(dxgiDevice->GetAdapter(&adapter))) {
                DXGI_ADAPTER_DESC desc{};
                if (SUCCEEDED(adapter->GetDesc(&desc))) {
                    char utf8[128]{};
                    WideCharToMultiByte(CP_UTF8, 0, desc.Description, -1, utf8, sizeof(utf8), nullptr, nullptr);
                    if (utf8[0] != '\0') {
                        m_telemetry.gpuName = utf8;
                    }
                }
                adapter->Release();
            }
            dxgiDevice->Release();
        }
    }

    // Build deterministic machine HWID fingerprint from volume serial + computer name
    DWORD serial = 0;
    GetVolumeInformationA("C:\\", nullptr, 0, &serial, nullptr, nullptr, nullptr, 0);
    char compName[64]{};
    DWORD compLen = sizeof(compName);
    GetComputerNameA(compName, &compLen);

    unsigned int hash = 2166136261u;
    for (int i = 0; compName[i] != '\0'; ++i) {
        hash ^= static_cast<unsigned char>(compName[i]);
        hash *= 16777619u;
    }

    char hwidBuf[32];
    std::snprintf(hwidBuf, sizeof(hwidBuf), "NX-%04X-%04X",
                  static_cast<unsigned int>((serial >> 16) & 0xFFFF),
                  static_cast<unsigned int>(hash & 0xFFFF));
    m_telemetry.hwidTag = hwidBuf;

    SampleCpuAndRam();
}

void SystemMonitor::SampleCpuAndRam() {
    MEMORYSTATUSEX mem{};
    mem.dwLength = sizeof(mem);
    if (GlobalMemoryStatusEx(&mem)) {
        m_telemetry.ramPercent = static_cast<float>(mem.dwMemoryLoad);
        m_telemetry.ramTotalMB = mem.ullTotalPhys / (1024ULL * 1024ULL);
        m_telemetry.ramUsedMB  = (mem.ullTotalPhys - mem.ullAvailPhys) / (1024ULL * 1024ULL);
    }

    FILETIME idleFt{}, kernelFt{}, userFt{};
    if (GetSystemTimes(&idleFt, &kernelFt, &userFt)) {
        const unsigned long long idle   = FileTimeToU64(idleFt);
        const unsigned long long kernel = FileTimeToU64(kernelFt);
        const unsigned long long user   = FileTimeToU64(userFt);

        if (m_hasPrevCpu) {
            const unsigned long long dIdle   = idle - m_prevIdle;
            const unsigned long long dKernel = kernel - m_prevKernel;
            const unsigned long long dUser   = user - m_prevUser;
            const unsigned long long total   = dKernel + dUser;
            if (total > 0) {
                const float busy = static_cast<float>(total - dIdle) / static_cast<float>(total) * 100.0f;
                m_telemetry.cpuPercent = (busy < 0.0f) ? 0.0f : (busy > 100.0f ? 100.0f : busy);
            }
        }
        m_prevIdle = idle;
        m_prevKernel = kernel;
        m_prevUser = user;
        m_hasPrevCpu = true;
    }
}

void SystemMonitor::Update(float deltaTime) {
    m_sampleAccum += deltaTime;
    if (m_sampleAccum >= 0.5f) {
        m_sampleAccum = 0.0f;
        SampleCpuAndRam();
    }
}

} // namespace Core
