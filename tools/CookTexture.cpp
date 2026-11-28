#include <Tsukino/Core/Path.hpp>
#include <Tsukino/Engine/Asset/Texture/TextureImporter.hpp>

#include <filesystem>
#include <iostream>

int wmain(int argc, wchar_t* argv[]) {
    if (argc != 3) {
        std::wcerr << L"Usage: CookTexture <staged PNG> <output directory>\n";
        return 1;
    }
    const Tsukino::Core::Path input{std::filesystem::path(argv[1])};
    const Tsukino::Core::Path output{std::filesystem::path(argv[2])};
    if (!Tsukino::Asset::TextureImporter{}.Import(input, output)) {
        std::wcerr << L"Could not cook " << argv[1] << L" into " << argv[2] << L'\n';
        return 1;
    }
    return 0;
}
