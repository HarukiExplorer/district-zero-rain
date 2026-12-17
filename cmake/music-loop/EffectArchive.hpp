#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

namespace Tsukino::IO::detail {

// The Mach-O assembler writes N + 1 little-endian byte offsets before the
// recordings. The last offset is the end of the bank, including the table.
inline std::span<const std::uint8_t> EffectBytes(std::span<const std::uint8_t> bank,
                                                std::size_t count, std::size_t slot) noexcept {
    if (slot >= count || count >= bank.size() / 4) return {};
    const auto offset = [&](std::size_t n) -> std::size_t {
        const auto* p = bank.data() + 4 * n;
        return std::uint32_t(p[0]) | (std::uint32_t(p[1]) << 8) |
               (std::uint32_t(p[2]) << 16) | (std::uint32_t(p[3]) << 24);
    };
    const auto first = offset(slot), last = offset(slot + 1);
    if (offset(0) != 4 * (count + 1) || offset(count) != bank.size() ||
        first < offset(0) || first >= last || last > bank.size()) return {};
    return bank.subspan(first, last - first);
}

} // namespace Tsukino::IO::detail
