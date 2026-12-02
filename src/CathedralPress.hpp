#pragma once
#include "BossBarrage.hpp"

namespace neon {
// Both warning engravings and real projectiles use the same 480-unit plate.
struct CathedralPress {
    int bar{}, volley{}, rank{};
    float aspect{1.f};
    Vec2 lock{};
    float cadence{2.f}, plateWidth{480.f};
    static bool uses(int sector,int phase) { return sector==5 && (phase==3 || phase==5 || phase==7); }
    float hand() const { return volley%2 ? -1.f : 1.f; }
    void aim(Vec2 pos) { lock={pos.x/aspect,pos.y}; }
    Vec2 paper(Vec2 pos) const { return {pos.x*aspect,pos.y}; }
    Vec2 margin() const {
        const float depth=lock.y<98.f || lock.y>=320.f ? -1.f : 1.f;
        float row=std::clamp(lock.y+depth*39.f,12.f,628.f);
        if(lock.y<51.f) row=lock.y<29.f ? 49.f : 12.f;
        return {lock.x+(bar==7 ? (lock.x<240.f ? 44.f : -44.f) : 0.f),row};
    }
    float arm() const { return volley%2 ? 102.f : 74.f; }
    float arc() const { return volley%2 ? 1.08f : .72f; }
    float swingTime() const { return volley%2 ? .88f : .57f; }
    static constexpr float Rest=.19f, PenLock=.43f;
    float vertical() const { return lock.y<320.f ? -1.f : 1.f; }
    float typeHead() const { return std::clamp(lock.x-hand()*145.f,6.f,474.f); }
    float penHead() const { return std::clamp(lock.x-hand()*115.f,3.f,477.f); }
    float penColumn(int glyph) const {
        return glyph==0 ? lock.x : margin().x+(glyph%2 ? 1.f : -1.f)*(19.f+(glyph/2)*7.f);
    }
    static constexpr float SourceAfterglow=.14f;
    float sourceDuration() const {
        // The pendulum remains mounted through the return stroke. Type and
        // pen rails stay seated until their last delayed cartridge has left.
        const float last=std::max(path(false,count(false)-1).hold,path(true,count(true)-1).hold);
        return last+(bar==5 ? swingTime() : 0.f)+SourceAfterglow;
    }
    Vec2 pivot() const { return {lock.x,lock.y-vertical()*arm()}; }
    Vec2 weight(float radius,float angle) const {
        const auto pin=pivot();
        return {pin.x+radius*std::sin(angle),pin.y+vertical()*radius*std::cos(angle)};
    }
    int count(bool second) const {
        // The later bars take longer to read. Let each exposure print more
        // letters or chain links while retaining the pause between exposures.
        constexpr float print[]{27,48,57,64,75}, swing[]{40,67,78,89,100}, pen[]{47,82,92,105,122};
        constexpr float breadth[]{.75f,1.f,1.08f,1.14f,1.2f};
        const float extra=(std::clamp(plateWidth,320.f,1140.f)-480.f)*breadth[rank]/20.f;
        const float rate=bar==3 ? print[rank] : (bar==5 ? swing[rank] : pen[rank])+extra;
        const int total=int(std::round(rate*cadence));
        if(bar==7) return second ? total-total/3 : total/3;
        return (total+1)/2;
    }
    BarragePath path(bool second,int i) const {
        const float sign=hand();
        const auto gap=margin();
        BarragePath ray;
        if(bar==3) {
            // Short groups of letters run along both sides of the empty line.
            const int letter=i/2;
            const float y=i==0 && !second ? lock.y :
                gap.y+(i%2 ? 1.f : -1.f)*(17.f+7.f*(letter%6));
            const float leading=typeHead();
            ray.origin={leading-sign*(letter%4)*7.f,y};
            ray.hold=.048f*(letter/4)+(second ? .13f : 0.f);
            ray.velocity={sign*(second ? 213.f : 272.f),0.f};
            ray.kind=second ? BulletKind::Orb : BulletKind::Diamond;
        } else if(bar==5) {
            const float start=(second ? 1.f : -1.f)*sign*arc();
            const float angular=(second ? -1.f : 1.f)*sign*(2.f*arc()/swingTime());
            constexpr int links=16;
            const int trail=i/links;
            const float t=((i%links)+.38f*(trail%2))/(links-.6f);
            const float radius=14.f+(arm()-6.f)*t;
            ray.origin=weight(radius,start);
            ray.velocity={radius*std::cos(start)*angular,-vertical()*radius*std::sin(start)*angular};
            ray.turnRate=-vertical()*angular; ray.curveTime=swingTime();
            ray.hold=(second ? swingTime()+Rest : 0.f)+.12f*trail/std::max(1,(count(second)-1)/links);
            ray.extinguishAtBend=true;
            ray.kind=t>.76f ? BulletKind::Orb : BulletKind::Diamond;
        } else if(!second) {
            const float x=penHead()-sign*((i%3)*8.f);
            const float thickness=i==0 ? 0.f : ((i%12)/11.f-.5f)*17.f;
            ray.origin={x,lock.y+(x-lock.x)*.17f*sign+thickness};
            ray.hold=.04f*(i/12);
            ray.velocity={350.f*sign,59.5f}; ray.kind=BulletKind::Needle;
        } else {
            const int glyph=i%26;
            const float x=penColumn(glyph);
            ray.origin={x,lock.y-vertical()*(92.f+(i%3)*6.f)};
            ray.velocity={0.f,vertical()*286.f}; ray.hold=.55f+.065f*(i/26); ray.kind=BulletKind::Diamond;
        }
        ray.origin=paper(ray.origin); ray.velocity.x*=aspect; ray.turnAspect=aspect;
        return ray;
    }
};
} // namespace neon
