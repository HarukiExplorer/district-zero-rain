#pragma once

#include "BossBarrage.hpp"
#include "DroneFlight.hpp"
#include "GuardianPhrasing.hpp"
#include <array>

namespace neon {

// The auxiliary mounts answer the main weapon between volleys. A charge locks
// the pilot once. The next mount takes its own reading, after the first shot.
struct DistrictBattery {
    int sector{}, phase{}, rank{}, volley{}, beat{}, beats{};
    bool midboss{}, sighted{}, guarded{};
    float age{}, period{}, width{480.f};
    float coverLeft{}, coverRight{}, gateUntil{};
    Vec2 target{}; // Captured on the 480 x 640 flight plate.
    Vec2 launchHull{}; // Boss position when its observable wing first leaves the bay.
    float flightAge{-1.f};
    float dockingLeft{};
    float stagingAtLock{};
    float flank{}; // Signed shoulder selected once, on the 480-wide flight plate.
    bool stationed{}, issued{}, aimedWing{};
    std::array<Vec2,2> lastPorts{}, lastBearings{};
    std::array<int,2> carrierHp{};
    std::array<float,2> carrierFlash{};
    std::array<DroneStep,2> steps{};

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
    bool deployed() const { return flightAge>=0.f; }
    bool hasFiredFromFormation() const { return stationed; }
    float stagingProgress() const { return stationed ? 1.f : std::clamp(flightAge/.48f,0.f,1.f); }
    float sortieProgress() const { return sighted ? std::min(1.f,progress()/.82f) : 0.f; }
    void launch(Vec2 hull,Vec2 pilot) {
        launchHull=hull;
        carrierFlash.fill(0.f);
        steps={};
        flightAge=0.f;
        stationed=false;
        flank=0.f;
        if(aimedWing) {
            const float offset=std::clamp(2.f*pilot.x/width-1.f,-1.f,1.f);
            // The middle fifth is neutral. Beyond it, the search lamps close
            // on the occupied side; the raven's sweep cuts in from the other.
            const float t=std::clamp((std::abs(offset)-.20f)/.64f,0.f,1.f);
            flank=std::copysign(t*t*(3.f-2.f*t),offset)*(sector==1 ? 1.f : -1.f);
        }
        if(!issued) {
            carrierHp.fill(maxCarrierHp());
            issued=true;
        }
    }
    static constexpr float DockTime=.48f;
    static constexpr float MinSortieTime=.64f;
    // Ultimate wings survive several aimed volleys even after they dock.
    int maxCarrierHp() const { return 5+2*rank+std::min(3,phase/2); }
    float fireAt() const { return (beat+1)*period; }
    float lead() const { return std::min(period,.54f-.035f*rank); }
    float progress() const { return period>0.f ? std::clamp(1.f-(fireAt()-age)/lead(),0.f,1.f) : 0.f; }
    float aspect() const { return width/480.f; }
    float hand() const { return (volley+beat+int(midboss))%2 ? -1.f : 1.f; }
    bool broadside() const { return !guarded && (sector==4 || (sector==5 && (phase==7 || (phase!=3 && beat==1)))); }
    int lanes() const { return (midboss ? 5 : 7)+2*rank+2*std::min(phase/2,3); }
    // Allocate the wing before it has seen the player. A compact dish or
    // typewriter head has one carriage; a wide rail uses one at either end.
    // Clipping a bank at the edge later must not create or delete a carrier.
    int carriers() const {
        const float rail=(lanes()-1)*14.f+34.f;
        float span=0.f;
        switch(sector) {
        case 1: span=midboss ? rail*.36f : 78.f; break;
        case 2: span=midboss ? 64.f : 94.f; break;
        case 3: span=midboss ? 12.f : 22.f; break;
        case 4: span=rail*(midboss ? .48f : .83f); break;
        case 5: span=midboss ? 48.f : 72.f; break;
        }
        return span>52.f ? 2 : 1;
    }
    Vec2 stagePoint(int slot) const {
        if(stationed) return lastPorts[slot];
        const float side=slot ? 1.f : -1.f;
        if(aimedWing) {
            const float span=(75.f+17.f*std::abs(flank))*aspect();
            const float margin=16.f*aspect();
            const float centre=std::clamp(launchHull.x+52.f*flank*aspect(),margin+span,width-margin-span);
            return {centre+side*span,launchHull.y+54.f+side*flank*22.f};
        }
        // The valves and typebars cover the full breadth on very short
        // transfers. Stage them farther down the field before the reading.
        // This shelf belongs to the mechanism, never to the pilot's lock.
        if(sector==4 || sector==5) {
            const float centre=std::lerp(launchHull.x,width*.5f,.48f);
            const float span=carriers()==1 ? 0.f : (midboss ? 56.f : 75.f)*aspect();
            return {std::clamp(centre+side*span,12.f,width-12.f),
                    std::max(launchHull.y+54.f,sector==4 ? 248.f : 264.f)};
        }
        const float span=(midboss ? 56.f : 75.f)*aspect();
        return {std::clamp(launchHull.x+side*span,12.f,width-12.f),
                launchHull.y+(midboss ? 43.f : 54.f)};
    }
    Vec2 stageBearing(int slot) const { return stationed ? lastBearings[slot] : Vec2{0.f,1.f}; }
    int groupForPort(int port) const { return carriers()>1 && port>=portsPerRow()/2 ? 1 : 0; }
    bool alive(int slot) const { return deployed() && slot>=0 && slot<carriers() && carrierHp[slot]>0; }
    bool armoured(int slot) const { return carriers()==2 && alive(slot) && !alive(1-slot); }
    int damageCarrier(int slot,int damage) {
        if(damage<=0 || !alive(slot) || armoured(slot)) return 0;
        const int taken=std::min(carrierHp[slot],damage);
        carrierHp[slot]-=taken;
        if(!carrierHp[slot] && carriers()==2) carrierFlash[1-slot]=0.f;
        return taken;
    }
    float carrierSize() const { return midboss ? 29.f : 33.f; }
    float radius() const { return carrierSize()*.45f; }
    float carrierTravel() const { return sighted ? sortieProgress() : stagingProgress(); }
    BarragePath headPath(int slot) const {
        const int port=(2*slot+1)*portsPerRow()/(2*carriers());
        return path(port);
    }
    DroneCourse carrierCourse(int slot) const {
        const Vec2 stage=stagePoint(slot),bearing=droneDirection(stageBearing(slot));
        if(!stationed) {
            const auto bay=droneEjection(launchHull,stage,bearing,midboss,slot,slot ? 1 : -1);
            if(!sighted) return bay;
            const auto at=bay.sample(stagingAtLock);
            const auto head=headPath(slot);
            return droneTransfer(at.nose,{-std::sin(at.angle),std::cos(at.angle)},head.origin,head.velocity);
        }
        if(!sighted) return droneTransfer(stage,bearing,stage,bearing);
        const auto head=headPath(slot);
        return droneTransfer(stage,bearing,head.origin,head.velocity);
    }
    Vec2 bodyCentre(int slot) const {
        return carrierCourse(slot).sample(carrierTravel()).bodyCentre(carrierSize());
    }
    void retainPorts() {
        for(int slot=0;slot<carriers();++slot) {
            const auto gun=headPath(slot);
            lastPorts[slot]=gun.origin;
            lastBearings[slot]=gun.velocity;
        }
        stationed=true;
    }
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
        stagingAtLock=stagingProgress();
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
        if(aimedWing && !guarded && std::abs(flank)>.35f) sign=-std::copysign(1.f,flank);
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
        float depth=(along<(broadside()?240.f:320.f) ? 1.f : -1.f)*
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
        if(aimedWing && !guarded) {
            // Move the whole unbroken bank. Each named bore remains distinct
            // even when the pilot baits a lamp or a feather at the field edge.
            const float reach=sector==1 ? 39.f : 47.f;
            const float side=muzzle/reach;
            const float spread=reach*(1.f+.18f*std::abs(flank));
            const float centre=std::clamp(acrossHere+48.f*flank,16.f+spread,464.f-spread);
            muzzle=centre+side*spread-acrossHere;
            depth+=side*flank*(sector==1 ? 17.f : 24.f);
        } else muzzle=std::clamp(acrossHere+muzzle,2.f,breadth-2.f)-acrossHere;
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
