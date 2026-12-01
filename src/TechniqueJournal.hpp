#pragma once

#include "BossBarrage.hpp"
#include "Pilots.hpp"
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

    bool operator==(const TechniqueTake&) const = default;
    bool sameExercise(const TechniqueTake& b) const {
        return kind==b.kind && difficulty==b.difficulty && pilot==b.pilot && phase==b.phase && beats==b.beats;
    }
    SignaturePlan plan(float width,float height) const {
        SignaturePlan p{};
        p.kind=kind; p.difficulty=difficulty; p.phase=phase; p.beats=beats; p.side=side;
        p.width=width; p.height=height; p.focus={focusX*width,focusY};
        return p;
    }
    std::string_view name() const {
        using enum BossSignature;
        switch(kind) {
        case Crossing: return beats==1 ? "単線遮断" : "複線遮断";
        case WingDive: return beats==1 ? "片翼降下" : "双翼降下";
        case RelayEcho: return "中継反響";
        case Counterflow: return "逆流放水";
        case Seal: return "交差印章";
        case Interference: return "交差搬送波";
        case Backscatter: return "反射走査";
        case Spillway: return "噴上水路";
        case Maelstrom: return "渦潮";
        case RoseWindow: return "薔薇窓";
        case Palimpsest: return "余白転写";
        default: return {};
        }
    }
    bool valid() const {
        constexpr int sectors[]{0,1,2,3,4,5,3,3,4,4,5,5};
        const auto id=static_cast<unsigned>(kind);
        return id>0 && id<std::size(sectors) && sectors[id]==sector &&
               difficultyIndex(difficulty)<allDifficulties.size() && static_cast<unsigned>(pilot)<pilots.size() &&
               phase>=1 && phase<=3 && (beats==plan(480.f,640.f).authoredBeats() || (kind==BossSignature::Crossing && beats==1)) &&
               (side==1 || side==-1) &&
               volley>=0 && volley<1000000 && power>=1 && power<=4 &&
               focusX>=0.f && focusX<=1.f && playerX>=0.f && playerX<=1.f &&
               focusY>=0.f && focusY<=640.f && playerY>=0.f && playerY<=640.f &&
               bossY>=0.f && bossY<=640.f && std::isfinite(drift) && warning>=.3f && warning<=3.f;
    }
};

using TechniqueJournal = std::vector<TechniqueTake>;

inline int recordTechnique(TechniqueJournal& journal,const TechniqueTake& take) {
    const auto it=std::find_if(journal.begin(),journal.end(),[&](const auto& saved){return saved.sameExercise(take);});
    if(it!=journal.end()) {
        *it=take;
        return static_cast<int>(it-journal.begin());
    }
    journal.push_back(take);
    return static_cast<int>(journal.size())-1;
}
} // namespace neon
