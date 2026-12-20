#include "SilkBackground.h"
#include <d3dcompiler.h>
#include <cstring>

namespace UI {

namespace {
const char* kSilkVS = R"HLSL(
struct VSOut {
    float4 pos : SV_Position;
};

VSOut main(uint id : SV_VertexID) {
    VSOut o;
    float2 uv = float2((id << 1) & 2, id & 2);
    o.pos = float4(uv * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
    return o;
}
)HLSL";

const char* kSilkPS = R"HLSL(
cbuffer SilkCB : register(b0) {
    float4 u_colors[8];
    float4 u_scene;     // resolution.xy, time, colorCount
    float4 u_shape;     // scale, intensity, paramA, warp
    float4 u_surface;   // detail, contrast, brightness, saturation
    float4 u_finish;    // hue, vignette, blur, grain
    float4 u_transform; // seed, rotation, drift, OKLab toggle
    float4 u_space;     // offset.xy, pointer.xy
    float4 u_cursor;    // presence, effect, strength, radius
};

#define u_resolution u_scene.xy
#define u_time u_scene.z
#define u_colorCount u_scene.w
#define u_scale u_shape.x
#define u_intensity u_shape.y
#define u_paramA u_shape.z
#define u_warp u_shape.w
#define u_detail u_surface.x
#define u_contrast u_surface.y
#define u_brightness u_surface.z
#define u_saturation u_surface.w
#define u_hue u_finish.x
#define u_vignette u_finish.y
#define u_blur u_finish.z
#define u_grain u_finish.w
#define u_seed u_transform.x
#define u_rotate u_transform.y
#define u_drift u_transform.z
#define u_oklab u_transform.w
#define u_offset u_space.xy
#define u_mouse u_space.zw
#define u_cursorPresence u_cursor.x
#define u_cursorEffect u_cursor.y
#define u_cursorStrength u_cursor.z
#define u_cursorRadius u_cursor.w

float hash21(float2 p) {
    p = frac(p * float2(234.34, 435.345));
    p += dot(p, p + 34.23);
    return frac(p.x * p.y);
}

float grainHash(float2 p) {
    float3 p3 = frac(float3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return frac((p3.x + p3.y) * p3.z);
}

float noise(float2 p) {
    float2 i = floor(p);
    float2 f = frac(p);
    float2 u = f * f * (3.0 - 2.0 * f);
    return lerp(
        lerp(hash21(i), hash21(i + float2(1.0, 0.0)), u.x),
        lerp(hash21(i + float2(0.0, 1.0)), hash21(i + float2(1.0, 1.0)), u.x),
        u.y);
}

float fbm(float2 p) {
    float v = 0.0;
    float a = 0.5;
    [unroll]
    for (int i = 0; i < 5; i++) {
        v += a * noise(p);
        p = p * 2.03 + float2(17.0, 9.2);
        a *= 0.5;
    }
    return v;
}

float3 srgbToLinear(float3 c) {
    return lerp(c / 12.92, pow(max((c + 0.055) / 1.055, 0.0), 2.4), step(0.04045, c));
}

float3 linearToSrgb(float3 c) {
    return lerp(c * 12.92, 1.055 * pow(max(c, 0.0), 1.0 / 2.4) - 0.055, step(0.0031308, c));
}

float3 linToOklab(float3 c) {
    float l = 0.4122214708 * c.r + 0.5363325363 * c.g + 0.0514459929 * c.b;
    float m = 0.2119034982 * c.r + 0.6806995451 * c.g + 0.1073969566 * c.b;
    float s = 0.0883024619 * c.r + 0.2817188376 * c.g + 0.6299787005 * c.b;
    l = pow(max(l, 0.0), 1.0 / 3.0);
    m = pow(max(m, 0.0), 1.0 / 3.0);
    s = pow(max(s, 0.0), 1.0 / 3.0);
    return float3(
        0.2104542553 * l + 0.7936177850 * m - 0.0040720468 * s,
        1.9779984951 * l - 2.4285922050 * m + 0.4505937099 * s,
        0.0259040371 * l + 0.7827717662 * m - 0.8086757660 * s);
}

float3 oklabToLin(float3 c) {
    float l = c.x + 0.3963377774 * c.y + 0.2158037573 * c.z;
    float m = c.x - 0.1055613458 * c.y - 0.0638541728 * c.z;
    float s = c.x - 0.0894841775 * c.y - 1.2914855480 * c.z;
    l = l * l * l; m = m * m * m; s = s * s * s;
    return float3(
        4.0767416621 * l - 3.3077115913 * m + 0.2309699292 * s,
        -1.2684380046 * l + 2.6097574011 * m - 0.3413193965 * s,
        -0.0041960863 * l - 0.7034186147 * m + 1.7076147010 * s);
}

float3 mixColour(float3 a, float3 b, float t) {
    if (u_oklab > 0.5) {
        float3 la = linToOklab(srgbToLinear(a));
        float3 lb = linToOklab(srgbToLinear(b));
        return clamp(linearToSrgb(oklabToLin(lerp(la, lb, t))), 0.0, 1.0);
    }
    return lerp(a, b, t);
}

float3 palette(float x) {
    float n = max(u_colorCount - 1.0, 1.0);
    float f = clamp(x, 0.0, 1.0) * n;
    float3 col = u_colors[0].xyz;
    [unroll]
    for (int i = 0; i < 7; i++) {
        if (float(i) < n) {
            col = mixColour(col, u_colors[i + 1].xyz, smoothstep(0.0, 1.0, clamp(f - float(i), 0.0, 1.0)));
        }
    }
    return col;
}

float3 hueRotate(float3 col, float a) {
    const float3x3 toYIQ = float3x3(
        0.299,  0.587,  0.114,
        0.596, -0.274, -0.322,
        0.211, -0.523,  0.312);
    const float3x3 toRGB = float3x3(
        1.0,  0.956,  0.621,
        1.0, -0.272, -0.647,
        1.0, -1.106,  1.703);
    float3 yiq = mul(toYIQ, col);
    float ca = cos(a), sa = sin(a);
    yiq = float3(yiq.x, yiq.y * ca - yiq.z * sa, yiq.y * sa + yiq.z * ca);
    return mul(toRGB, yiq);
}

float3 shade(float2 uv, float2 p, float t) {
    float2 q = p * 1.6;
    float amp = 0.25 + u_intensity * 0.85;
    [unroll]
    for (int i = 1; i < 5; i++) {
        float fi = float(i);
        q.x += amp / fi * cos(fi * 2.4 * q.y + t * 0.8 + u_seed);
        q.y += amp / fi * cos(fi * 1.7 * q.x + t * 0.6);
    }
    return palette(0.5 + 0.5 * sin(q.x + q.y));
}

float4 main(float4 svPos : SV_Position) : SV_Target {
    float2 fragCoord = float2(svPos.x, u_resolution.y - svPos.y);
    float2 uv = fragCoord / u_resolution.xy;
    float2 screenUv = uv;
    float minRes = min(u_resolution.x, u_resolution.y);
    float2 p = (fragCoord - 0.5 * u_resolution.xy) / minRes;
    float cursorMask = 0.0;

    if (u_cursorPresence > 0.001) {
        float2 cursor = (0.5 * u_mouse * u_resolution.xy) / minRes;
        float2 cursorDelta = p - cursor;
        if (u_cursorEffect < 0.5) {
            p += cursor * u_cursorPresence * u_cursorStrength * 0.55;
        } else {
            float cursorDistance = length(cursorDelta);
            float2 cursorDirection = cursorDelta / max(cursorDistance, 0.0001);
            cursorMask = u_cursorPresence * (1.0 - smoothstep(0.0, u_cursorRadius, cursorDistance));
            if (u_cursorEffect < 1.5) {
                p -= cursorDirection * cursorMask * u_cursorStrength * 0.24;
            } else if (u_cursorEffect < 2.5) {
                float cursorAngle = cursorMask * u_cursorStrength * 2.2;
                float cc = cos(cursorAngle), cs = sin(cursorAngle);
                p = cursor + float2(cc * cursorDelta.x + cs * cursorDelta.y, -cs * cursorDelta.x + cc * cursorDelta.y);
            } else if (u_cursorEffect < 3.5) {
                float ripple = sin(cursorDistance / max(u_cursorRadius, 0.001) * 18.0 - u_time * 5.0);
                p -= cursorDirection * ripple * cursorMask * u_cursorStrength * 0.07;
            }
        }
    }

    uv = p * minRes / u_resolution.xy + 0.5;
    p *= u_scale;

    if (abs(u_rotate) > 0.0001) {
        float cr = cos(u_rotate), sr = sin(u_rotate);
        p = float2(cr * p.x + sr * p.y, -sr * p.x + cr * p.y);
    }
    p += u_offset;
    if (u_drift > 0.0001) {
        p += u_drift * float2(sin(u_time * 0.31), cos(u_time * 0.23));
    }
    if (u_warp > 0.0) {
        p += u_warp * (float2(fbm(p * u_detail + u_seed), fbm(p * u_detail + float2(5.2, 1.3))) - 0.5);
    }

    float3 col;
    if (u_blur > 0.0) {
        float e = u_blur;
        float pe = e * u_scale;
        float2 uvE = float2(e, e) * minRes / u_resolution.xy;
        col  = shade(uv, p, u_time) * 0.36;
        col += shade(uv + float2(uvE.x, 0.0), p + float2(pe, 0.0), u_time) * 0.16;
        col += shade(uv - float2(uvE.x, 0.0), p - float2(pe, 0.0), u_time) * 0.16;
        col += shade(uv + float2(0.0, uvE.y), p + float2(0.0, pe), u_time) * 0.16;
        col += shade(uv - float2(0.0, uvE.y), p - float2(0.0, pe), u_time) * 0.16;
    } else {
        col = shade(uv, p, u_time);
    }

    if (abs(u_contrast - 1.0) > 0.0001) {
        col = (col - 0.5) * u_contrast + 0.5;
    }
    if (abs(u_saturation - 1.0) > 0.0001) {
        float luma = dot(col, float3(0.299, 0.587, 0.114));
        col = lerp(float3(luma, luma, luma), col, u_saturation);
    }
    if (abs(u_hue) > 0.0001) {
        col = hueRotate(col, u_hue);
    }
    if (abs(u_brightness) > 0.0001) {
        col += u_brightness;
    }
    if (u_vignette > 0.0001) {
        float vd = length(screenUv - 0.5) * 1.41421356;
        col *= 1.0 - u_vignette * smoothstep(0.35, 1.0, vd);
    }
    if (u_cursorPresence > 0.001 && u_cursorEffect > 3.5) {
        col += (float3(0.18, 0.18, 0.18) + col * 0.12) * cursorMask * u_cursorStrength;
    }
    if (u_grain > 0.0001) {
        col += (grainHash(fragCoord + float2(u_seed * 17.0, u_seed * 31.0)) - 0.5) * u_grain;
    }

    return float4(clamp(col, 0.0, 1.0), 1.0);
}
)HLSL";
} // namespace

bool SilkBackground::Init(ID3D11Device* device) {
    if (!device) return false;

    ID3DBlob* vsBlob = nullptr;
    ID3DBlob* psBlob = nullptr;
    ID3DBlob* errBlob = nullptr;

    if (FAILED(D3DCompile(kSilkVS, std::strlen(kSilkVS), nullptr, nullptr, nullptr, "main", "vs_4_0", 0, 0, &vsBlob, &errBlob))) {
        if (errBlob) errBlob->Release();
        return false;
    }
    if (FAILED(D3DCompile(kSilkPS, std::strlen(kSilkPS), nullptr, nullptr, nullptr, "main", "ps_4_0", 0, 0, &psBlob, &errBlob))) {
        if (errBlob) errBlob->Release();
        vsBlob->Release();
        return false;
    }

    HRESULT hr1 = device->CreateVertexShader(vsBlob->GetBufferPointer(), vsBlob->GetBufferSize(), nullptr, &m_vs);
    HRESULT hr2 = device->CreatePixelShader(psBlob->GetBufferPointer(), psBlob->GetBufferSize(), nullptr, &m_ps);
    vsBlob->Release();
    psBlob->Release();
    if (FAILED(hr1) || FAILED(hr2)) {
        Shutdown();
        return false;
    }

    D3D11_BUFFER_DESC cbDesc{};
    cbDesc.ByteWidth = sizeof(SilkConstants);
    cbDesc.Usage = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&cbDesc, nullptr, &m_cb))) {
        Shutdown();
        return false;
    }

    D3D11_RASTERIZER_DESC rsDesc{};
    rsDesc.FillMode = D3D11_FILL_SOLID;
    rsDesc.CullMode = D3D11_CULL_NONE;
    rsDesc.DepthClipEnable = TRUE;
    device->CreateRasterizerState(&rsDesc, &m_rs);

    D3D11_DEPTH_STENCIL_DESC dssDesc{};
    dssDesc.DepthEnable = FALSE;
    dssDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    device->CreateDepthStencilState(&dssDesc, &m_dss);

    return true;
}

