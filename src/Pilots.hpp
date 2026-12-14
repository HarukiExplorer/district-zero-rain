#pragma once

#include "Language.hpp"

#include <array>
#include <cstdint>
#include <string_view>

namespace neon {

enum class Pilot { Nagi, Kohaku, Shion };

// Keep the explanation on one line if possible. On a smaller display,
// break at the phrase boundary chosen in each language.
struct FireCaption {
    std::string_view lead,tail;
    constexpr bool empty() const { return lead.empty() || tail.empty(); }
};

struct PilotInfo {
    std::string_view name, callsign, weapon;
    std::uint32_t accent;
    FireCaption normalFire,focusedFire;
    std::string_view bombName,bombAction;
};

inline constexpr std::array<PilotInfo, 3> pilots{{
    {"凪", "INTERCEPTOR", "双連直射", 0x77eee0,
     {"左右の砲口から","二列の弾を連射。"}, {"二列の弾を","機首の正面に集める。"},
     "双軌レール", "正面を貫き、弾幕に一直線の道を開く。"},
    {"琥珀", "KITE", "扇状散弾", 0xffb75e,
     {"広角の散弾で","横並びの敵を一掃。"}, {"射角を絞り、","一機に散弾を集中。"},
     "橙花爆雷", "五つの爆雷が中央から左右へ順に炸裂。"},
    {"紫苑", "ECHO", "誘導針", 0xc9a1ff,
     {"直射と誘導針で","近くの敵も狙う。"}, {"誘導針が正面の敵を","優先して追う。"},
     "残響連鎖", "近くの敵から最大三機へパルスをつなぐ。"}
}};

inline constexpr std::array<PilotInfo,3> englishPilots{{
    {"Nagi", pilots[0].callsign, "Twin shot", pilots[0].accent,
     {"Fire two streams,","one from each wing."}, {"Bring both streams","together up front."},
     "Twin Rails", "Punch a straight path through the barrage."},
    {"Kohaku", pilots[1].callsign, "Wide shot", pilots[1].accent,
     {"Sweep a wide arc","across the formation."}, {"Narrow the fan","onto a single target."},
     "Amber Bloom", "Five blasts ripple out from the center."},
    {"Shion", pilots[2].callsign, "Seekers", pilots[2].accent,
     {"Side needles home in","on nearby foes."}, {"Needles favor targets","straight ahead."},
     "Chain Echo", "Chain a pulse through up to three foes."}
}};

inline constexpr const PilotInfo& pilotInfo(Pilot pilot,Language language=Language::Japanese) {
    return (language==Language::English ? englishPilots : pilots)[static_cast<unsigned>(pilot)];
}

inline constexpr Pilot cyclePilot(Pilot current, int direction) {
    const int count = static_cast<int>(pilots.size());
    return static_cast<Pilot>((static_cast<int>(current) + direction % count + count) % count);
}

} // namespace neon
