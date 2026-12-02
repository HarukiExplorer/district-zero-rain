#pragma once

#include "BossBarrage.hpp"
#include "DroneFlight.hpp"

#include <array>
#include <limits>
#include <vector>

namespace neon {

// A muzzle is a place on the instrument, not the mark the pilot is aiming
// for. Several rays from the same die or the same repeater share one socket.
struct SignatureMount {
    Vec2 point{}, direction{};
    int neighbour{-1};
    bool onRack{};
    std::vector<float> strikes;
    int droneSlot{-1}; // A carrier supports an entire connected strip.
};

struct SignatureMountBank {
    std::vector<SignatureMount> mounts;
    std::array<DroneLaunch,3> launches{};
    float starts{}, lastStrike{};
};

struct SignatureMounts {
    static constexpr float SocketRadius=4.f, RackPitch=24.f;
    static constexpr float DeployLead=.47f, Afterglow=.20f;
    SignaturePlan score;
    std::vector<SignatureMountBank> banks;

    bool mounted(int beat,float age,int activeBeat,int revealed) const {
        const auto& bank=banks[beat];
        const int recall=score.orderedPreviewCount();
        // Already exposed memory instruments remain equally dim. Knowing a
        // future card in the score is not permission to show its equipment.
        if(beat<recall)
            return beat<revealed && age<=banks[recall-1].starts+bank.lastStrike+Afterglow;
        return beat<=activeBeat && age>=bank.starts-DeployLead && age<=bank.starts+bank.lastStrike+Afterglow;
    }

    float deployment(int beat,float age,int revealed,float cardProgress,float firstLead) const {
        if(beat<score.orderedPreviewCount())
            return beat<revealed-1 ? 1.f : std::clamp(cardProgress/.78f,0.f,1.f);
        const float interval=beat ? banks[beat].starts-banks[beat-1].starts : firstLead;
        const float lead=std::min(DeployLead,interval);
        // Be at the firing station for the last fifth of even a short beat.
        return std::clamp((age-banks[beat].starts+lead)/std::max(.001f,lead*.78f),0.f,1.f);
    }

    explicit SignatureMounts(const SignaturePlan& plan={}) : score(plan) {
        for(int beat=0;beat<plan.beats;++beat) {
            auto& bank=banks.emplace_back();
            bank.starts=plan.delay(beat);
            for(int ray=0,count=plan.count(beat);ray<count;++ray) {
                const auto path=plan.path(beat,ray);
                const auto at=path.origin;
                // An incoming round crossing the edge already has a source
                // out of frame. Never invent a second launcher in the arena.
                if(at.x<0.f || at.x>plan.width || at.y<0.f || at.y>plan.height) continue;
                int nearest=-1;
                float closest=RackPitch*RackPitch;
                for(int i=0;i<static_cast<int>(bank.mounts.size());++i) {
                    const auto fixed=bank.mounts[i].point;
                    const float dx=fixed.x-at.x,dy=fixed.y-at.y,dist=dx*dx+dy*dy;
                    if(dist<=closest) { closest=dist; nearest=i; }
                }
                if(nearest<0 || closest>SocketRadius*SocketRadius) {
                    const float speed=std::hypot(path.velocity.x,path.velocity.y);
                    const Vec2 along=speed>.01f ? Vec2{path.velocity.x/speed,path.velocity.y/speed} : Vec2{0.f,1.f};
                    if(nearest>=0) bank.mounts[nearest].onRack=true;
                    bank.mounts.push_back({at,along,nearest,nearest>=0,{}});
                    nearest=static_cast<int>(bank.mounts.size())-1;
                }
                auto& strikes=bank.mounts[nearest].strikes;
                if(std::find(strikes.begin(),strikes.end(),path.hold)==strikes.end()) strikes.push_back(path.hold);
                bank.lastStrike=std::max(bank.lastStrike,path.hold);
            }
            for(auto& mount:bank.mounts) std::sort(mount.strikes.begin(),mount.strikes.end());
            // One carrier can drive a whole comb of muzzles. Give separate
            // racks their own airframes, without crowding neighbouring teeth.
            std::array<Vec2,3> stations{};
            for(int slot=0;slot<int(stations.size());++slot) {
                int selected=-1;
                float best=-1.f;
                for(int i=0;i<int(bank.mounts.size());++i) {
                    const auto& gun=bank.mounts[i];
                    if(gun.neighbour>=0 || gun.droneSlot>=0) continue;
                    const auto p=gun.point;
                    float distance=std::min({p.x,p.y,plan.width-p.x,plan.height-p.y,26.f});
                    if(slot) {
                        distance=std::numeric_limits<float>::max();
                        for(int j=0;j<slot;++j)
                            distance=std::min(distance,std::hypot(stations[j].x-p.x,stations[j].y-p.y));
                        if(distance<48.f) continue;
                    }
                    if(distance>best) { best=distance; selected=i; }
                }
                if(selected<0) break;
                bank.mounts[selected].droneSlot=slot;
                stations[slot]=bank.mounts[selected].point;
            }
        }
    }
};

} // namespace neon
