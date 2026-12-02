#pragma once

#include "BossBarrage.hpp"

#include <vector>

namespace neon {

// A muzzle is a place on the instrument, not the mark the pilot is aiming
// for. Several rays from the same die or the same repeater share one socket.
struct SignatureMount {
    Vec2 point{}, direction{};
    int neighbour{-1};
    bool onRack{};
    std::vector<float> strikes;
};

struct SignatureMountBank {
    std::vector<SignatureMount> mounts;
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
        }
    }
};

} // namespace neon
