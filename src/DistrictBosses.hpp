#pragma once

#include <algorithm>
#include <array>
#include <string_view>

namespace neon {

struct DistrictBoss {
    std::string_view name, callsign, pilotName;
    int hp, phases, accent;

    // Distribute odd points to the opening bars, preserving the encounter's full durability.
    constexpr int phaseHp(int phase) const {
        return hp / phases + (phase <= hp % phases ? 1 : 0);
    }
};

inline constexpr std::array<DistrictBoss, 5> districtBosses{{
    {"番犬", "HOUND", "長谷川", 600, 1, 0xffa569},
    {"渡り鴉", "RAVEN", "燕", 850, 2, 0xffcf76},
    {"反響", "REVERB", "朔", 1160, 2, 0xc6a1ff},
    {"逆潮", "UNDERTOW", "巴", 1320, 2, 0x78e2cf},
    {"センチネル", "SENTINEL", "榛名", 2010, 3, 0xff7ac2}
}};

inline constexpr const DistrictBoss& bossFor(int sector) {
    return districtBosses[std::clamp(sector, 1, static_cast<int>(districtBosses.size())) - 1];
}

} // namespace neon
