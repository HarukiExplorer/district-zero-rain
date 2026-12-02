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
    float span{}, windup{}, age{}, widthScale{1.f}, width{480.f}, height{640.f}, flight{};
    int beat{}, side{1};
    bool fired{}, temporary{}, flowing{};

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
        lock=from; exit=to; windup=lead; temporary=waitOutside; flowing=p.liveAmmunition;
        width=p.width; height=p.height;
        if(flowing) {
            flight=std::clamp(.69f*lead,.24f,.66f);
            windup=lead+.115f-flight;
        }
        span=std::min(travel-11.f,22.f+int(p.difficulty)*5.5f+(sector==6?5.f:0.f));
    }
    int teeth() const { return 2*int(std::ceil(span/(flowing ? 8.5f : 5.7f)))+1; }
    int count() const { return teeth()*2; }
    BarragePath rimPulse(int bank,int tooth) const {
        const float dx=(exit.x-lock.x)/widthScale,dy=exit.y-lock.y;
        const float d=std::hypot(dx,dy);
        const Vec2 forward{dx/d,dy/d};
        Vec2 across{-forward.y,forward.x};
        const float offset=(2.f*tooth/(teeth()-1)-1.f)*span;
        const float w=width/widthScale;
        const Vec2 mark{std::clamp(lock.x/widthScale+forward.x*offset,2.f,w-2.f),
                        std::clamp(lock.y+forward.y*offset,2.f,height-2.f)};
        const auto toRim=[&](float sign) {
            const float vx=across.x*sign,vy=across.y*sign;
            const float sx=std::abs(vx)<.0001f ? 1.e6f : ((vx>0?w+6.f:-6.f)-mark.x)/vx;
            const float sy=std::abs(vy)<.0001f ? 1.e6f : ((vy>0?height+6.f:-6.f)-mark.y)/vy;
            return std::max(0.f,std::min(sx,sy));
        };
        float sign=(bank?-1.f:1.f)*side;
        // A diagonal grazing a corner can meet both rims right beside the
        // cockpit. In that case use the more distant end of the nearest rail.
        if(std::max(toRim(sign),toRim(-sign))<72.f)
            across=std::abs(across.x)>=std::abs(across.y) ? Vec2{1.f,0.f} : Vec2{0.f,1.f};
        float reach=toRim(sign);
        if(reach<72.f && toRim(-sign)>reach) { sign=-sign; reach=toRim(sign); }
        const Vec2 from{mark.x+sign*across.x*reach,mark.y+sign*across.y*reach};
        // A charged source is mounted on the rim, away from the cockpit.
        // The flight crosses the old lock and carries on to the other edge.
        float wake=0.f,delay=0.f;
        BulletKind ink=bank ? BulletKind::Needle : BulletKind::Diamond;
        switch(figure) {
        case Figure::Shears: case Figure::Gate: delay=.026f*(tooth%3); break;
        case Figure::Cable: case Figure::Wing: wake=.26f; break;
        case Figure::Wave: case Figure::Fork: delay=.045f*(tooth%4); ink=BulletKind::Orb; break;
        case Figure::Flood: case Figure::CableFloat: wake=.55f; ink=BulletKind::Orb; break;
        case Figure::Press: case Figure::Fuse: delay=.032f*(tooth%3); break;
        case Figure::Transit: case Figure::Facet: delay=.035f*bank; wake=.14f; break;
        }
        const Vec2 v{(mark.x-from.x)*widthScale/flight,(mark.y-from.y)/flight};
        return {.origin={from.x*widthScale,from.y},.velocity={v.x*(1.f-wake),v.y*(1.f-wake)},
                .acceleration={2.f*wake*v.x/flight,2.f*wake*v.y/flight},.curveTime=flight,.kind=ink,.hold=delay};
    }
    // Twelve emitter mounts share the same collision clock. Cable pairs
    // pinch, wings bank, pumping water accelerates and a reflection crosses
    // from two oblique facets. The central pair meets on the actual lock.
    BarragePath path(int index) const {
        const int bank=index/teeth(), tooth=index%teeth();
        if(flowing) return rimPulse(bank,tooth);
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
    void refit(float ratio) { lock.x*=ratio; exit.x*=ratio; width*=ratio; widthScale*=ratio; }
    static constexpr float tail=.39f;
    float releaseTail() const { return flowing ? flight+tail-.115f : tail; }
};
} // namespace neon
