#include "TextureGen.h"
#include <wincodec.h>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace UI {

namespace {
uint8_t ClampByte(float v) {
    return static_cast<uint8_t>(std::clamp(v * 255.0f, 0.0f, 255.0f));
}

float SmoothStep(float e0, float e1, float x) {
    float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

ID3D11ShaderResourceView* CreateSRVFromRGBA(ID3D11Device* device, const uint8_t* rgba, UINT width, UINT height) {
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData{};
    initData.pSysMem = rgba;
    initData.SysMemPitch = width * 4;

    ID3D11Texture2D* tex = nullptr;
    if (FAILED(device->CreateTexture2D(&desc, &initData, &tex))) {
        return nullptr;
    }

    D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc{};
    srvDesc.Format = desc.Format;
    srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    ID3D11ShaderResourceView* srv = nullptr;
    device->CreateShaderResourceView(tex, &srvDesc, &srv);
    tex->Release();
    return srv;
}

CardTexture LoadTextureFromFileWIC(ID3D11Device* device, IWICImagingFactory* factory, const std::wstring& path) {
    CardTexture result{};
    if (!factory || GetFileAttributesW(path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        return result;
    }

    IWICBitmapDecoder* decoder = nullptr;
    if (FAILED(factory->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder))) {
        return result;
    }

    IWICBitmapFrameDecode* frame = nullptr;
    HRESULT hr = decoder->GetFrame(0, &frame);
    if (FAILED(hr)) {
        decoder->Release();
        return result;
    }

    IWICFormatConverter* converter = nullptr;
    hr = factory->CreateFormatConverter(&converter);
    if (SUCCEEDED(hr)) {
        hr = converter->Initialize(frame, GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom);
    }

    if (SUCCEEDED(hr)) {
        UINT w = 0, h = 0;
        converter->GetSize(&w, &h);
        if (w > 0 && h > 0) {
            std::vector<uint8_t> buffer(static_cast<size_t>(w * h * 4));
            if (SUCCEEDED(converter->CopyPixels(nullptr, w * 4, static_cast<UINT>(buffer.size()), buffer.data()))) {
                result.srv = CreateSRVFromRGBA(device, buffer.data(), w, h);
                result.size = ImVec2(static_cast<float>(w), static_cast<float>(h));
            }
        }
    }

    if (converter) converter->Release();
    if (frame) frame->Release();
    decoder->Release();
    return result;
}

ID3D11ShaderResourceView* CreateProceduralCard(ID3D11Device* device, int styleIndex) {
    constexpr int W = 384;
    constexpr int H = 240;
    std::vector<uint8_t> pixels(static_cast<size_t>(W * H * 4), 0);

    struct Palette {
        float r0, g0, b0;
        float r1, g1, b1;
        float r2, g2, b2;
        float angle;
        float freq;
    };

    constexpr Palette palettes[6] = {
        { 0.04f, 0.07f, 0.14f,  0.14f, 0.45f, 0.95f,  0.22f, 0.80f, 0.98f,  0.45f, 4.2f },
        { 0.03f, 0.06f, 0.13f,  0.10f, 0.32f, 0.85f,  0.38f, 0.65f, 1.00f, -0.60f, 5.5f },
        { 0.05f, 0.07f, 0.15f,  0.22f, 0.52f, 0.96f,  0.50f, 0.82f, 1.00f,  0.80f, 3.6f },
        { 0.04f, 0.05f, 0.12f,  0.18f, 0.28f, 0.88f,  0.13f, 0.78f, 0.93f, -0.35f, 6.2f },
        { 0.03f, 0.08f, 0.14f,  0.08f, 0.55f, 0.82f,  0.25f, 0.72f, 0.98f,  0.25f, 4.8f },
        { 0.05f, 0.08f, 0.16f,  0.20f, 0.42f, 0.92f,  0.60f, 0.80f, 1.00f, -0.85f, 3.9f },
    };

    const Palette& pal = palettes[styleIndex % 6];
    const float ca = std::cos(pal.angle);
    const float sa = std::sin(pal.angle);

    for (int y = 0; y < H; ++y) {
        const float ny = static_cast<float>(y) / static_cast<float>(H);
        for (int x = 0; x < W; ++x) {
            const float nx = static_cast<float>(x) / static_cast<float>(W);
            const float rx = (nx - 0.5f) * ca - (ny - 0.5f) * sa;
            const float ry = (nx - 0.5f) * sa + (ny - 0.5f) * ca;

            const float dist = std::sqrt((nx - 0.62f) * (nx - 0.62f) + (ny - 0.36f) * (ny - 0.36f));
            const float radial = std::exp(-dist * 3.1f);

            const float wave1 = 0.5f + 0.5f * std::sin(rx * pal.freq + std::cos(ry * 3.2f) * 1.4f + static_cast<float>(styleIndex));
            const float wave2 = 0.5f + 0.5f * std::cos(ry * (pal.freq * 1.3f) - rx * 2.5f);
            const float ribbon = SmoothStep(0.68f, 0.98f, wave1 * 0.65f + wave2 * 0.35f);

            const float slashDist = std::abs(rx * 0.9f + ry * 0.45f - 0.05f);
            const float slash = std::exp(-slashDist * 16.0f) * 0.55f;

            const bool gridLine = ((x % 24 == 0) || (y % 24 == 0));
            const float grid = gridLine ? 0.045f : 0.0f;

            const float bottomFade = SmoothStep(1.0f, 0.45f, ny) * 0.65f + 0.35f;
            const float edgeVig = 1.0f - 0.35f * std::pow(std::abs(nx - 0.5f) * 2.0f, 2.0f);

            float r = pal.r0 + pal.r1 * (radial * 0.85f + ribbon * 0.45f) + pal.r2 * (slash + grid);
            float g = pal.g0 + pal.g1 * (radial * 0.85f + ribbon * 0.45f) + pal.g2 * (slash + grid);
            float b = pal.b0 + pal.b1 * (radial * 0.85f + ribbon * 0.45f) + pal.b2 * (slash + grid);

            r *= bottomFade * edgeVig;
            g *= bottomFade * edgeVig;
            b *= bottomFade * edgeVig;

            const size_t idx = static_cast<size_t>((y * W + x) * 4);
            pixels[idx + 0] = ClampByte(r);
            pixels[idx + 1] = ClampByte(g);
            pixels[idx + 2] = ClampByte(b);
            pixels[idx + 3] = 255;
        }
    }

    return CreateSRVFromRGBA(device, pixels.data(), W, H);
}

std::wstring GetExeDirectory() {
    wchar_t buf[MAX_PATH]{};
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    std::wstring path(buf);
    const size_t pos = path.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? path.substr(0, pos) : L".";
}
} // namespace

bool TextureGen::CreateCardTextures(ID3D11Device* device, std::array<CardTexture, 6>& outTextures) {
    if (!device) return false;

    const HRESULT comHr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    IWICImagingFactory* factory = nullptr;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));

    const std::wstring exeDir = GetExeDirectory();

    for (int i = 0; i < 6; ++i) {
        const std::wstring baseName = L"char_" + std::to_wstring(i + 1);
        const std::wstring candidates[6] = {
            exeDir + L"\\assets\\" + baseName + L".jpg",
            exeDir + L"\\assets\\" + baseName + L".png",
            L"assets\\" + baseName + L".jpg",
            L"assets\\" + baseName + L".png",
            exeDir + L"\\..\\..\\assets\\" + baseName + L".jpg",
            exeDir + L"\\..\\..\\assets\\" + baseName + L".png"
        };

        CardTexture tex{};
        for (const auto& candidate : candidates) {
            tex = LoadTextureFromFileWIC(device, factory, candidate);
            if (tex.srv) break;
        }
        if (!tex.srv) {
            tex.srv = CreateProceduralCard(device, i);
            tex.size = ImVec2(384.0f, 240.0f);
        }

        outTextures[static_cast<size_t>(i)] = tex;
        if (!tex.srv) {
            if (factory) factory->Release();
            if (SUCCEEDED(comHr)) CoUninitialize();
            ReleaseCardTextures(outTextures);
            return false;
        }
    }

    if (factory) factory->Release();
    if (SUCCEEDED(comHr)) CoUninitialize();
    return true;
}

void TextureGen::ReleaseCardTextures(std::array<CardTexture, 6>& textures) {
    for (auto& t : textures) {
        if (t.srv) {
            t.srv->Release();
            t.srv = nullptr;
        }
        t.size = ImVec2(1.0f, 1.0f);
    }
}

} // namespace UI
