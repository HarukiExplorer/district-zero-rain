#pragma once

#include "BossBarrage.hpp"
#include "GuardianPhrasing.hpp"

namespace neon {

// The auxiliary mounts answer the main weapon between volleys. A charge locks
// the pilot once. The next mount takes its own reading, after the first shot.
struct DistrictBattery {
    int sector{}, phase{}, rank{}, volley{}, beat{}, beats{};
    bool midboss{}, sighted{}, guarded{};
    float age{}, period{}, width{480.f};
    float coverLeft{}, coverRight{}, gateUntil{};
    Vec2 target{}; // Captured on the 480 x 640 flight plate.
    Vec2 launchHull{}; // Actual carrier location when these gun carriages were ejected.

    static int responses(int rank,int volley) {
        switch(rank) {
        case 0: return volley%3==0 ? 1 : 0;
        case 1: return 1;
        case 2: return 1+volley%2;
        case 3: return volley%3==2 ? 1 : 2;
        default: return 2;
        }
    }
    bool running() const { return beat<beats; }
    float fireAt() const { return (beat+1)*period; }
    float lead() const { return std::min(period,.54f-.035f*rank); }
    float progress() const { return std::clamp(1.f-(fireAt()-age)/lead(),0.f,1.f); }
    float aspect() const { return width/480.f; }
    float hand() const { return (volley+beat+int(midboss))%2 ? -1.f : 1.f; }
    bool broadside() const { return !guarded && (sector==4 || (sector==5 && (phase==7 || (phase!=3 && beat==1)))); }
    int lanes() const { return (midboss ? 5 : 7)+2*rank+2*std::min(phase/2,3); }
    int rows() const { return 2+int(rank>=3); }
    int count() const { return lanes()*rows(); }
    // Repeating lanes aim from the same drilled bore. The later rows sit
    // further back on the mount and therefore have their own set of bores.
    int portsPerRow() const {
        if(guarded || sector==4 || (sector==1 && midboss)) return lanes();
        return sector==2 ? 2 : sector==5 ? 5 : 3;
    }
    static constexpr float recoilTime=.19f;
    float passageTime() const { return .73f-.05f*rank+(sector==4 ? .09f : 0.f); }

    void charge(Vec2 pilot) {
        target={pilot.x/aspect(),pilot.y};
        sighted=true;
    }
    void guard(float left,float right) {
        coverLeft=std::clamp(left/aspect(),0.f,480.f);
        coverRight=std::clamp(right/aspect(),0.f,480.f);
        guarded=true;
    }
    float escapeStep() const {
        const bool sideOn=broadside();
        const float here=sideOn ? target.y : target.x, length=sideOn ? 640.f : 480.f;
        float sign=hand();
        if(here<84.f || here>length-84.f) sign=here<length*.5f ? 1.f : -1.f;
        return sign*(36.f+2.5f*rank);
    }
    Vec2 fieldPoint(float lateral,float along) const {
        if(broadside()) return {(target.x+along)*aspect(),target.y+lateral};
        return {(target.x+lateral)*aspect(),target.y+along};
    }
    float lateral(int lane) const {
        float tooth=(lane-lanes()/2)*14.f;
        const float gap=escapeStep();
        const float side=gap>0 ? 1.f : -1.f;
        const float half=std::max(17.f,broadside() ? 0.f : 12.f/aspect());
        if(side*tooth>=std::abs(gap)-half) tooth+=side*(2.f*half);
        return tooth;
    }
    // Sources mount on signal sleepers, pairs of wing cables, radio dishes,
    // sluice valves and typebars. The same engraving is used by the renderer.
    BarragePath path(int index) const {
        const int lane=index%lanes(), row=index/lanes();
        const float slot=float(lane-lanes()/2)/(lanes()/2);
        const float front=guardianFront(sector,midboss,slot,row,beat);
        const float centre=guardianFront(sector,midboss,0.f,row,beat);
        // Every leading centre tooth still reaches the recorded lock on its
        // exact beat. Across the bank, the differences in pace give each
        // voice a silhouette perpendicular to its direction of travel.
        const float t=passageTime()+.054f*row+.16f*(front-centre)*(row%2 ? -1.f : 1.f);
        const float along= broadside() ? target.x : target.y;
        const float depth=(along<(broadside()?240.f:320.f) ? 1.f : -1.f)*
            ((midboss ? 99.f : 138.f)+beat*13.f+12.f*row);
        const float tooth=lateral(lane);
        float muzzle=0.f,bend=0.f,contact=tooth;
        BulletKind ink=BulletKind::Needle;
        if(guarded) {
            // When the main weapon commits to a crossing, train the secondary
            // rack on the wider outside bank. Every grain stays on that bank.
            const bool left=coverLeft>480.f-coverRight;
            const float low=left ? 2.f : std::min(478.f,coverRight+14.f);
            const float high=left ? std::max(2.f,coverLeft-14.f) : 478.f;
            muzzle=contact=std::lerp(low,high,(lane+.5f)/lanes())-target.x;
            ink=row ? BulletKind::Orb : BulletKind::Needle;
        } else switch(sector) {
        case 1:
            // Signalman answers from three separate lamps; the clipper's
            // opposed jaws instead cross over the ticket on their way in.
            muzzle=midboss ? -tooth*.36f : ((lane%3)-1)*39.f;
            ink=midboss ? BulletKind::Diamond : BulletKind::Needle;
            break;
        case 2:
            muzzle=(lane%2 ? -1.f : 1.f)*(midboss ? 32.f : 47.f);
            bend=hand()*(midboss ? 96.f : 166.f)*(lane%2 ? -.64f : 1.f);
            ink=row ? BulletKind::Diamond : BulletKind::Needle;
            break;
        case 3:
            // Two dishes send trains of crests. One reverses the curvature
            // of its partner at the carrier crossing.
            muzzle=hand()*(beat ? -39.f : 39.f)+(lane%3-1)*(midboss ? 6.f : 11.f);
            bend=(row%2 ? -1.f : 1.f)*hand()*(midboss ? 98.f : 152.f);
            ink=row%2 ? BulletKind::Diamond : BulletKind::Orb;
            break;
        case 4:
            // Staggered valves send a rising cross-current over the pilot.
            muzzle=tooth*(midboss ? .48f : .83f);
            bend=midboss ? 124.f : 212.f;
            ink=row ? BulletKind::Needle : BulletKind::Orb;
            break;
        default:
            // Five nibs superimpose separate impressions on the same page.
            muzzle=(lane%5-2)*(midboss ? 12.f : 18.f);
            ink=row==1 ? BulletKind::Orb : BulletKind::Diamond;
            break;
        }
        const float acrossHere=broadside() ? target.y : target.x;
        const float breadth=broadside() ? 640.f : 480.f;
        muzzle=std::clamp(acrossHere+muzzle,2.f,breadth-2.f)-acrossHere;
        const auto start=fieldPoint(muzzle,depth);
        const auto landing=fieldPoint(contact,0.f);
        const Vec2 accel=broadside() ? Vec2{0.f,bend} : Vec2{bend*aspect(),0.f};
        const Vec2 velocity{(landing.x-start.x)/t-.5f*accel.x*t,(landing.y-start.y)/t-.5f*accel.y*t};
        // Past the aimed crossing the round keeps its tangent and leaves
        // the plate. This is the motor's burn time, not a projectile lifetime.
        return {.origin=start,.velocity=velocity,.acceleration=accel,.curveTime=t+.32f,.kind=ink};
    }
};
} // namespace neon
