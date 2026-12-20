#pragma once
#include <d3d11.h>
#include <array>
#include "imgui.h"

namespace UI {

struct CardTexture {
    ID3D11ShaderResourceView* srv = nullptr;
    ImVec2 size{1.0f, 1.0f};
};

class TextureGen {
public:
    static bool CreateCardTextures(ID3D11Device* device, std::array<CardTexture, 6>& outTextures);
    static void ReleaseCardTextures(std::array<CardTexture, 6>& textures);
};

} // namespace UI
