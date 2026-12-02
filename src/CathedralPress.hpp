#pragma once
#include "BossBarrage.hpp"

namespace neon {
// Both warning engravings and real projectiles use the same 480-unit plate.
struct CathedralPress {
    int bar{}, volley{}, rank{};
    float aspect{1.f};
    Vec2 lock{};
    float cadence{2.f}, plateWidth{480.f}, cruiseReach{240.f};
    static bool uses(int sector,int phase) { return sector==5 && (phase==3 || phase==5 || phase==7); }
    float hand() const { return volley%2 ? -1.f : 1.f; }
    void aim(Vec2 pos) { lock={pos.x/aspect,pos.y}; }
    Vec2 paper(Vec2 pos) const { return {pos.x*aspect,pos.y}; }
    Vec2 margin() const {
        if(bar==7) return penGate(1.f);
        const float depth=lock.y<98.f || lock.y>=320.f ? -1.f : 1.f;
        float row=std::clamp(lock.y+depth*39.f,12.f,628.f);
        if(lock.y<51.f) row=lock.y<29.f ? 49.f : 12.f;
        return {lock.x,row};
    }
    float arm() const { return volley%2 ? 102.f : 74.f; }
    float arc() const { return volley%2 ? 1.08f : .72f; }
    float swingTime() const { return volley%2 ? .88f : .57f; }
    static constexpr float Rest=.19f, PenLock=.43f;
    float vertical() const { return lock.y<320.f ? -1.f : 1.f; }
    float typeHead() const { return std::clamp(lock.x-hand()*145.f,6.f,474.f); }
    // When a pilot can cross the roof lip before firing, the opposite wall
    // provides a longer run. Either mount stays in place after the aim locks.
    static constexpr float RoofLip=62.f;
    bool penWall() const { return lock.y<RoofLip+cruiseReach+10.f; }
    int penTeeth() const { return 15+4*rank; }
    float penWaveLead(bool second) const { return second ? .50f-.025f*rank : 0.f; }
    float penAcross() const { return penWall() ? lock.y : lock.x; }
    float penExtent() const { return penWall() ? 640.f : 480.f; }
    float penLip() const { return penWall() ? (lock.x>=240.f ? 10.f : 470.f) : RoofLip; }
    Vec2 penPoint(float across,float depth) const {
        return penWall() ? Vec2{depth,across} : Vec2{across,depth};
    }
    Vec2 penGate(float fraction) const {
        const float across=penAcross(),extent=penExtent();
        const float flank=across<extent*.5f ? 1.f : -1.f;
        const float start=std::clamp(across+flank*25.f,penWall() ? 116.f : 70.f,extent-70.f);
        return penPoint(std::lerp(start,across+flank*44.f,fraction),
                        std::lerp(penLip(),penWall() ? lock.x : lock.y,fraction));
    }
    // Distribute the type on the available paper, keeping a real opening
    // between its two hinged arms even when the pilot locks at the edge.
    Vec2 penTooth(int tooth,bool landing) const {
        const bool wall=penWall();
        const float depth=landing ? (wall ? lock.x : lock.y) : penLip();
        const float low=landing || !wall ? 4.f : RoofLip,high=penExtent()-4.f;
        if(tooth==0) return penPoint(std::clamp(penAcross(),low,high),depth);
        const auto gate=penGate(landing ? 1.f : 0.f),end=penGate(1.f);
        const float centre=wall ? gate.y : gate.x,target=wall ? end.y : end.x;
        const float halfGap=(landing ? 21.f : 25.f)-rank;
        const float reach=(landing ? 94.f : 126.f)+6.f*rank;
        const float reachAtTarget=94.f+6.f*rank,halfAtTarget=21.f-rank;
        const float left=std::min(reachAtTarget,target-4.f)-halfAtTarget;
        const float right=std::min(reachAtTarget,high-target)-halfAtTarget;
        const int total=penTeeth()-1;
        const int leftCount=std::clamp(int(std::round(total*left/(left+right))),1,total-1);
        const bool onLeft=tooth<=leftCount;
        const int number=onLeft ? leftCount : total-leftCount;
        const int index=onLeft ? tooth-1 : tooth-leftCount-1;
        const float span=std::min(reach,onLeft ? centre-low : high-centre);
        const float spacing=std::lerp(halfGap,span,float(index)/std::max(1,number-1));
        return penPoint(centre+(onLeft ? -spacing : spacing),depth);
    }
    Vec2 penMuzzle(int tooth) const { return penTooth(tooth,false); }
    Vec2 penLanding(int tooth) const { return penTooth(tooth,true); }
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
        } else {
            const int teeth=penTeeth(),tooth=i%teeth,row=i/teeth;
            ray.origin=penMuzzle(tooth);
            const auto target=penLanding(tooth);
            const float run=std::abs((penWall() ? lock.x : lock.y)-penLip());
            const float flight=std::max(.1f,run/(410.f+30.f*rank-(second ? 32.f : 0.f)));
            ray.velocity={(target.x-ray.origin.x)/flight,(target.y-ray.origin.y)/flight};
            ray.hold=penWaveLead(second)+.071f*row+.010f*tooth/(teeth-1);
            ray.kind=second ? BulletKind::Diamond : BulletKind::Needle;
        }
        ray.origin=paper(ray.origin); ray.velocity.x*=aspect; ray.turnAspect=aspect;
        return ray;
    }
};
} // namespace neon
