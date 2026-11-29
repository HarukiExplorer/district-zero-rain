#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace neon {

enum class Pilot { Nagi, Kohaku, Shion };

struct PilotInfo {
    std::string_view name, callsign, weapon;
    std::uint32_t accent;
    std::string_view normalFire, focusedFire;
};

inline constexpr std::array<PilotInfo, 3> pilots{{
    {"凪", "INTERCEPTOR", "双連直射", 0x77eee0,
     "左右の砲口から二列の弾を連射。", "二列の弾を機首の正面に集める。"},
    {"琥珀", "KITE", "扇状散弾", 0xffb75e,
     "広角の散弾で横並びの敵を一掃。", "射角を絞り、一機に散弾を集中。"},
    {"紫苑", "ECHO", "誘導針", 0xc9a1ff,
     "直射に添えた誘導針が、近くの敵を追う。", "誘導針が正面の敵を優先して追う。"}
}};

inline constexpr const PilotInfo& pilotInfo(Pilot pilot) {
    return pilots[static_cast<unsigned>(pilot)];
}

inline constexpr Pilot cyclePilot(Pilot current, int direction) {
    const int count = static_cast<int>(pilots.size());
    return static_cast<Pilot>((static_cast<int>(current) + direction % count + count) % count);
}

} // namespace neon
