#pragma once
#include "Game.hpp"
#include "DroneFlight.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace neon::districtBatteryTests {
inline void checkDroneCruise() {
    constexpr float tau=2.f*std::numbers::pi_v<float>;
    const auto speedLimit=[&](const DroneCourse& course,int frames,float bound,float size=31.f) {
        auto previous=course.sample(0.f);
        for(int i=1;i<=frames;++i) {
            const auto pose=course.sample(float(i)/frames);
            const auto from=previous.bodyCentre(size),to=pose.bodyCentre(size);
            if(std::hypot(to.x-from.x,to.y-from.y)>bound)
                throw std::runtime_error("A drone jumped through its flight instead of crossing the lane");
            if(std::abs(std::remainder(pose.angle-previous.angle,tau))>7.9f/frames)
                throw std::runtime_error("A drone reversed its attitude between adjacent flight frames");
            previous=pose;
        }
    };
    // Two adjacent tidal salvos use parallel ports, thirteen units apart.
    // The craft brakes and backs up with its nose still on the pilot.
    const auto tide=droneTransfer({240,374},{0,1},{240,361},{0,1});
    speedLimit(tide,11,4.f);
    for(int i=0;i<=40;++i) if(std::cos(tide.sample(i/40.f).angle)<.999f)
        throw std::runtime_error("Backing out of a tidal port spun the carriage around");
    // A cross-field press on Ultimate may have just eleven frames to travel.
    for(float side:{-1.f,1.f}) {
        const Vec2 bay{240.f-side*130.f,152.f},bore{240.f+side*190.f,413.f};
        speedLimit(droneTransfer(bay,{0,1},bore,{0,1}),11,50.f);
        speedLimit(droneEjection({240,98},bore,{side,-.42f},true,0,int(-side)),20,36.f);
        speedLimit(droneRecovery(bore,{side,.25f},{240,98},false,0,int(side)),28,29.f);
    }
    // The stop before targeting follows the sector, even when the pilot
    // baits a diagonal transfer to either bottom corner. The lock only
    // chooses the destination and never teleports a carriage.
    for(int sector:{4,5}) for(bool mid:{false,true}) {
        DistrictBattery wing{};
        wing.midboss=mid;
        wing.sector=sector;
        wing.rank=4;
        wing.phase=3;
        wing.period=.22f;
        const Vec2 hull{177.f,100.f};
        wing.launch(hull,{15.f,615.f});
        wing.flightAge=.48f;
        auto other=wing;
        other.launch(hull,{465.f,35.f});
        for(int slot=0;slot<wing.carriers();++slot) {
            const auto seat=wing.stagePoint(slot);
            if(seat!=other.stagePoint(slot) || seat.y<210.f || seat.y>275.f)
                throw std::runtime_error("The tidal or cathedral carriage read the pilot before its lock");
            const auto at=wing.carrierCourse(slot).sample(1.f);
            for(float x:{15.f,240.f,465.f}) {
                auto locked=wing;
                locked.charge({x,615.f});
                const auto course=locked.carrierCourse(slot);
                const auto before=course.sample(0.f);
                if(before.nose!=at.nose || std::cos(before.angle-at.angle)<.9999f ||
                   course.sample(1.f).nose!=locked.headPath(slot).origin)
                    throw std::runtime_error("A pilot lock detached the carriage from its flight path");
                speedLimit(course,11,droneSpan(wing.carrierSize()),wing.carrierSize());
            }
        }
    }
}

