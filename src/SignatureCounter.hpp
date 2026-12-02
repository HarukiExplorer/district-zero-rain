#pragma once
#include "BossBarrage.hpp"

namespace neon {

// A crossing volley locks to the vacated station. The bank sweeps across the
// direction of travel, so following the indicated step takes the pilot clear.
struct SignatureCounter {
    enum class Figure { Gate, Shears, Cable, Wing, Wave, Fork, Flood, CableFloat, Press, Fuse, Transit, Facet };
    BossSignature kind{};
    Figure figure{};
    Vec2 lock{}, exit{};
    float span{}, windup{}, age{}, widthScale{1.f};
    int beat{}, side{1};
    bool fired{}, temporary{};

    bool active() const { return kind!=BossSignature::None; }
    static Figure mounting(int sector,bool mid) {
        constexpr Figure bosses[]{Figure::Gate,Figure::Wing,Figure::Wave,Figure::Flood,Figure::Press,Figure::Facet};
        constexpr Figure wardens[]{Figure::Shears,Figure::Cable,Figure::Fork,Figure::CableFloat,Figure::Fuse,Figure::Transit};
        return (mid ? wardens : bosses)[std::clamp(sector,1,6)-1];
    }
    static float distance(Vec2 a,Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }
    void arm(const SignaturePlan& p,int sector,int step,Vec2 from,Vec2 to,float lead,bool waitOutside=false) {
        *this={};
        const float travel=distance(from,to);
        if(travel<15.f) return;
        kind=p.kind; figure=mounting(sector,isMidbossSignature(kind)); beat=step; side=p.side;
        lock=from; exit=to; windup=lead; temporary=waitOutside;
        span=std::min(travel-11.f,22.f+int(p.difficulty)*5.5f+(sector==6?5.f:0.f));
    }
    int teeth() const { return 2*int(std::ceil(span/5.7f))+1; }
    int count() const { return teeth()*2; }
    // Twelve emitter mounts share the same collision clock. Cable pairs
    // pinch, wings bank, pumping water accelerates and a reflection crosses
    // from two oblique facets. The central pair meets on the actual lock.
    BarragePath path(int index) const {
        const int bank=index/teeth(), tooth=index%teeth();
        const float u=2.f*tooth/(teeth()-1)-1.f;
        const float dir=(bank ? -1.f : 1.f)*side;
        const float reach=std::max(26.f,span+9.f), lane=u*span;
        float skew=0.f, bow=0.f, thrust=0.f, pace=.235f, delay=0.f;
        BulletKind ink=bank ? BulletKind::Needle : BulletKind::Diamond;
        switch(figure) {
        case Figure::Gate: delay=.026f*(tooth%3); break;
        case Figure::Shears: skew=-u*span*.64f; delay=.045f*std::abs(u); break;
        case Figure::Cable: bow=u*span*.48f; pace=.28f; break;
        case Figure::Wing: skew=dir*span*.21f; bow=-dir*span*.31f; ink=BulletKind::Needle; break;
        case Figure::Wave: delay=.032f*(1.f-std::cos(6.2831853f*u)); skew=u*span*.17f; break;
        case Figure::Fork: delay=bank*.044f; bow=u*span*.47f; ink=BulletKind::Orb; break;
        case Figure::Flood: thrust=.7f; delay=.065f*std::abs(u); pace=.29f; ink=BulletKind::Orb; break;
        case Figure::CableFloat: skew=u*span*.40f; thrust=.34f; pace=.27f; break;
        case Figure::Press: delay=.035f*(tooth%3); skew=dir*span*.18f; pace=.20f; break;
        case Figure::Fuse: delay=.086f*std::abs(u); thrust=.59f; bow=-u*span*.2f; break;
        case Figure::Transit: skew=dir*span*.24f; delay=bank*.03f; pace=.20f; break;
        case Figure::Facet: skew=dir*span*.26f; bow=u*span*.2f; delay=.045f*(tooth%2); break;
        }
        const float dx=(exit.x-lock.x)/widthScale,dy=exit.y-lock.y;
        const float d=std::hypot(dx,dy);
        const auto local=[&](float along,float cross) {return Vec2{widthScale*(along*dx-cross*dy)/d,(along*dy+cross*dx)/d};};
        // Skew and bow shrink at the positive boundary. No held or moving
        // point goes past the last tooth into the newly announced opening.
        skew*=1.f-std::abs(u);
        bow*=1.f-std::abs(u);
        const auto offset=local(lane-skew,dir*reach);
        const auto v=local((2.f*skew+4.f*bow)/pace,-dir*2.f*reach*(1.f-thrust)/pace);
        const auto a=local(-8.f*bow/(pace*pace),-dir*4.f*reach*thrust/(pace*pace));
        return {.origin={lock.x+offset.x,lock.y+offset.y},.velocity=v,.acceleration=a,
                .curveTime=pace,.kind=ink,.hold=delay,.extinguishAtBend=true};
    }
    void refit(float ratio) { lock.x*=ratio; exit.x*=ratio; widthScale*=ratio; }
    static constexpr float tail=.39f;
};
} // namespace neon
