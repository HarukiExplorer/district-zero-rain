#pragma once

#include "Difficulty.hpp"
#include "DistrictBosses.hpp"
#include "ExpressRun.hpp"
#include <algorithm>
#include <array>

namespace neon {

// A partial game can set an overall record. A district record, however,
// always represents a completed district at the same difficulty.
struct FlightBests {
    std::array<int,allDifficulties.size()> bestScores{};
    int extraBest{};
    ExpressRecords express;
    std::array<std::array<int,FinalSector>,allDifficulties.size()> districtScores{};

    bool operator==(const FlightBests&) const = default;
    int bestFor(Difficulty level,bool extra=false) const {
        return extra ? extraBest : bestScores[difficultyIndex(level)];
    }
    void credit(Difficulty level,bool extra,int score) {
        auto& best=extra ? extraBest : bestScores[difficultyIndex(level)];
        best=std::max(score,best);
    }
    int& district(Difficulty level,int sector) {
        return districtScores[difficultyIndex(level)][sector-1];
    }
};

struct DistrictResult {
    int points{},previous{};
    bool operator==(const DistrictResult&) const = default;
};

struct FlightReport {
    // The cumulative high score can advance on disk mid-flight. Keep the
    // original comparison until this specific run has ended.
    int previousBest{-1};
    int restarts{}; // Zero is the only score-eligible campaign.
    std::array<DistrictResult,FinalSector> districts{};
    bool operator==(const FlightReport&) const = default;

    void complete(FlightBests& book,Difficulty rank,int sector,int score) {
        if(sector<1 || sector>FinalSector) return;
        auto& best=book.district(rank,sector);
        districts[sector-1]={score,best};
        if(!restarts) best=std::max(best,score);
    }

    void resume(int bankedScore,int currentBest) {
        // The player can set a higher record in another campaign while
        // a flight is suspended. Its own mid-run score isn't a new rival.
        if(previousBest<0 || currentBest>bankedScore)
            previousBest=std::max(previousBest,currentBest);
    }
};

} // namespace neon
