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
    // A type block above a high pilot would disappear under the boss HUD.
    // Feed that sheet from below. Elsewhere alternate sides when both fit.
    static constexpr int TypePorts=13;
    static constexpr float TypeRun=200.f, TypeLock=.70f, TypeDeploy=.18f;
    bool typeVertical() const { return lock.y<120.f; }
    float typeAcross() const { return typeVertical() ? lock.x : lock.y; }
    float typeDepth() const { return typeVertical() ? lock.y : lock.x; }
    float typeDirection() const {
        if(typeVertical()) return -1.f;
        if(lock.x<TypeRun+24.f) return -1.f;
        if(lock.x>480.f-TypeRun-24.f) return 1.f;
        return hand();
    }
    float typeHead() const { return typeDepth()-typeDirection()*TypeRun; }
    Vec2 typePoint(float across,float depth) const {
        return typeVertical() ? Vec2{across,depth} : Vec2{depth,across};
    }
    float typeBlank() const {
        const float extent=typeVertical() ? 480.f : 640.f, across=typeAcross();
        return std::clamp(across+(across<extent*.5f ? 39.f : -39.f),60.f,extent-60.f);
    }
    static int typePort(bool second,int i) { return !second && i==0 ? 0 : 1+i%12; }
    float typeLane(int port) const {
        if(!port) return typeAcross();
        const int letter=port-1;
        return typeBlank()+(letter%2 ? 1.f : -1.f)*(17.f+7.f*(letter/2));
    }
    Vec2 typeMuzzle(int port) const { return typePoint(typeLane(port),typeHead()); }
    static float typeRelease(bool second,int i) { return .048f*(i/8)+(second ? .13f : 0.f); }
    static float typeSpeed(bool second) { return second ? 213.f : 272.f; }
    float typeTail() const { return typeRelease(true,count(true)-1); }
    Vec2 margin() const {
        if(bar==3) return typePoint(typeBlank(),typeDepth());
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
    float aimLock() const { return bar==3 ? TypeLock : (bar==7 ? PenLock : 0.f); }
    float vertical() const { return lock.y<320.f ? -1.f : 1.f; }
    // When a pilot can cross the roof lip before firing, the opposite wall
    // provides a longer run. Either mount stays in place after the aim locks.
    static constexpr float RoofLip=62.f;
    bool penWall() const { return lock.y<RoofLip+cruiseReach+10.f; }
    int penTeeth() const { return 15+4*rank; }
    bool penOverprint() const { return bar==7 && rank>=2; }
    float penWaveLead(bool second) const {
        if(!second) return 0.f;
        return penOverprint() ? .72f-.025f*rank : .50f-.025f*rank;
    }
    float penRelease(bool second,int shot) const {
        const int teeth=penTeeth();
        return penWaveLead(second)+.071f*(shot/teeth)+.010f*(shot%teeth)/(teeth-1);
    }
    float penTail(bool second) const { return penRelease(second,count(second)-1); }
    float penAcross() const { return penWall() ? lock.y : lock.x; }
    float penExtent() const { return penWall() ? 640.f : 480.f; }
    float penLip() const { return penWall() ? (lock.x>=240.f ? 10.f : 470.f) : RoofLip; }
    Vec2 penPoint(float across,float depth) const {
        return penWall() ? Vec2{depth,across} : Vec2{across,depth};
    }
    Vec2 penGate(float fraction,bool second=false) const {
        const float across=penAcross(),extent=penExtent();
        const float flank=across<extent*.5f ? 1.f : -1.f;
        const float start=std::clamp(across+flank*25.f,penWall() ? 116.f : 70.f,extent-70.f);
        const float step=second && penOverprint() ? flank*hand()*24.f : 0.f;
        return penPoint(std::lerp(start,across+flank*44.f+step,fraction),
                        std::lerp(penLip(),penWall() ? lock.x : lock.y,fraction));
    }
    // Distribute the type on the available paper, keeping a real opening
    // between its two hinged arms even when the pilot locks at the edge.
    Vec2 penTooth(int tooth,bool landing,bool second=false) const {
        const bool wall=penWall();
        const bool openWings=landing && second && penOverprint();
        const float depth=landing ? (wall ? lock.x : lock.y) : penLip();
        const float low=landing || !wall ? 4.f : RoofLip,high=penExtent()-4.f;
        // The second impression closes the first fold with the leading nib.
        if(tooth==0) return openWings ? penGate(1.f) : penPoint(std::clamp(penAcross(),low,high),depth);
        const auto gate=penGate(landing ? 1.f : 0.f,openWings),end=penGate(1.f);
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
        // Keep each tooth in its original wing. On the overprint their new
        // fan spans the whole playable rim, with an offset gap at the hinge.
        const float rimLow=wall ? 14.f : 11.f,rimHigh=penExtent()-(wall ? 15.f : 11.f);
        const float span=openWings ? (onLeft ? centre-rimLow : rimHigh-centre)
                                   : std::min(reach,onLeft ? centre-low : high-centre);
        const float spacing=std::lerp(halfGap,span,float(index)/std::max(1,number-1));
        return penPoint(centre+(onLeft ? -spacing : spacing),depth);
    }
    Vec2 penMuzzle(int tooth) const { return penTooth(tooth,false); }
    Vec2 penLanding(int tooth,bool second=false) const { return penTooth(tooth,true,second); }
    float penFlight(bool second) const {
        const float run=std::abs((penWall() ? lock.x : lock.y)-penLip());
        return std::max(.1f,run/(410.f+30.f*rank-(second ? 32.f : 0.f)));
    }
    float penTransfer() const { return penTail(false)+penFlight(false)+.035f; }
    static constexpr float SourceAfterglow=.14f;
    float sourceDuration() const {
        // The pendulum remains mounted through the return stroke. Type and
        // pen rails stay seated until their last delayed cartridge has left.
        // Keep the second fold on the paper until the last fanned row crosses
        // it; the carriage itself goes dark just after firing.
        if(bar==3) return typeTail()+TypeRun/typeSpeed(true)+SourceAfterglow;
        if(bar==7) return penTail(true)+(penOverprint() ? penFlight(true) : 0.f)+SourceAfterglow;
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
        BarragePath ray;
        if(bar==3) {
            ray.origin=typeMuzzle(typePort(second,i));
            ray.hold=typeRelease(second,i);
            ray.velocity=typePoint(0.f,typeDirection()*typeSpeed(second));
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
            const int tooth=i%penTeeth();
            ray.origin=penMuzzle(tooth);
            const auto target=penLanding(tooth,second);
            const float flight=penFlight(second);
            ray.velocity={(target.x-ray.origin.x)/flight,(target.y-ray.origin.y)/flight};
            ray.hold=penRelease(second,i);
            ray.kind=second ? BulletKind::Diamond : BulletKind::Needle;
        }
        ray.origin=paper(ray.origin); ray.velocity.x*=aspect; ray.turnAspect=aspect;
        return ray;
    }
};
} // namespace neon
