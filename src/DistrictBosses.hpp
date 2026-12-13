#pragma once

#include "Language.hpp"

#include <algorithm>
#include <array>
#include <string_view>

namespace neon {

struct DistrictBoss {
    std::string_view name, callsign, pilotName;
    int hp, phases, accent;
    std::array<int,3> interceptionBars{};

    std::string_view romanizedPilot{};

    constexpr std::string_view hull(Language lang) const {
        return lang==Language::English ? callsign : name;
    }
    constexpr std::string_view pilot(Language lang) const {
        return lang==Language::English ? romanizedPilot : pilotName;
    }
    constexpr int phaseHp(int phase) const {
        if(interceptionBars[0] && phase>=1 && phase<=int(interceptionBars.size()))
            return interceptionBars[phase-1];
        // Distribute odd points to the opening bars of an evenly divided encounter.
        return hp / phases + (phase <= hp % phases ? 1 : 0);
    }
};

inline constexpr std::array<DistrictBoss, 5> districtBosses{{
    {"番犬", "HOUND", "長谷川", 1440, 3, 0xffa569, {}, "Hasegawa"},
    {"渡り鴉", "RAVEN", "燕", 1590, 3, 0xffcf76, {}, "Tsubame"},
    {"反響", "REVERB", "朔", 2800, 4, 0xc6a1ff, {}, "Saku"},
    {"逆潮", "UNDERTOW", "巴", 4000, 5, 0x78e2cf, {}, "Tomoe"},
    {"センチネル", "SENTINEL", "榛名", 6560, 8, 0xff7ac2, {}, "Haruna"}
}};

inline constexpr int FinalSector = static_cast<int>(districtBosses.size());
inline constexpr int ExtraSector = FinalSector + 1;

inline constexpr DistrictBoss observatoryGuardian{"天球儀","ORRERY","冴",10600,10,0xffc083, {}, "Sae"};

inline constexpr const DistrictBoss& bossFor(int sector) {
    if(sector==ExtraSector) return observatoryGuardian;
    return districtBosses[std::clamp(sector, 1, static_cast<int>(districtBosses.size())) - 1];
}

} // namespace neon
