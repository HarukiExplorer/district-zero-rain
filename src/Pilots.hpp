#pragma once

#include <array>
#include <cstdint>
#include <string_view>

namespace neon {

enum class Pilot { Nagi, Kohaku, Shion };

struct PilotInfo {
    std::string_view name, callsign, weapon;
    std::uint32_t accent;
};

inline constexpr std::array<PilotInfo, 3> pilots{{
    {"凪", "INTERCEPTOR", "双連直射", 0x77eee0},
    {"琥珀", "KITE", "扇状散弾", 0xffb75e},
    {"紫苑", "ECHO", "誘導針", 0xc9a1ff}
}};

inline constexpr const PilotInfo& pilotInfo(Pilot pilot) {
    return pilots[static_cast<unsigned>(pilot)];
}

inline constexpr Pilot cyclePilot(Pilot current, int direction) {
    const int count = static_cast<int>(pilots.size());
    return static_cast<Pilot>((static_cast<int>(current) + direction % count + count) % count);
}

} // namespace neon