void SilkBackground::Shutdown() {
    if (m_dss) { m_dss->Release(); m_dss = nullptr; }
    if (m_rs)  { m_rs->Release();  m_rs  = nullptr; }
    if (m_cb)  { m_cb->Release();  m_cb  = nullptr; }
    if (m_ps)  { m_ps->Release();  m_ps  = nullptr; }
    if (m_vs)  { m_vs->Release();  m_vs  = nullptr; }
}

void SilkBackground::Render(
    ID3D11DeviceContext* ctx,
    float width,
    float height,
    float elapsedSeconds,
    float mouseNormX,
    float mouseNormY,
    float cursorPresence,
    bool arcticBlueMode) {
    if (!ctx || !m_vs || !m_ps || !m_cb || width <= 0.0f || height <= 0.0f) {
        return;
    }

    D3D11_MAPPED_SUBRESOURCE mapped{};
    if (SUCCEEDED(ctx->Map(m_cb, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))) {
        auto* cb = reinterpret_cast<SilkConstants*>(mapped.pData);
        std::memset(cb, 0, sizeof(SilkConstants));

        // Signature Crimson-Scarlet & Ember-Ruby palettes
        const float crimsonPalette[5][3] = {
            { 0.085f, 0.012f, 0.025f },
            { 0.460f, 0.020f, 0.075f },
            { 0.940f, 0.140f, 0.220f },
            { 0.460f, 0.020f, 0.075f },
            { 0.085f, 0.012f, 0.025f }
        };
        const float emberPalette[5][3] = {
            { 0.095f, 0.018f, 0.014f },
            { 0.540f, 0.070f, 0.025f },
            { 0.980f, 0.280f, 0.110f },
            { 0.540f, 0.070f, 0.025f },
            { 0.095f, 0.018f, 0.014f }
        };
        const auto& palette = arcticBlueMode ? emberPalette : crimsonPalette;
        for (int i = 0; i < 5; ++i) {
            cb->colors[i][0] = palette[i][0];
            cb->colors[i][1] = palette[i][1];
            cb->colors[i][2] = palette[i][2];
            cb->colors[i][3] = 1.0f;
        }

        cb->scene[0] = width;
        cb->scene[1] = height;
        cb->scene[2] = elapsedSeconds * 0.33f;
        cb->scene[3] = 5.0f;

        cb->shape[0] = 1.20f;
        cb->shape[1] = 0.40f;
        cb->shape[2] = 0.50f;
        cb->shape[3] = 0.00f;

        cb->surface[0] = 2.40f;
        cb->surface[1] = 1.00f;
        cb->surface[2] = 0.00f;
        cb->surface[3] = 1.00f;

        cb->finish[0] = 0.00f;
        cb->finish[1] = 0.35f;
        cb->finish[2] = 0.000f;
        cb->finish[3] = 0.03f;

        cb->transform[0] = 7.0f;
        cb->transform[1] = 0.00f;
        cb->transform[2] = 0.02f;
        cb->transform[3] = 1.0f;

        cb->space[0] = 0.00f;
        cb->space[1] = 0.00f;
        cb->space[2] = mouseNormX;
        cb->space[3] = mouseNormY;

        cb->cursor[0] = cursorPresence;
        cb->cursor[1] = 2.0f;
        cb->cursor[2] = 0.65f;
        cb->cursor[3] = 0.46f;

        ctx->Unmap(m_cb, 0);
    }

    D3D11_VIEWPORT vp{};
    vp.Width = width;
    vp.Height = height;
    vp.MaxDepth = 1.0f;

    ctx->RSSetViewports(1, &vp);
    ctx->RSSetState(m_rs);
    ctx->OMSetDepthStencilState(m_dss, 0);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->VSSetShader(m_vs, nullptr, 0);
    ctx->PSSetShader(m_ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &m_cb);
    ctx->Draw(3, 0);
}

} // namespace UI
