#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace neon::music {

struct LoopPoints {
    std::uint32_t begin, end, sampleRate;
};

// Our mastered FLACs place a 16-byte APPLICATION payload immediately after
// STREAMINFO: "DZRL", first loop frame, exclusive end, baked crossfade length.
// All offsets count stereo sample frames at the recording's original rate.
inline constexpr std::size_t LoopHeaderBytes = 62;

inline std::optional<LoopPoints> readLoopPoints(std::span<const std::uint8_t> bytes) {
    if (bytes.size() < LoopHeaderBytes || !std::equal(bytes.begin(), bytes.begin() + 4, "fLaC"))
        return std::nullopt;

    const auto word = [&](std::size_t at) -> std::uint32_t {
        return (std::uint32_t{bytes[at]} << 24) | (std::uint32_t{bytes[at + 1]} << 16) |
               (std::uint32_t{bytes[at + 2]} << 8) | bytes[at + 3];
    };
    constexpr std::uint32_t ApplicationHeader = (2u << 24) | 16u;
    if (word(4) != 34 || (word(42) & 0x7fffffff) != ApplicationHeader ||
        !std::equal(bytes.begin() + 46, bytes.begin() + 50, "DZRL"))
        return std::nullopt;

    const std::uint32_t rate = word(18) >> 12;
    const std::uint64_t length = (std::uint64_t{bytes[21] & 0x0fu} << 32) | word(22);
    const auto begin = word(50), end = word(54), fade = word(58);
    if (rate == 0 || begin >= end || end > length || fade == 0 || fade > begin || fade > end - begin)
        return std::nullopt;
    return LoopPoints{begin, end, rate};
}

}  // namespace neon::music
