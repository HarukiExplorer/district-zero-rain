#include "AssetStream.hpp"
#include <Tsukino/Core/IO/FileSystem.hpp>

#ifdef DISTRICT_ZERO_EMBEDDED_EFFECTS
#if defined(__APPLE__)
#include "EffectArchive.hpp"
#include <iterator>
#include <mach-o/getsect.h>
#include <mach-o/ldsyms.h>
#else
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
#include <string_view>
#include <utility>
#endif

namespace Tsukino::IO::detail {

SDL_IOStream* OpenForRead(const Tsukino::Core::Path& path) noexcept {
#ifdef DISTRICT_ZERO_EMBEDDED_EFFECTS
    const auto& file = path.string();
    if (file.ends_with(".wav")) {
        static const std::string directory = (FileSystem::GetAssetRootPath() / "Assets/Audio").string() + "/";
        if (file.starts_with(directory)) {
            const auto filename = std::string_view(file).substr(directory.size());
#if defined(__APPLE__)
            using Key = std::size_t;
#else
            using Key = const char*;
#endif
            static constexpr std::pair<std::string_view, Key> resources[] = {
#include "DistrictZeroRainEmbeddedEffects.inc"
            };
            for (const auto& [name, key] : resources) {
                if (filename != name) continue;
#if defined(__APPLE__)
                unsigned long length = 0;
                const auto* base = getsectiondata(&_mh_execute_header, "__TEXT", "__dzr_audio", &length);
                if (!base) return nullptr;
                const auto wave = EffectBytes({base, length}, std::size(resources), key);
                const auto* data = wave.data();
                const auto size = wave.size();
#else
                const auto resource = FindResourceA(nullptr, key, MAKEINTRESOURCEA(10)); // RT_RCDATA
                if (!resource) return nullptr;
                const void* data = LockResource(LoadResource(nullptr, resource));
                const DWORD size = SizeofResource(nullptr, resource);
#endif
                return data && size ? SDL_IOFromConstMem(data, size) : nullptr;
            }
        }
    }
#endif
    return SDL_IOFromFile(path.string().c_str(), "rb");
}

} // namespace Tsukino::IO::detail
