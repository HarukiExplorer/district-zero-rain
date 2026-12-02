#pragma once

#include "DistrictMidbosses.hpp"
#include "GuardianScore.hpp"
#include "SignatureMounts.hpp"

#include <stdexcept>

namespace neon::boss_pattern_tests {

inline bool checkMountCoverage(SignaturePlan plan) {
    plan.beats=plan.authoredBeats();
    const SignatureMounts equipment(plan);
    const int recall=plan.orderedPreviewCount();
    bool deployed=false;
    for(int beat=0;beat<plan.beats;++beat) {
        const float time=plan.delay(beat);
        const auto& bank=equipment.banks[beat];
        std::array<bool,3> carriers{};
        for(const auto& gun:bank.mounts) {
            if(gun.neighbour>=0 && gun.rackSlot!=bank.mounts[gun.neighbour].rackSlot)
                throw std::runtime_error("A sleeve unfolded before its carriage reached the rack");
            if(gun.echoStation && (gun.droneSlot!=0 || gun.point!=plan.relayStation(beat)))
                throw std::runtime_error("A live reply was merged with another emitter instead of taking its own drone");
            if(gun.droneSlot<0) continue;
            if(gun.droneSlot>=int(carriers.size()) || carriers[gun.droneSlot] || gun.neighbour>=0)
                throw std::runtime_error("Independent signature carriers overlapped on one rack");
            carriers[gun.droneSlot]=deployed=true;
        }
        if(carriers[1] && (std::count(bank.launchWings.begin(),bank.launchWings.end(),-1)!=1 ||
                           std::count(bank.launchWings.begin(),bank.launchWings.end(),1)!=1))
            throw std::runtime_error("The two outer carriers left from the same shoulder");
        if(beat<recall && equipment.mounted(beat,-.18f,beat,beat))
            throw std::runtime_error("A memory station was visible before its card");
        if(!equipment.mounted(beat,time-.20f,beat,recall))
            throw std::runtime_error("An airborne gun was absent in the approach to its beat");
        if(beat<recall) {
            if(equipment.deployment(beat,time,beat+1,0.f,1.f)!=0.f ||
               equipment.deployment(beat,time,beat+1,.4f,1.f)<=0.f ||
               equipment.deployment(beat,time,beat+1,.86f,1.f)!=1.f)
                throw std::runtime_error("A memory carrier failed to fly during its own exposure");
        } else {
            const float lead=beat ? std::min(SignatureMounts::DeployLead,time-equipment.banks[beat-1].starts)
                                  : SignatureMounts::DeployLead;
            const float flight=equipment.deployment(beat,time-lead*.5f,recall,1.f,lead);
            if(flight<=0.f || flight>=1.f || equipment.deployment(beat,time-lead*.12f,recall,1.f,lead)<1.f)
                throw std::runtime_error("A signature carrier did not reach its gun before release");
        }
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
    return deployed;
}

inline void checkSignatureMounts() {
    if(SignatureMounts::slotTravel(.06f,1)!=0.f || SignatureMounts::unfolding(.77f)!=0.f ||
       SignatureMounts::unfolding(.90f)<=0.f || SignatureMounts::unfolding(1.f)<.999f)
        throw std::runtime_error("A preset rack appeared before its visible drone could carry it");
    DroneLaunch departure;
    departure.observe({212.f,90.f},{170.f,200.f},1,.02f);
    const auto port=droneFlightPose(departure.hull,{170.f,200.f},{0.f,1.f},true,1,.02f,departure.side).socket;
    departure.observe({186.f,95.f},{230.f,235.f},1,.42f);
    if(droneFlightPose(departure.hull,{230.f,235.f},{0.f,1.f},true,1,.42f,departure.side).socket!=port)
        throw std::runtime_error("A drone switched carrier shoulders while its receiver crossed the flight path");
    departure.observe({180.f,100.f},{246.f,208.f},1,0.f);
    if(departure.side!=1 || departure.hull!=Vec2{180.f,100.f})
        throw std::runtime_error("A new launch reused another flight's carrier socket");
    for(int district=1;district<=6;++district) for(bool mid:{false,true}) {
        const int bars=(mid?midbossFor(district):bossFor(district)).phases;
        bool carriesDrones=false;
        for(int bar=1;bar<=bars;++bar) for(int volley:{0,1}) for(auto difficulty:{Difficulty::Easy,Difficulty::Ultimate}) {
            const auto kind=encounterTechnique(district,bar,volley,mid);
            SignaturePlan plan{kind,0,bar,volley ? -1 : 1,480.f,640.f,
                               volley ? Vec2{111.f,457.f} : Vec2{301.f,522.f},difficulty};
            plan.setReprise(volley);
            plan.routeVariant=volley ? 2 : 1;
            if(kind==BossSignature::BinaryStar) plan.liveAmmunition=false; // The live pair carry their own physical guns.
            carriesDrones|=checkMountCoverage(plan);
        }
        if(!carriesDrones) throw std::runtime_error("A district guardian had no scored drone deployment");
    }
    SignaturePlan archive{BossSignature::ForkProngs,0,1,1,320.f,640.f,{105.f,352.f},Difficulty::Normal};
    archive.legacyRecording=true; archive.authoredActions=archive.distinctFigures=false;
    checkMountCoverage(archive);
}

} // namespace neon::boss_pattern_tests
