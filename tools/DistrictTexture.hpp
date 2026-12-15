#pragma once

#include <Tsukino/Engine/Asset/Texture/TextureImporter.hpp>

// These atlases are viewed obliquely in the street pass or frequently
// reduced to a few dozen pixels in flight. Ship their filtered levels in
// the KTX so that entering a district never needs a CPU downsample.
inline Tsukino::Asset::TextureImporter districtTextureImporter() {
    auto rules=Tsukino::Core::CreateRef<Tsukino::Asset::TextureImportRules>();
    Tsukino::Asset::TextureImportRule painted;
    painted.generateMips=true;
    rules->Add("Assets/Art/district-roofs",painted);
    rules->Add("Assets/Art/flyby-facade",painted);
    rules->Add("Assets/Art/district-relays",painted);
    rules->Add("Assets/Art/scout",painted);
    rules->Add("Assets/Art/lancer",painted);
    rules->Add("Assets/Art/console-plates",painted);
    rules->Add("Assets/Art/console-instruments",painted);
    rules->Add("Assets/Art/console-housing",painted);
    rules->Add("Assets/Art/console-columns",painted);
    rules->Add("Assets/Art/console-controls",painted);
    rules->Add("Assets/Art/console-wireless",painted);
    rules->Add("Assets/Art/station-badges",painted);
    rules->Add("Assets/Art/navigation-bezel",painted);
    rules->Add("Assets/Art/flight-logbook",painted);
    rules->Add("Assets/Art/station-signals",painted);
    return Tsukino::Asset::TextureImporter{rules};
}
