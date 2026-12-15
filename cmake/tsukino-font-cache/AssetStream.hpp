#pragma once

#include <SDL3/SDL_iostream.h>
#include <Tsukino/Core/Path.hpp>

namespace Tsukino::IO::detail {

// Shares the engine's asset lookup, including the executable's embedded cues.
// Each successful open owns a fresh cursor. The caller must SDL_CloseIO it.
SDL_IOStream* OpenForRead(const Tsukino::Core::Path& path) noexcept;

} // namespace Tsukino::IO::detail
