#pragma once

#include <Tsukino/Engine/Asset/Texture/TextureImporter.hpp>

// Store the filtered levels with the painting. Otherwise GetTexture
// downsamples a single-level image on the same frame as the first draw.
// This covers the portraits in the hangar as well as the instrument tiles.
inline Tsukino::Asset::TextureImporter districtTextureImporter() {
    auto rules=Tsukino::Core::CreateRef<Tsukino::Asset::TextureImportRules>();
    Tsukino::Asset::TextureImportRule painted;
    painted.generateMips=true;
    rules->Add("Assets/Art/",painted);
    return Tsukino::Asset::TextureImporter{rules};
}