inline void checkGeometry() {
    checkDroneCruise();
    // The aircraft leaves a bay inside the silhouette and has turned onto
    // the outgoing bearing when its illustrated muzzle reaches the live bore.
    const Vec2 hull{234.f,92.f};
    for(bool mid:{true,false}) for(int slot:{0,1,2})
        for(Vec2 bore:{Vec2{19.f,477.f},Vec2{464.f,426.f},Vec2{246.f,58.f},hull})
            for(Vec2 bearing:{Vec2{-180.f,70.f},Vec2{1.f,-312.f},Vec2{0.f,0.f}}) {
                const auto start=droneFlightPose(hull,bore,bearing,mid,slot,0.f);
                if(start.nose!=start.socket || std::hypot(start.socket.x-hull.x,start.socket.y-hull.y)>40.f)
                    throw std::runtime_error("A drone did not leave a bay on its carrier");
                for(int frame=0;frame<=20;++frame) {
                    const auto pose=droneFlightPose(hull,bore,bearing,mid,slot,frame/20.f);
                    if(!std::isfinite(pose.angle) || !std::isfinite(pose.nose.x) || !std::isfinite(pose.nose.y))
                        throw std::runtime_error("A banking drone lost its attitude");
                }
                const auto lock=droneFlightPose(hull,bore,bearing,mid,slot,1.f);
                const float speed=std::hypot(bearing.x,bearing.y);
                const Vec2 axis=speed>0.f ? Vec2{bearing.x/speed,bearing.y/speed} : Vec2{0.f,1.f};
                if(lock.nose!=bore || -std::sin(lock.angle)*axis.x+std::cos(lock.angle)*axis.y<.999f)
                    throw std::runtime_error("A docked drone disagreed with its firing bore");
            }
    for(int sector=1;sector<=5;++sector) for(bool mid:{false,true}) for(int rank:{0,2,4}) {
        for(float width:{320.f,480.f,720.f}) for(int beat:{0,1}) {
            DistrictBattery rack{};
            rack.sector=sector; rack.midboss=mid; rack.phase=mid?3:7; rack.rank=rank;
            rack.beat=beat; rack.volley=1; rack.width=width;
            for(Vec2 point:{Vec2{14,30},Vec2{464,62},Vec2{240,490},Vec2{15,625},Vec2{466,621}}) {
                const auto start=Vec2{point.x*rack.aspect(),point.y};
                rack.charge(start);
                const auto refuge=rack.fieldPoint(rack.escapeStep(),0.f);
                const auto head=rack.path(rack.lanes()/2);
                const auto impact=head.pointAt(rack.passageTime());
                if(std::hypot(impact.x-start.x,impact.y-start.y)>.003f)
                    throw std::runtime_error("A district battery let the captured position stand still");
                // Wait for the wind-up, then move at focus speed until clear.
                // A 0.18 s reaction even on the shortest late-bar wind-ups
                // leaves the charge plus the real flight of the leading tooth.
                for(int i=0;i<rack.count();++i) {
                    const auto ray=rack.path(i);
                    const int port=(i%rack.lanes())%rack.portsPerRow();
                    const auto bore=rack.path(i/rack.lanes()*rack.lanes()+port);
                    if(ray.origin!=bore.origin)
                        throw std::runtime_error("A district battery released a round outside its drilled row");
                    const auto a=ray.pointAt(ray.curveTime), b=ray.pointAt(ray.curveTime+.2f);
                    if(ray.extinguishAtBend || std::hypot(b.x-a.x,b.y-a.y)<8.f)
                        throw std::runtime_error("A secondary battery round stopped at the end of its burn");
                    for(int frame=0;frame<=300;++frame) {
                        const float t=frame/60.f;
                        const auto live=ray.pointAt(t);
                        if(t>ray.curveTime && (live.x<0.f || live.x>width || live.y<0.f || live.y>FieldHeight)) break;
                        const float length=std::hypot(refuge.x-start.x,refuge.y-start.y);
                        const float progress=std::min(1.f,(t+.02f)*PlayerFocusSpeed/length);
                        const Vec2 pilot{std::lerp(start.x,refuge.x,progress),std::lerp(start.y,refuge.y,progress)};
                        if(std::hypot(pilot.x-live.x,pilot.y-live.y)<=7.2f)
                            throw std::runtime_error("A battery tooth blocked its moving opening in district "+
                                std::to_string(sector)+" phase "+std::to_string(rack.phase)+" beat "+std::to_string(beat)+
                                " at "+std::to_string(point.x)+","+std::to_string(point.y)+" width "+std::to_string(width));
                    }
                }
            }
        }
    }
}
inline void checkCarrierInterruption(int sector,int target,bool bomb) {
    constexpr float dt=1.f/60.f;
    Game game;
    game.startPractice(sector);
    game.screen=Screen::Playing; game.bossIntro={}; game.enemies.clear();
    game.difficulty=Difficulty::Ultimate; game.bossPhase=1; game.sectorTime=SectorDuration+1.f;
    game.player.pos={240.f,505.f}; game.player.invulnerable=60.f;
    auto& boss=game.enemies.emplace_back();
    boss.kind=EnemyKind::Boss; boss.pos=boss.origin={240.f,98.f};
    boss.radius=41.f; boss.hp=boss.maxHp=400; boss.shotTimer=8.f;
    auto& rack=boss.battery;
    rack.sector=sector; rack.phase=1; rack.rank=4; rack.width=FieldWidth;
    rack.period=1.f; rack.beats=2; rack.launch(boss.pos,game.player.pos); rack.flightAge=1.f; rack.age=.99f;
    rack.charge(game.player.pos);
    game.update(dt,{});
    if(rack.beat!=1 || !rack.hasFiredFromFormation())
        throw std::runtime_error("An interruption test missed the first active salvo");
    for(auto& round:game.bullets) if(round.batteryRound) round.trainingVolley=713;
    const auto oldLive=std::count_if(game.bullets.begin(),game.bullets.end(),[](const auto& b){return b.trainingVolley==713;});
    if(oldLive!=rack.count()) throw std::runtime_error("An intact wing did not fire its complete first salvo");
    // Strike the parked, visibly firing wing between two real releases.
    const Vec2 at=rack.bodyCentre(target);
    if(bomb) {
        BombAttack pulse{};
        pulse.pilot=Pilot::Shion; pulse.count=1;
        pulse.strikes[0]={at,at,0.f,0.f,8.f};
        game.bombsInFlight.push_back(pulse);
    } else {
        game.shots.push_back({at,{0.f,-24.f}});
        game.update(dt,{});
        if(!rack.alive(target) || rack.carrierHp[target]!=rack.maxCarrierHp()-1)
            throw std::runtime_error("A deployed gun was removed or ignored by one ordinary shot");
        for(int i=0;i<rack.carrierHp[target];++i) game.shots.push_back({at,{0.f,-24.f}});
    }
    game.update(dt,{});
    if(rack.alive(target) || (rack.carriers()==2 && !rack.armoured(1-target)))
        throw std::runtime_error("A destroyed battery did not disable its carriage and shield its partner");
    if(game.phaseSeal.interception!=(bomb ? 0 : 200) || game.player.score!=game.phaseSeal.interception)
        throw std::runtime_error("Only a direct interception may earn the bar's drone bonus");
    const auto loss=std::find_if(game.events.begin(),game.events.end(),[](const auto& event){
        return event.kind==EventKind::Destroy && event.droneBreak;
    });
    if(loss==game.events.end() || loss->value!=(bomb?0:200) || loss->droneBreak->span!=droneSpan(rack.carrierSize()))
        throw std::runtime_error("A broken carriage carried the wrong silhouette or intercept award");
    if(!bomb && std::count_if(game.bullets.begin(),game.bullets.end(),[](const auto& b){return b.trainingVolley==713;})!=oldLive)
        throw std::runtime_error("Destroying the mobile gun removed shots already travelling");
    if(rack.carriers()==2) {
        const int remaining=1-target;
        if(rack.damageCarrier(remaining,rack.maxCarrierHp()) || !rack.alive(remaining))
            throw std::runtime_error("A second simultaneous hit bypassed the remaining gun's shield");
        if(!bomb) {
            for(int i=0;i<5;++i) game.shots.push_back({rack.bodyCentre(remaining),{}});
            game.update(dt,{});
            const auto deflected=std::count_if(game.events.begin(),game.events.end(),[](const auto& e) {
                return e.kind==EventKind::ShieldDeflect;
            });
            if(deflected!=1 || rack.carrierFlash[remaining]<=0.f || rack.carrierHp[remaining]!=rack.maxCarrierHp())
                throw std::runtime_error("An armoured battery must reflect a burst once and keep firing");
        }
    }
    for(int f=0;f<90 && rack.running();++f) game.update(dt,{});
    if(rack.running()) throw std::runtime_error("The second salvo lost its cadence after a carrier kill");
    int expected=0;
    for(int i=0;i<rack.count();++i)
        expected+=(rack.groupForPort((i%rack.lanes())%rack.portsPerRow())!=target);
    const auto newlyLaunched=std::count_if(game.bullets.begin(),game.bullets.end(),[](const auto& b){
        return b.batteryRound && b.trainingVolley!=713;
    });
    if(newlyLaunched!=expected || expected>=rack.count())
        throw std::runtime_error("The next salvo did not lose exactly the disabled carriage's bores");
    if(rack.deployed() || int(boss.returningDrones.size())!=rack.carriers()-1)
        throw std::runtime_error("A destroyed gun returned or a fired rack remained in the arena");
    if(!boss.returningDrones.empty() && !boss.returningDrones.front().armoured)
        throw std::runtime_error("The returning survivor lost its defence");
}
inline void checkAimedPlacement() {
    for(int sector:{1,2}) for(float width:{320.f,480.f,720.f}) {
        DistrictBattery left{},mid{},right{};
        for(auto* rack:{&left,&mid,&right}) {
            rack->sector=sector; rack->rank=4; rack->phase=2; rack->width=width;
            rack->aimedWing=true;
        }
        const Vec2 hull{width*.5f,98.f},sight{width*.5f,432.f};
        left.launch(hull,{width*.08f,480.f}); mid.launch(hull,sight); right.launch(hull,{width*.92f,480.f});
        const float sign=sector==1 ? 1.f : -1.f;
        if(left.flank*sign>-.99f || mid.flank!=0.f || right.flank*sign<.99f)
            throw std::runtime_error("The lamps or raven selected the wrong pursuit shoulder");
        for(int slot:{0,1}) {
            const float lead=(right.stagePoint(slot).x-left.stagePoint(slot).x)/left.aspect();
            if(sign*lead<95.f || std::abs(left.stagePoint(slot).y-right.stagePoint(slot).y)<40.f)
                throw std::runtime_error("The deployment read did not change the actual station layout");
        }
        for(auto* rack:{&left,&mid,&right}) {
            const float frozen=rack->flank;
            for(float targetX:{.02f,.5f,.98f}) {
                rack->charge({width*targetX,432.f});
                if(rack->flank!=frozen) throw std::runtime_error("The later firing lock swung the deployed formation");
                const auto a=rack->headPath(0),b=rack->headPath(1);
                if(a.origin.x<1.f || b.origin.x<1.f || std::max(a.origin.x,b.origin.x)>width-1.f ||
                   std::abs(a.origin.x-b.origin.x)/rack->aspect()<36.f)
                    throw std::runtime_error("Baiting from the edge collapsed or hid a pair of occupied muzzles");
                const auto hit=rack->path(rack->lanes()/2).pointAt(rack->passageTime());
                if(std::hypot(hit.x-width*targetX,hit.y-432.f)>.003f)
                    throw std::runtime_error("The adaptive deployment lost the announced crossing");
                const Vec2 start{width*targetX,432.f}, refuge=rack->fieldPoint(rack->escapeStep(),0.f);
                const float distance=std::abs(refuge.x-start.x);
                for(int i=0;i<rack->count();++i) {
                    const auto ray=rack->path(i);
                    for(int frame=0;frame<150;++frame) {
                        const float time=frame/60.f;
                        const auto live=ray.pointAt(time);
                        const float x=std::lerp(start.x,refuge.x,std::min(1.f,(time+.02f)*PlayerFocusSpeed/distance));
                        if(std::hypot(x-live.x,start.y-live.y)<7.2f)
                            throw std::runtime_error("An aimed wing closed its advertised focus-speed exit");
                    }
                }
            }
            rack->charge(sight);
        }
        if(sign*(right.headPath(0).origin.x-left.headPath(0).origin.x)/left.aspect()<94.f)
            throw std::runtime_error("The ship moved but the detached firing bore ignored its flank");
        if(left.escapeStep()*right.escapeStep()>=0.f)
            throw std::runtime_error("The pursued and intercepted approaches left the same escape route");
        left.guard(width*.33f,width*.64f);right.guard(width*.33f,width*.64f);
        for(int i=0;i<left.count();++i) if(left.path(i).origin!=right.path(i).origin)
            throw std::runtime_error("A shutter guard inherited a player's pursuit bait");
        right.launch(hull,{width*.08f,400.f});
        if(right.flank!=left.flank) throw std::runtime_error("A later sortie ignored the pilot's new flank");
    }
    // Check the live dispatch, not just the bank math. Hold fire and park in
    // the left gutter: every fixed flight must stay neutral on the same input.
    for(int district=1;district<=5;++district) for(bool mid:{false,true}) {
        Game game; game.startPractice(district);
        if(mid) {
            game.sectorTime=game.interceptionTime()-1.f/120.f;
            game.update(1.f/60.f,{});
        }
        game.screen=Screen::Playing; game.bossIntro={}; game.enemies.clear();
        game.difficulty=Difficulty::Ultimate;
        if(!mid) game.sectorTime=SectorDuration+1.f;
        game.bossPhase=mid ? 0 : 1; game.midbossPhase=mid ? 1 : 0;
        game.player.invulnerable=60.f; game.player.pos={24.f,465.f};
        auto& e=game.enemies.emplace_back();
        e.kind=mid ? EnemyKind::Midboss : EnemyKind::Boss; e.pos=e.origin={240.f,98.f};
        e.radius=mid ? 28.f : 41.f; e.hp=e.maxHp=600; e.shotTimer=.4f;
        bool sampled=false;
        for(int f=0;f<200 && !sampled;++f) {
            game.update(1.f/60.f,{});
            if(e.battery.deployed()) {
                sampled=true;
                if(bool(e.battery.flank)!=(!mid && (district==1 || district==2)))
                    throw std::runtime_error("A fixed track or unattached pattern acquired a player's shoulder");
            }
        }
        if(!sampled) throw std::runtime_error("The deployment scope test missed its first primary cue");
    }
}
inline void checkRepeatSorties(int sector,int phase) {
    Game game;
    game.startPractice(sector);
    game.screen=Screen::Playing; game.bossIntro={}; game.enemies.clear();
    game.difficulty=Difficulty::Ultimate; game.bossPhase=phase; game.sectorTime=SectorDuration+1.f;
    game.player.invulnerable=60.f;
    auto& boss=game.enemies.emplace_back();
    boss.kind=EnemyKind::Boss; boss.hp=boss.maxHp=600; boss.pos=boss.origin={240.f,98.f};
    boss.radius=41.f; boss.shotTimer=.4f;
    int returned=0,departures=0,previousDock=-1000;
    bool hullFiredDuringSortie=false;
    for(int frame=0;frame<1400 && returned<3;++frame) {
        const auto& wing=boss.battery;
        const bool airborne=wing.deployed(), pending=wing.running();
        const int previousPrimary=boss.volley, previousTrain=wing.volley;
        game.update(1.f/60.f,{});
        auto& rack=boss.battery;
        if(pending && boss.volley>previousPrimary && rack.running() && rack.volley==previousTrain)
            hullFiredDuringSortie=true;
        if(!airborne && rack.deployed()) {
            if(!boss.returningDrones.empty() || frame<=previousDock ||
               rack.launchHull!=boss.pos || rack.hasFiredFromFormation())
                throw std::runtime_error("A recurring P3 battery launched before its previous wing docked");
            ++departures;
        }
        for(const auto& ev:game.events) if(ev.kind==EventKind::BatteryShot) {
            const auto& fired=boss.releasedBattery;
            if(!fired.deployed() || fired.sortieProgress()!=1.f)
                throw std::runtime_error("A high-tempo salvo fired before its guns reached the bores");
            if(fired.beat+1<fired.beats) continue;
            if(rack.deployed() || int(boss.returningDrones.size())!=rack.carriers())
                throw std::runtime_error("Final P3 rounds left an idle or duplicated airborne rack");
            for(const auto& ship:boss.returningDrones) {
                const auto pose=droneRecovery(ship.from,ship.bearing,boss.pos,false,ship.slot,ship.launchSide);
                if(ship.age!=0.f || ship.from!=fired.headPath(ship.slot).origin ||
                   pose.sample(1).nose!=droneBay(boss.pos,false,ship.slot,ship.launchSide))
                    throw std::runtime_error("A returning drone lost the physical muzzle or its moving bay");
            }
            previousDock=frame; ++returned;
        }
    }
    if(returned!=3 || departures<3) throw std::runtime_error("A district battery failed its repeating sortie cycle");
    if(sector==FinalSector && !hullFiredDuringSortie)
        throw std::runtime_error("The cathedral press waited for an outstanding remote salvo");
    // Break the next flight at half health while the aircraft is in open
    // space. Its return belongs to the same living hull as the new technique.
    for(int f=0;f<180 && (!boss.battery.deployed() || boss.battery.flightAge<.25f);++f)
        game.update(1.f/60.f,{});
    if(!boss.battery.deployed()) throw std::runtime_error("The wing was missing before the technique shift");
    const int returning=boss.battery.carriers();
    boss.hp=boss.maxHp/2+1;
    game.shots.push_back({boss.pos,{}});
    game.update(1.f/60.f,{});
    if(!boss.techniqueActive || boss.battery.deployed() || int(boss.returningDrones.size())!=returning)
        throw std::runtime_error("A half-bar technique lost or duplicated a returning carrier");
}
inline void check() {
    checkGeometry();
    checkAimedPlacement();
    checkCarrierInterruption(1,0,false);
    checkCarrierInterruption(1,1,true);
    checkCarrierInterruption(3,0,false);
    checkRepeatSorties(1,3);
    checkRepeatSorties(FinalSector,4);
    // A volley viewed at the original centre contact must already have a
    // visible longitudinal silhouette, even on the narrower interception hull.
    for(int district=1;district<=5;++district) for(bool mid:{false,true}) {
        DistrictBattery rack{};
        rack.sector=district; rack.midboss=mid; rack.phase=2; rack.rank=4;
        rack.charge({240.f,490.f});
        float low=1000.f,high=-1000.f;
        for(int lane=0;lane<rack.lanes();++lane) {
            const auto at=rack.path(lane).pointAt(rack.passageTime());
            const float depth=rack.broadside() ? at.x : at.y;
            low=std::min(low,depth); high=std::max(high,depth);
        }
        if(high-low<19.f)
            throw std::runtime_error("A district's normal battery collapsed to a flat front");
    }
    constexpr float dt=1.f/60.f;
    for(int sector=1;sector<=5;++sector) for(bool mid:{false,true}) {
        Game game;
        game.startPractice(sector);
        game.difficulty=Difficulty::Ultimate;
        if(mid) {
            game.sectorTime=game.interceptionTime()-dt*.5f;
            game.update(dt,{});
            if(!game.midbossActive()) throw std::runtime_error("Expected the district interception");
            game.screen=Screen::Playing;
            game.bossIntro={};
            game.enemies.clear();
        }
        game.bossPhase=mid ? 0 : 1; game.midbossPhase=mid ? 1 : 0;
        if(!mid) game.sectorTime=SectorDuration+1.f;
        game.player.invulnerable=60.f;
        auto& boss=game.enemies.emplace_back();
        boss.kind=mid ? EnemyKind::Midboss : EnemyKind::Boss;
        boss.pos=boss.origin={240.f,98.f};
        boss.radius=mid?28.f:41.f; boss.hp=boss.maxHp=400; boss.shotTimer=.4f;
        int launch=0,auxiliary=0,departure=-1;
        float first=-1.f,interval=0.f;
        for(int step=0;step<600 && launch<2;++step) {
            const auto charging=boss.battery;
            game.update(dt,{});
            const auto& active=boss.battery;
            if(!charging.deployed() && active.deployed()) {
                departure=step;
                if(active.launchHull!=boss.pos || active.running() || active.sighted || active.stagingProgress()!=0.f)
                    throw std::runtime_error("A battery failed to depart visibly before its primary volley");
                const auto port=active.stagePoint(0);
                if(std::hypot(port.x-boss.pos.x,port.y-boss.pos.y)<40.f ||
                   !std::isfinite(active.sortieProgress()) || active.sortieProgress()!=0.f)
                    throw std::runtime_error("An unarmed carriage failed to clear the boss silhouette");
            }
            if(charging.deployed() && active.deployed() && charging.launchHull!=active.launchHull)
                throw std::runtime_error("A navigating carriage jumped back to a moving boss");
            if(!charging.sighted && active.sighted && (departure<0 || active.target!=game.player.pos))
                throw std::runtime_error("A secondary gun acquired its target before the player lock");
            for(const auto& event:game.events) {
                if(event.kind==EventKind::EnemyShot && event.impactTarget==boss.kind && event.bossPhase==1) {
                    if(!launch && (departure<0 || step<=departure || !active.deployed()))
                        throw std::runtime_error("The primary volley fired before the carrier left its bay");
                    if(!launch) {first=game.elapsed-active.age; interval=3.f*active.period;}
                    ++launch;
                }
                if(event.kind==EventKind::BatteryShot) {
                    ++auxiliary;
                    if(launch!=1 || std::abs(game.elapsed-first-auxiliary*interval/3.f)>dt+.0003f)
                        throw std::runtime_error("The secondary mount missed its third of the district beat");
                    const auto& recoil=boss.releasedBattery;
                    if(!charging.sighted || !recoil.sighted || recoil.beat!=charging.beat ||
                       recoil.target!=charging.target || recoil.launchHull!=charging.launchHull ||
                       std::abs(boss.batteryFiredAt-boss.age)>.0001f)
                        throw std::runtime_error("A firing battery lost its charged sockets on the release tick");
                    for(int slot=0;auxiliary==1 && slot<active.carriers();++slot)
                        if(!active.hasFiredFromFormation() || active.stagePoint(slot)!=recoil.headPath(slot).origin ||
                           active.stageBearing(slot)!=recoil.headPath(slot).velocity || recoil.sortieProgress()!=1.f)
                            throw std::runtime_error("A carriage lost its firing station between salvos");
                    for(int i=0;i<recoil.count();++i)
                        if(recoil.path(i).origin!=charging.path(i).origin)
                            throw std::runtime_error("A battery muzzle moved between charge and recoil");
                }
            }
        }
        if(launch!=2 || auxiliary!=2) throw std::runtime_error("An Ultimate district lost its triple firing cadence");
    }
}
} // namespace neon::districtBatteryTests
