#pragma once

#include "DistrictBosses.hpp"

namespace neon {

// Point-blank focused fire should still leave time for the last beat to unfold.
// A longer tell earns time on its own bar, without prolonging the other techniques.
inline constexpr DistrictBoss interception(std::string_view name,std::string_view callsign,
                                          std::string_view pilot,std::string_view romanizedPilot,
                                          int accent,std::array<int,3> bars) {
    return {name,callsign,pilot,bars[0]+bars[1]+bars[2],3,accent,bars,romanizedPilot};
}

inline constexpr std::array<DistrictBoss, 5> districtMidbosses{{
    interception("切符鋏", "CLIPPER", "杏", "Anzu", 0xf4bb72, {272,174,238}),
    interception("綱渡り", "HIGHWIRE", "弦", "Gen", 0x7ac8ff, {236,235,185}),
    interception("音叉", "TUNING FORK", "透子", "Toko", 0xc7a5ff, {258,200,258}),
    interception("浮標", "BUOY", "汀", "Migiwa", 0xb2df89, {250,216,262}),
    interception("封蝋", "WAX SEAL", "硯", "Suzuri", 0xff927f, {266,234,270})
}};

inline constexpr DistrictBoss observatoryMidboss{"測星儀","ASTROLABE","律花",2500,5,0x9be9ff,{},"Rikka"};

inline constexpr const DistrictBoss& midbossFor(int sector) {
    if(sector==ExtraSector) return observatoryMidboss;
    return districtMidbosses[std::clamp(sector, 1, static_cast<int>(districtMidbosses.size())) - 1];
}

} // namespace neon
