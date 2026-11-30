#pragma once

#include "DistrictBosses.hpp"

namespace neon {

inline constexpr std::array<DistrictBoss, 5> districtMidbosses{{
    {"切符鋏", "CLIPPER", "杏", 64, 1, 0xf4bb72},
    {"綱渡り", "HIGHWIRE", "弦", 78, 1, 0x7ac8ff},
    {"音叉", "TUNING FORK", "透子", 90, 1, 0xc7a5ff},
    {"浮標", "BUOY", "汀", 102, 1, 0xb2df89},
    {"封蝋", "WAX SEAL", "硯", 118, 1, 0xff927f}
}};

inline constexpr const DistrictBoss& midbossFor(int sector) {
    return districtMidbosses[std::clamp(sector, 1, static_cast<int>(districtMidbosses.size())) - 1];
}

} // namespace neon
