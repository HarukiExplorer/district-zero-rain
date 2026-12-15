#pragma once

#include "Difficulty.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"
#include "Pilots.hpp"
#include "ExpressRun.hpp"
#include <algorithm>
#include <array>

namespace neon {

// Scores and route marks belong to the pilot that earned them, even
// after changing seats on the same difficulty. Seal counts compare
// single flights. Decoding more techniques in drills cannot raise them.
struct PilotRecord {
    int score{},cleared{},seals{};
    bool operator==(const PilotRecord&) const = default;

    static constexpr int length(bool extra) { return extra?1:FinalSector; }
    static constexpr int available(bool extra,int cleared) {
        int count=0;
        for(int i=1;i<=cleared;++i) {
            const int stage=extra?ExtraSector:i;
            count+=midbossFor(stage).phases+bossFor(stage).phases;
        }
        return count;
    }
    static constexpr int total(bool extra) { return available(extra,length(extra)); }
    bool finished(bool extra) const { return cleared==length(extra); }
    bool complete(bool extra) const { return finished(extra) && seals==total(extra); }
    bool valid(bool extra) const {
        return score>0 && cleared>=0 && cleared<=length(extra) && seals>=0 &&
               seals<=available(extra,std::min(cleared+1,length(extra)));
    }
    void include(const PilotRecord& other) {
        score=std::max(score,other.score);
        cleared=std::max(cleared,other.cleared);
        seals=std::max(seals,other.seals);
    }
};

// A partial game can set an overall record. A district record, however,
// always represents a completed district at the same difficulty.
struct FlightBests {
    std::array<int,allDifficulties.size()> bestScores{};
    int extraBest{};
    ExpressRecords express;
    std::array<std::array<int,FinalSector>,allDifficulties.size()> districtScores{};
    std::array<std::array<PilotRecord,pilots.size()>,allDifficulties.size()+1> careers{};
    static constexpr std::size_t route(Difficulty level,bool extra) {
        return extra?allDifficulties.size():difficultyIndex(level);
    }
    const PilotRecord& personal(Pilot pilot,Difficulty level,bool extra) const {
        return careers[route(level,extra)][static_cast<std::size_t>(pilot)];
    }
    void creditPilot(Pilot pilot,Difficulty level,bool extra,const PilotRecord& run) {
        if(run.valid(extra)) careers[route(level,extra)][static_cast<std::size_t>(pilot)].include(run);
    }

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
