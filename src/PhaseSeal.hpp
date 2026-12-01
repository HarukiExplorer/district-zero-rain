#pragma once

#include "DistrictBosses.hpp"
#include "GuardianScore.hpp"
#include "TechniqueNames.hpp"

namespace neon {

inline std::string_view phaseTitle(int sector, int phase) {
    if (sector < 1 || sector > int(districtBosses.size()) || phase < 1 || phase > bossFor(sector).phases)
        return {};
    if (sector == 1) return "閉鎖踏切";
    return techniqueName(guardianTechnique(sector,phase,0),phase == 1 ? 1 : 2);
}

struct PhaseSeal {
    int taken{}, attempted{};
    bool eligible{};

    void begin() {
        ++attempted;
        eligible = true;
    }

    int finish(int sector, int phase, Difficulty difficulty) {
        if (!eligible) return 0;
        eligible = false;
        ++taken;
        return (sector + phase) * 250 * (2 + int(difficultyIndex(difficulty)));
    }
};

} // namespace neon
