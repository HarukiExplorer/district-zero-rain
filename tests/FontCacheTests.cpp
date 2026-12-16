#include <Tsukino/Core/IO/FileSystem.hpp>
#include <Tsukino/Engine/Asset/AssetManager.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontAsset.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontImporter.hpp>
#include <Tsukino/Engine/Asset/Font/DynamicFontLoader.hpp>

#include <array>
#include <bit>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
using Tsukino::Core::Path;
using Tsukino::IO::FileSystem;
using namespace Tsukino::Asset;

// A parser that allocates first and rejects later also returns nullptr.
// Fail at the allocation itself, without reserving memory if the bug returns.
constexpr std::uint32_t declaredLength = 64 * 1024;
thread_local bool limitAllocations = false;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

void checkTruncatedLength(const Path& badCache, std::array<std::uint32_t, 3> fields) {
    require(FileSystem::WriteBinary(badCache, fields.data(), sizeof(fields)), "Cannot write font fixture");
    DynamicFontLoader loader;
    limitAllocations = true;
    auto asset = loader.Load(badCache);
    limitAllocations = false;
    require(!asset, "A truncated font cache was accepted");
}

void checkJunctionImport() {
    const fs::path root = FileSystem::GetEngineAssetRootPath().ToStdPath();
    const fs::path shared = root.parent_path() / "shared";
    require(fs::equivalent(root, fs::current_path()), "Run inside the temporary Release fixture");
    require(fs::equivalent(root / "LinkedAssets", shared), "Expected the fixture junction");

    const fs::path relative = fs::path("LinkedAssets") / "Default.dfont";
    const Path source(root / relative);
    const Path sharedSource(shared / "Default.dfont");
    const Path cacheDir(root / "Cache");
    const fs::path cachedFile = cacheDir.ToStdPath() / relative;
    const std::vector<std::uint8_t> fontBytes{0x00, 0x01, 0xfe, 0xff};
    require(FileSystem::WriteText(sharedSource, "FaceName = Fixture\nSourceFile = tiny.otf\nSize = 24\n") &&
            FileSystem::WriteBinary(Path(shared / "tiny.otf"), fontBytes.data(), fontBytes.size()),
            "Cannot create private source files");
    const auto original = FileSystem::ReadBinary(sharedSource);

    require(FileSystem::ToEngineRelativePath(source).ToStdPath() == relative,
            "The junction did not retain its logical cache key");
    require(FileSystem::ToCacheRelativePath(source).ToStdPath() == relative,
            "Linked assets must retain their logical path under Cache");
    const auto external = FileSystem::ToCacheRelativePath(sharedSource).ToStdPath();
    require(FileSystem::ToEngineRelativePath(sharedSource).ToStdPath() == sharedSource.ToStdPath(),
            "A sibling folder was misidentified as part of the engine");
    require(!external.empty() && external.is_relative() && *external.begin() == "External",
            "An external absolute path could escape the cache root");
    const auto parent = FileSystem::ToCacheRelativePath(Path("../shared/Default.dfont")).ToStdPath().lexically_normal();
    require(!parent.empty() && parent.is_relative() && *parent.begin() != "..",
            "A parent path could escape the cache root");
    AssetManager assets;
    assets.Initialize();
    limitAllocations = true;
    const auto handle = assets.Load(source);
    limitAllocations = false;
    require(handle.IsValid(), "Cannot load a junction-backed font");
    require(fs::is_regular_file(cachedFile) && !fs::equivalent(cachedFile, sharedSource.ToStdPath()),
            "The cache was not written under the requested directory");
    require(FileSystem::ReadBinary(sharedSource) == original, "Import changed the shared source");

    const auto font = std::dynamic_pointer_cast<DynamicFontAsset>(assets.Get(handle));
    require(font && font->faceName == "Fixture" && font->pixelSize == 24.f && font->fontFileData == fontBytes,
            "Valid font cache did not round-trip");

    fs::remove(cachedFile);
    fs::create_hard_link(sharedSource.ToStdPath(), cachedFile);
    DynamicFontImporter importer;
    require(!importer.Import(source, cacheDir), "Import accepted an output alias of its source");
    require(FileSystem::ReadBinary(sharedSource) == original, "Import wrote through the output alias");
}
} // namespace

void* operator new(std::size_t size) {
    if (limitAllocations && size >= declaredLength) throw std::bad_alloc{};
    if (void* data = std::malloc(size ? size : 1)) return data;
    throw std::bad_alloc{};
}
void operator delete(void* data) noexcept { std::free(data); }
void operator delete(void* data, std::size_t) noexcept { std::free(data); }

int main() {
    try {
        checkJunctionImport();
        const Path badCache = FileSystem::GetAssetRootPath() / "truncated.dfont";
        checkTruncatedLength(badCache, {declaredLength, 0, 0});
        // A valid point size reaches the data-length check even on engines
        // that reject zero or non-finite sizes before reading that field.
        checkTruncatedLength(badCache, {0, std::bit_cast<std::uint32_t>(24.f), declaredLength});
        std::cout << "Font cache checks passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
