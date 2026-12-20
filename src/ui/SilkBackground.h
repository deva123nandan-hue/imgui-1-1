#pragma once
#include <d3d11.h>

namespace UI {

class SilkBackground {
public:
    bool Init(ID3D11Device* device);
    void Shutdown();
    void Render(
        ID3D11DeviceContext* ctx,
        float width,
        float height,
        float elapsedSeconds,
        float mouseNormX,
        float mouseNormY,
        float cursorPresence,
        bool arcticBlueMode = false);

private:
    struct alignas(16) SilkConstants {
        float colors[8][4];
        float scene[4];     // width, height, time, colorCount
        float shape[4];     // scale, intensity, paramA, warp
        float surface[4];   // detail, contrast, brightness, saturation
        float finish[4];    // hue, vignette, blur, grain
        float transform[4]; // seed, rotate, drift, oklab
        float space[4];     // offset.xy, mouse.xy
        float cursor[4];    // presence, effect, strength, radius
    };

    ID3D11VertexShader*    m_vs = nullptr;
    ID3D11PixelShader*     m_ps = nullptr;
    ID3D11Buffer*          m_cb = nullptr;
    ID3D11RasterizerState* m_rs = nullptr;
    ID3D11DepthStencilState* m_dss = nullptr;
};

} // namespace UI
