#pragma once

#include <algorithm>
#include <array>
#include <string_view>

namespace neon {

struct DistrictBoss {
    std::string_view name, callsign;
    int hp, phases, accent;
};

inline constexpr std::array<DistrictBoss, 5> districtBosses{{
    {"番犬", "HOUND", 145, 1, 0xffa569},
    {"渡り鴉", "RAVEN", 185, 1, 0xffcf76},
    {"反響", "REVERB", 240, 2, 0xc6a1ff},
    {"逆潮", "UNDERTOW", 295, 2, 0x78e2cf},
    {"センチネル", "SENTINEL", 500, 3, 0xff7ac2}
}};

inline constexpr const DistrictBoss& bossFor(int sector) {
    return districtBosses[std::clamp(sector, 1, static_cast<int>(districtBosses.size())) - 1];
}

} // namespace neon
