#pragma once

#include <Tsukino/Engine/Asset/Texture/TextureImporter.hpp>

// These two atlases are viewed obliquely in the street pass and are often
// reduced to a few dozen pixels in flight. Ship their filtered levels in
// the KTX so that entering a district never needs a CPU downsample.
inline Tsukino::Asset::TextureImporter districtTextureImporter() {
    auto rules=Tsukino::Core::CreateRef<Tsukino::Asset::TextureImportRules>();
    Tsukino::Asset::TextureImportRule painted;
    painted.generateMips=true;
    rules->Add("Assets/Art/district-roofs",painted);
    rules->Add("Assets/Art/flyby-facade",painted);
    return Tsukino::Asset::TextureImporter{rules};
}
