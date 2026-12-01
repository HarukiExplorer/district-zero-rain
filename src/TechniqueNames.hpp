#pragma once

#include "BossBarrage.hpp"
#include "DistrictBosses.hpp"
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
    SignatureEntry{5,"天窓の瞳"}, SignatureEntry{5,"朱線校閲"}, SignatureEntry{5,"終止の署名"},
    SignatureEntry{2,"鋏降下"}, SignatureEntry{4,"返し波"}
};
static_assert(signatureEntries.size() == static_cast<unsigned>(BossSignature::ValveWake) + 1);

// One name follows a bar from the cockpit through the seal result and into training.
inline constexpr std::array<std::array<std::string_view,8>,5> guardianArtNames{{
    {"終電遮断"}, {"架線渡り","双翼鋏返し"},
    {"三局呼応","交差搬送波","折返し走査","位相転調"},
    {"逆潮水門","返しの水撃","渦芯放流","逆圧吸管","段波越流"},
    {"交差印章","薔薇窓","余白転写","折丁の翼","振り香炉","天窓の瞳","朱線校閲","最後の署名"}
}};
inline constexpr std::string_view phaseTitle(int sector,int phase) {
    if(sector<1 || sector>static_cast<int>(guardianArtNames.size()) || phase<1 || phase>bossFor(sector).phases)
        return {};
    return guardianArtNames[sector-1][phase-1];
}

inline constexpr std::string_view techniqueName(BossSignature kind,int beats) {
    if (kind == BossSignature::Crossing && beats == 1) return "単線遮断";
    if (kind == BossSignature::WingDive && beats == 1) return "片翼降下";
    const auto id = static_cast<unsigned>(kind);
    return id < signatureEntries.size() ? signatureEntries[id].name : std::string_view{};
}

inline constexpr std::string_view techniquePart(BossSignature kind,int phase,int beats,bool reprise) {
    using enum BossSignature;
    switch(kind) {
    case Crossing: return beats==1 ? "単線" : "複線";
    case Doppler: return "偏移周波";
    case PhaseKey: return "位相階段";
    case Spillway: return "弁放水";
    case ValveWake: return "返し波";
    case RelayEcho: return phase==1 ? (reprise?"応答":"呼出") : std::string_view{};
    case Counterflow: return phase==1 ? (reprise?"反転":"放水") : std::string_view{};
    case Seal: return phase==1 ? (reprise?"追印":"押印") : std::string_view{};
    default: return {};
    }
}

} // namespace neon
