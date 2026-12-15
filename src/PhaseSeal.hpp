#pragma once

#include "TechniqueNames.hpp"
#include <bitset>

namespace neon {

struct PhaseSeal {
    int taken{}, attempted{}, newDecodes{};
    std::bitset<64> decoded; // Order in the current flight, independent of personal bests.
    bool eligible{};
    int interception{}; // The first drone shot down on this health bar.

    // Practice can begin on the second half of a district or inside a
    // fight. Keep bit zero tied to the actual first attempt. This offset
    // is never part of a saved campaign, which always starts at bar one.
    int skipped{};
    enum class Mark { Blank, Broken, Decoded };
    Mark mark(int ordinal) const {
        const int index=ordinal-skipped;
        if(index<0 || index>=attempted || index>=int(decoded.size())) return Mark::Blank;
        return decoded.test(index)?Mark::Decoded:Mark::Broken;
    }

    void begin(int before=0) {
        if(!attempted) skipped=before;
        ++attempted;
        eligible = true;
        interception = 0;
    }

    static int reward(int sector, int phase, Difficulty difficulty) {
        return (sector + phase) * 250 * (2 + int(difficultyIndex(difficulty)));
    }

    int finish(int sector, int phase, Difficulty difficulty) {
        if (!eligible) return 0;
        eligible = false;
        if(attempted>0 && attempted<=int(decoded.size())) decoded.set(attempted-1);
        ++taken;
        return reward(sector,phase,difficulty);
    }
};

} // namespace neon
