#pragma once

#include "SignatureMounts.hpp"
#include <cstdint>

namespace neon {

struct ReturningDrone {
    Vec2 from{},bearing{};
    int slot{},launchSide{};
    float age{},duration{},size{};
    int hp{},maxHp{};
    bool armoured{};
};

struct InstrumentCarrier {
    DroneLaunch launch{};
    DroneCourse course{};
    DroneFlightPose pose{};
    Vec2 centre{};
    float travel{}, radius{}, size{}, flash{}, lastStrike{};
    float finalRelease{-1.f}; // Boss age at the last live round scheduled on this gun.
    int hp{}, maxHp{};
    bool visible{}, armoured{}, returning{};
    DroneStep step{};
    void install(int strength,float span) {
        hp=maxHp=strength; size=span;
        radius=droneSpan(size)*.29f;
    }
    void fly(Vec2 hull,Vec2 muzzle,Vec2 bearing,bool mid,int slot,float progress,int wing=0) {
        if(!maxHp || !hp || returning) return;
        if(launch.previous<0.f) {
            launch.observe(hull,muzzle,slot,progress);
            if(wing) launch.side=wing;
        }
        travel=std::clamp(progress,0.f,1.f);
        course=droneEjection(launch.hull,muzzle,bearing,mid,slot,launch.side);
        pose=course.sample(travel);
        centre=pose.bodyCentre(size); visible=true;
    }
};

struct InstrumentSet {
    enum Kind { Named,Optical,Stellar } kind{Named};
    std::uint32_t id{};
    // Each score builds its physical rack layout once, after any tracking lock.
    std::vector<SignatureMounts> charts;
    std::vector<std::array<InstrumentCarrier,3>> banks;
    std::vector<SignaturePlan> stellar;
    float firedAt{-1.f}, tail{};
    int lastBeat{};
    const InstrumentCarrier* instrument(int beat,int slot) const {
        if(slot<0 || slot>=3 || beat<0 || beat>=int(banks.size()) || !banks[beat][slot].maxHp) return nullptr;
        return &banks[beat][slot];
    }
    int raySlot(int beat,int ray) const {
        const auto& bank=charts.front().banks[beat];
        const int mount=bank.rayMount[ray];
        return mount<0 ? -1 : bank.mounts[mount].rackSlot;
    }
    // A recovered gun keeps its last flash. Only a destroyed carrier
    // cancels the rays on its rack. Fixed and off-field sources stay live.
    static bool rayActive(const InstrumentSet* set,int beat,int ray) {
        if(!set || set->charts.empty()) return true;
        const auto& banks=set->charts.front().banks;
        if(beat<0 || beat>=int(banks.size()) || ray<0 || ray>=int(banks[beat].rayMount.size())) return false;
        const auto* gun=set->instrument(beat,set->raySlot(beat,ray));
        return !gun || gun->hp>0;
    }
    std::uint64_t tag(int beat,int slot) const {
        return (std::uint64_t(id)<<32)|(std::uint32_t(beat*3+slot)+1u);
    }
    // In the relay memory score its three separate cards share a single
    // surviving conductor. All other wings protect their own final station.
    void protectSurvivor(int beat,int slot) {
        const bool trio=kind==Named && !charts.empty() && charts.front().score.relayTrio() && slot==0;
        InstrumentCarrier* survivor=nullptr;
        int installed=0,living=0; bool casualty=false;
        const auto count=[&](InstrumentCarrier& c) {
            if(!c.maxHp) return;
            ++installed;
            casualty|=!c.hp;
            if(c.hp>0 && !c.returning) { ++living; survivor=&c; }
        };
        if(trio) {
            for(auto& bank:banks) count(bank[0]);
        } else {
            for(int i=0;i<3;++i) {
                if(i==0 && kind==Named && !charts.empty() && charts.front().score.relayTrio()) continue;
                count(banks[beat][i]);
            }
        }
        if(casualty && installed>=2 && living==1 && !survivor->armoured) {
            survivor->armoured=true;
            survivor->flash=0.f;
        }
    }
    void tick(float dt) {
        for(auto& row:banks) for(auto& c:row) {
            c.flash=std::max(0.f,c.flash-dt);
            c.visible=false;
        }
    }
    void refitWidth(float ratio) {
        if(!charts.empty()) {
            auto score=charts.front().score; score.refitWidth(ratio);
            charts.front()=SignatureMounts(score);
        }
        if(!stellar.empty()) stellar.front().refitWidth(ratio);
        for(auto& row:banks) for(auto& c:row) {
            c.launch.hull.x*=ratio; c.centre.x*=ratio;
            c.course.socket.x*=ratio; c.course.kick.x*=ratio; c.course.brake.x*=ratio; c.course.muzzle.x*=ratio;
            c.pose=c.course.sample(c.travel);
        }
    }
};

} // namespace neon
