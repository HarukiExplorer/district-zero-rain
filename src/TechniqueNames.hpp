#pragma once

#include "BossBarrage.hpp"
#include <array>
#include <string_view>

namespace neon {

// Indexed by the signature ID written into flight records, including the original twelve IDs.
struct SignatureEntry { int sector; std::string_view name; };
inline constexpr std::array signatureEntries{
    SignatureEntry{0,""}, SignatureEntry{1,"複線遮断"}, SignatureEntry{2,"双翼降下"},
    SignatureEntry{3,"中継反響"}, SignatureEntry{4,"逆流放水"}, SignatureEntry{5,"交差印章"},
    SignatureEntry{3,"交差搬送波"}, SignatureEntry{3,"反射走査"}, SignatureEntry{4,"噴上水路"},
    SignatureEntry{4,"渦潮"}, SignatureEntry{5,"薔薇窓"}, SignatureEntry{5,"余白転写"},
    SignatureEntry{3,"偏移周波"}, SignatureEntry{3,"位相階段"}, SignatureEntry{4,"逆圧吸管"},
    SignatureEntry{4,"段波越流"}, SignatureEntry{5,"折丁の翼"}, SignatureEntry{5,"振り香炉"},
    SignatureEntry{5,"天窓の瞳"}, SignatureEntry{5,"朱線校閲"}, SignatureEntry{5,"終止の署名"}
};
static_assert(signatureEntries.size() == static_cast<unsigned>(BossSignature::Coda) + 1);

inline constexpr std::string_view techniqueName(BossSignature kind,int beats) {
    if (kind == BossSignature::Crossing && beats == 1) return "単線遮断";
    if (kind == BossSignature::WingDive && beats == 1) return "片翼降下";
    const auto id = static_cast<unsigned>(kind);
    return id < signatureEntries.size() ? signatureEntries[id].name : std::string_view{};
}

} // namespace neon
