#pragma once

#include "DistrictMidbosses.hpp"
#include "GuardianScore.hpp"
#include "SignatureMounts.hpp"

#include <stdexcept>

namespace neon::boss_pattern_tests {

inline void checkMountCoverage(SignaturePlan plan) {
    plan.beats=plan.authoredBeats();
    const SignatureMounts equipment(plan);
    const int recall=plan.orderedPreviewCount();
    for(int beat=0;beat<plan.beats;++beat) {
        const float time=plan.delay(beat);
        const auto& bank=equipment.banks[beat];
        if(beat<recall && equipment.mounted(beat,-.18f,beat,beat))
            throw std::runtime_error("A memory station was visible before its card");
        if(!equipment.mounted(beat,time-.20f,beat,recall))
            throw std::runtime_error("An airborne gun was absent in the approach to its beat");
        for(int ray=0;ray<plan.count(beat);++ray) {
            const auto path=plan.path(beat,ray);
            if(path.origin.x<0.f || path.origin.x>plan.width || path.origin.y<0.f || path.origin.y>plan.height) continue;
            if(!equipment.mounted(beat,time+path.hold+.05f,plan.beats-1,recall))
                throw std::runtime_error("An airborne rack vanished before a delayed round cleared it");
            const auto nozzle=std::find_if(bank.mounts.begin(),bank.mounts.end(),[&](const SignatureMount& mount) {
                const float dx=mount.point.x-path.origin.x,dy=mount.point.y-path.origin.y;
                return dx*dx+dy*dy<=SignatureMounts::SocketRadius*SignatureMounts::SocketRadius &&
                       std::binary_search(mount.strikes.begin(),mount.strikes.end(),path.hold);
            });
            if(nozzle==bank.mounts.end()) throw std::runtime_error("A live in-field signature ray has no charged socket");
        }
        const float end=beat<recall ? plan.delay(recall-1) : time;
        if(equipment.mounted(beat,end+bank.lastStrike+.21f,plan.beats-1,recall))
            throw std::runtime_error("An expired airborne gun was still visible");
    }
}

inline void checkSignatureMounts() {
    for(int district=1;district<=6;++district) for(bool mid:{false,true}) {
        const int bars=(mid?midbossFor(district):bossFor(district)).phases;
        for(int bar=1;bar<=bars;++bar) for(int volley:{0,1}) for(auto difficulty:{Difficulty::Easy,Difficulty::Ultimate}) {
            const auto kind=encounterTechnique(district,bar,volley,mid);
            SignaturePlan plan{kind,0,bar,volley ? -1 : 1,480.f,640.f,
                               volley ? Vec2{111.f,457.f} : Vec2{301.f,522.f},difficulty};
            plan.setReprise(volley);
            plan.routeVariant=volley ? 2 : 1;
            if(kind==BossSignature::BinaryStar) plan.liveAmmunition=false; // The live pair carry their own physical guns.
            checkMountCoverage(plan);
        }
    }
    SignaturePlan archive{BossSignature::ForkProngs,0,1,1,320.f,640.f,{105.f,352.f},Difficulty::Normal};
    archive.legacyRecording=true; archive.authoredActions=archive.distinctFigures=false;
    checkMountCoverage(archive);
}

} // namespace neon::boss_pattern_tests
