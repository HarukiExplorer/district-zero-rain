#pragma once

#include "DistrictBosses.hpp"

namespace neon {

inline constexpr std::array<DistrictBoss, 5> districtMidbosses{{
    {"切符鋏", "CLIPPER", "杏", 522, 3, 0xf4bb72},
    {"綱渡り", "HIGHWIRE", "弦", 555, 3, 0x7ac8ff},
    {"音叉", "TUNING FORK", "透子", 600, 3, 0xc7a5ff},
    {"浮標", "BUOY", "汀", 648, 3, 0xb2df89},
    {"封蝋", "WAX SEAL", "硯", 702, 3, 0xff927f}
}};

inline constexpr DistrictBoss observatoryMidboss{"測星儀","ASTROLABE","律花",2500,5,0x9be9ff};

inline constexpr const DistrictBoss& midbossFor(int sector) {
    if(sector==6) return observatoryMidboss;
    return districtMidbosses[std::clamp(sector, 1, static_cast<int>(districtMidbosses.size())) - 1];
}

} // namespace neon
