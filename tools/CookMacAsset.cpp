#include <Tsukino/Engine/Asset/Font/DynamicFontImporter.hpp>
#include <Tsukino/Engine/Asset/Model/ModelImporter.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureImporter.hpp>
#include <iostream>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: CookMacAsset <staged asset> <output directory>\n";
        return 1;
    }
    const Tsukino::Core::Path source(argv[1]), destination(argv[2]);
    using namespace Tsukino::Asset;
    const auto ext = source.extension();
    if (ext == ".png" && TextureImporter{}.Import(source, destination)) return 0;
    if (ext == ".dfont" && DynamicFontImporter{}.Import(source, destination)) return 0;
    if (ext == ".obj" && ModelImporter{}.Import(source, destination)) return 0;
    std::cerr << "Could not cook " << source.string() << '\n';
    return 1;
}
