#pragma once

#include "Difficulty.hpp"
#include "DistrictMidbosses.hpp"

#include <array>
#include <bit>
#include <cstdint>

namespace neon {

enum class BarGrade { Unseen, Cleared, Rehearsed, InFlight };

// A bar always keeps its strongest result. A clean practice clear is useful
// progress, but only a clean story or Extra run can light the gold seal.
struct EncounterMarks {
    std::uint16_t cleared{}, decoded{}, inFlight{};

    bool operator==(const EncounterMarks&) const = default;
    static constexpr unsigned bit(int phase) {
        return phase>=1 && phase<=16 ? 1u<<(phase-1) : 0;
    }
    BarGrade grade(int phase) const {
        const auto flag=bit(phase);
        if(inFlight&flag) return BarGrade::InFlight;
        if(decoded&flag) return BarGrade::Rehearsed;
        if(cleared&flag) return BarGrade::Cleared;
        return BarGrade::Unseen;
    }
    int decodedCount() const { return std::popcount(decoded); }
    bool mark(int phase,bool clean,bool practice) {
        const auto flag=bit(phase);
        const auto before=grade(phase);
        cleared|=flag;
        if(clean) {
            decoded|=flag;
            if(!practice) inFlight|=flag;
        }
        return grade(phase)!=before;
    }
};

struct EncounterLog {
    // Extra uses a single fixed difficulty. It shares no rows with the campaign.
    static constexpr int slots=int(districtBosses.size()*allDifficulties.size())+1;
    std::array<std::array<EncounterMarks,2>,slots> districts{};

    bool operator==(const EncounterLog&) const = default;
    static constexpr int index(int sector,Difficulty rank) {
        return sector==ExtraSector ? slots-1 : int(difficultyIndex(rank))*FinalSector+sector-1;
    }
    const EncounterMarks& marks(int sector,Difficulty rank,bool midboss) const {
        return districts[index(sector,rank)][midboss];
    }
    bool mark(int sector,Difficulty rank,bool midboss,int phase,bool clean,bool practice) {
        return districts[index(sector,rank)][midboss].mark(phase,clean,practice);
    }
};

} // namespace neon
