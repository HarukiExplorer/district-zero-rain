#pragma once

#include "BossBarrage.hpp"
#include "DistrictBosses.hpp"
#include "DistrictMidbosses.hpp"
#include "GuardianScore.hpp"
#include "Pilots.hpp"
#include "TechniqueNames.hpp"
#include <algorithm>
#include <cmath>
#include <string_view>
#include <vector>

namespace neon {

// Normalized horizontal coordinates keep a captured lock usable in either layout.
struct TechniqueTake {
    BossSignature kind{};
    Difficulty difficulty{};
    Pilot pilot{};
    int sector{}, phase{}, beats{}, side{}, volley{}, power{};
    float focusX{}, focusY{}, playerX{}, playerY{}, bossY{}, drift{}, warning{};
    bool legacy{}; // A v1 take preserves its original single-pattern title and replay.
    bool fullField{true};
    bool crossfireEnabled{true};
    bool revisedSteps{true};
    bool distinctFigures{true};
    bool authoredActions{true};
    bool mobileCounter{true};
    bool fieldControl{true};
    bool liveAmmunition{true};
    bool phrasedBanks{true};
    bool relayReplies{true};
    bool ruledSeal{true};
    SealStroke sealStroke{SealStroke::Down};
    // Personal best for this exercise, shared only across new locks with
    // the same pilot, difficulty and rules. Never part of the shot plan.
    static constexpr int CleanGoal=3;
    int perfectRun{};

    bool hasStepVariants() const {
        using enum BossSignature;
        return kind==RouteSwitch || kind==RavenSlip || kind==Doppler || kind==PhaseKey ||
               kind==Breakwater || kind==Palimpsest || kind==Coda;
    }

    bool operator==(const TechniqueTake&) const = default;
    bool midboss() const { return isMidbossSignature(kind); }
    int cueCount() const { return std::max(1,score().orderedPreviewCount()); }
    std::string_view rankName() const { return isObservatoryArt(kind) ? "Extra" : difficultyName(difficulty); }
    bool sameExercise(const TechniqueTake& b) const {
        const auto aPlan=score(), bPlan=b.score();
        return kind==b.kind && difficulty==b.difficulty && pilot==b.pilot && phase==b.phase && beats==b.beats &&
               legacy==b.legacy && aPlan.fullField==bPlan.fullField && aPlan.reprise==bPlan.reprise &&
               aPlan.distinctFigures==bPlan.distinctFigures &&
               aPlan.mobileCounter==bPlan.mobileCounter &&
               aPlan.fieldControl==bPlan.fieldControl &&
               aPlan.liveAmmunition==bPlan.liveAmmunition &&
               aPlan.phrasedBanks==bPlan.phrasedBanks &&
               aPlan.relayTrio()==bPlan.relayTrio() &&
               aPlan.rulesMargin()==bPlan.rulesMargin() &&
               (!aPlan.rulesMargin() || aPlan.marginTips()==bPlan.marginTips()) &&
               (!aPlan.hasActionVariant() || aPlan.authoredActions==bPlan.authoredActions) &&
               aPlan.crossfireEnabled==bPlan.crossfireEnabled && (!hasStepVariants() || revisedSteps==b.revisedSteps);
    }
    SignaturePlan score() const {
        SignaturePlan p{};
        p.kind=kind; p.difficulty=difficulty; p.phase=phase; p.beats=beats; p.side=side;
        p.legacyRecording=legacy;
        p.revisedSteps=revisedSteps && !legacy;
        p.distinctFigures=distinctFigures && !legacy;
        p.authoredActions=authoredActions && p.distinctFigures;
        p.mobileCounter=mobileCounter && !legacy;
        p.fieldControl=fieldControl && p.mobileCounter;
        p.liveAmmunition=liveAmmunition && p.fieldControl;
        p.phrasedBanks=phrasedBanks && p.liveAmmunition;
        p.relayReplies=relayReplies && p.phrasedBanks;
        p.ruledSeal=ruledSeal && p.phrasedBanks;
        p.sealStroke=sealStroke;
        p.fullField=fullField && !legacy;
        p.crossfireEnabled=crossfireEnabled && p.fullField && difficulty==Difficulty::Ultimate;
        if(!legacy) p.setReprise(volley);
        return p;
    }
    SignaturePlan plan(float width,float height) const {
        auto p=score();
        p.width=width; p.height=height; p.focus={focusX*width,focusY};
        if(p.rulesMargin() && playerY!=focusY) p.sealSightY=playerY;
        return p;
    }
    std::string_view name(Language lang=Language::Japanese) const {
        return legacy || isEncore(kind) ? techniqueName(kind,beats,lang) : phaseTitle(sector,phase,midboss(),lang);
    }
    std::string_view part(Language lang=Language::Japanese) const {
        return legacy ? Phrase{"旧記録","Archive"}.in(lang) : techniquePart(kind,phase,beats,score().reprise,lang);
    }
    bool archivedSteps() const { return hasStepVariants() && !revisedSteps; }
    bool valid() const {
        const auto id=static_cast<unsigned>(kind);
        return (sealStroke==SealStroke::Paired || sealStroke==SealStroke::Down || sealStroke==SealStroke::Up) &&
               id>0 && id<signatureEntries.size() && signatureEntries[id].sector==sector &&
               (!isObservatoryArt(kind) || (difficulty==Difficulty::Ultimate && !legacy && fullField &&
                mobileCounter && fieldControl && liveAmmunition && phrasedBanks && ruledSeal)) &&
               difficultyIndex(difficulty)<allDifficulties.size() && static_cast<unsigned>(pilot)<pilots.size() &&
               phase>=1 && phase<=(midboss() ? midbossFor(sector) : bossFor(sector)).phases &&
               (beats==score().authoredBeats() || (kind==BossSignature::Crossing && beats==1)) &&
               (side==1 || side==-1) &&
               volley>=0 && volley<1000000 &&
               (legacy ? kind<=BossSignature::ValveWake : encounterTechnique(sector,phase,volley,midboss())==kind ||
                (!midboss() && guardianTechnique(sector,phase,volley,false)==kind)) &&
               power>=1 && power<=4 &&
               focusX>=0.f && focusX<=1.f && playerX>=0.f && playerX<=1.f &&
               focusY>=0.f && focusY<=640.f && playerY>=0.f && playerY<=640.f &&
               bossY>=0.f && bossY<=640.f && std::isfinite(drift) && warning>=.3f && warning<=3.f;
    }
};

using TechniqueJournal = std::vector<TechniqueTake>;

inline int recordTechnique(TechniqueJournal& journal,const TechniqueTake& take) {
    const auto it=std::find_if(journal.begin(),journal.end(),[&](const auto& saved){return saved.sameExercise(take);});
    if(it!=journal.end()) {
        const int record=std::max(it->perfectRun,take.perfectRun);
        *it=take;
        it->perfectRun=record;
        return static_cast<int>(it-journal.begin());
    }
    journal.push_back(take);
    return static_cast<int>(journal.size())-1;
}
} // namespace neon
