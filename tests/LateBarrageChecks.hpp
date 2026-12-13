#pragma once
#include "ReentryChecks.hpp"

#include "Game.hpp"
#include "DistrictBosses.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace neon::late_barrage_tests {

inline constexpr std::array lateTechniques{
    BossSignature::Interference,BossSignature::Backscatter,BossSignature::Spillway,
    BossSignature::Maelstrom,BossSignature::RoseWindow,BossSignature::Palimpsest,
    BossSignature::Doppler,BossSignature::PhaseKey,BossSignature::Siphon,BossSignature::Breakwater,
    BossSignature::Quire,BossSignature::Pendulum,BossSignature::Oculus,BossSignature::Rubric,BossSignature::Coda,
    BossSignature::ScissorDive,BossSignature::ValveWake,BossSignature::GateLatch,BossSignature::RouteSwitch,
    BossSignature::RavenSlip,BossSignature::TicketPunch,BossSignature::Perforation,BossSignature::FareFold,
    BossSignature::Tightrope,BossSignature::Slackline,BossSignature::Counterweight,BossSignature::ForkProngs,
    BossSignature::BeatNote,BossSignature::Overtone,BossSignature::Bobline,BossSignature::Sounding,
    BossSignature::Mooring,BossSignature::WaxDrip,BossSignature::Signet,BossSignature::WickFlame
};

inline void require(bool ok,const char* why) {
    if (!ok) throw std::runtime_error(why);
}

inline float distance(Vec2 a,Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }

inline void checkReceiverAndWaterLevels() {
    for (float width : {240.f,480.f,1680.f}) for (auto difficulty : allDifficulties) {
        SignaturePlan plan{};
        plan.width=width; plan.height=FieldHeight; plan.difficulty=difficulty;
        plan.focus={width-18.f,FieldHeight-19.f}; plan.side=1;
        for (auto kind : {BossSignature::Doppler,BossSignature::Breakwater}) {
            plan.kind=kind; plan.phase=kind==BossSignature::Doppler ? 4 : 5;
            plan.beats=plan.authoredBeats();
            const bool columns=kind==BossSignature::Doppler;
            const Vec2 first=plan.refugePoint(0), second=plan.refugePoint(1), third=plan.refugePoint(2);
            require(columns ? distance(first,second)<.01f && distance(second,third)>50.f :
                              distance(first,third)<.01f && distance(first,second)>50.f,
                    "Receiver and tidal refuge did not require their distinct three-step readings");
            for (int beat=0;beat<plan.beats;++beat) {
                const Vec2 refuge=plan.refugePoint(beat);
                const Vec2 wrong=beat==0 ? plan.focus : columns && beat==1 ? third : plan.refugePoint(beat-1);
                bool blocksWrong=false;
                for (int ray=0;ray<plan.count(beat);++ray) {
                    const auto path=plan.path(beat,ray);
                    const float crossing=columns ? (plan.focus.y-path.origin.y)/path.velocity.y :
                                                   (plan.focus.x-path.origin.x)/path.velocity.x;
                    require(crossing>=0.f,"A wave was born behind its receiver");
                    const Vec2 contact=path.pointAt(crossing);
                    require(distance(contact,refuge)>25.f,"Live wave spilled into its marked opening");
                    if (distance(contact,wrong)<1.f) blocksWrong=true;
                }
                require(blocksWrong,"Wrong order or waiting in the previous opening should meet a live tooth");
            }
            auto archive=plan; archive.revisedSteps=false;
            require(distance(archive.refugePoint(0),archive.refugePoint(2))<16.f &&
                    distance(plan.refugePoint(1),archive.refugePoint(1))>1.f,
                    "An older practice entry inherited the new sequence of marks");
        }
        // A player who has already flown over the boss needs a route along
        // the outer wing. Asking for an up/down crossing would run into it.
        plan.focus={width*.5f,22.f};
        for (auto kind : {BossSignature::PhaseKey,BossSignature::Breakwater}) {
            plan.kind=kind;
            require(plan.overheadChannel() && plan.refugePoint(0).y==plan.focus.y,
                    "An upper-deck route crossed the guardian's patrol height");
            const auto first=plan.path(0,0);
            require(std::abs(first.velocity.y)>std::abs(first.velocity.x),
                    "The upper-deck warning changed axes without rotating its shots");
            auto archive=plan; archive.revisedSteps=false;
            require(!archive.overheadChannel(),"A recorded broadside turned into an overhead attack");
            auto resized=plan;
            resized.focus.x=width*.17f;
            resized.refitWidth(2.6f);
            require(resized.overheadChannel(),"Changing window width rotated the locked wave midway through its warning");
        }
        plan.kind=BossSignature::Doppler;
        for (float altitude : {79.f,128.f}) {
            plan.focus.y=altitude;
            require(std::abs(plan.refugePoint(0).y-98.f)>=52.f,
                    "The tower's listening line crossed the guardian's flight deck");
        }
    }
}

inline void checkCrossfireRoutes() {
    for(float width:{240.f,480.f,1680.f}) for(int side:{-1,1}) {
        SignaturePlan s;
        s.phase=3; s.difficulty=Difficulty::Ultimate; s.width=width; s.height=640.f; s.side=side;
        s.focus={side>0 ? width-12.f : width*.5f,side>0 ? 570.f : 320.f};
        for(auto kind:{BossSignature::Crossing,BossSignature::RelayEcho,BossSignature::Counterflow,BossSignature::Coda}) {
            s.kind=kind; s.beats=s.authoredBeats();
            for(int beat=0;beat<s.beats;++beat) {
                const auto pair=signatureCrossfire(s,signatureEntries[static_cast<unsigned>(kind)].sector,beat);
                if(kind==BossSignature::RelayEcho) {
                    require(!pair.count() && !s.fieldCurtain(3,beat).count(),
                            "Unrelated projectiles masked a recalled receiver");
                    const auto pin=s.path(beat,s.count(beat)-1);
                    const auto old=beat ? s.echoTarget(beat-1) : s.focus;
                    const auto target=s.echoTarget(beat);
                    require(distance(pin.pointAt(.54f/difficultyTuning(s.difficulty).bulletSpeed),old)<.02f &&
                            distance(target,old)>18.f,"A recalled station did not force its timed step");
                    continue;
                }
                require(pair.count()>=20 && pair.count()<=36,"Crossfire pair absent or over budget");
                if(kind==BossSignature::Crossing) for(int i=0;i<s.beats;++i)
                    require(std::abs(pair.gap.x-s.anchor(i).x)>s.trainHalfWidth()+7.f,"Crossfire marked an occupied track");
                for(int ray=0;ray<pair.count();++ray) {
                    const auto path=pair.path(ray);
                    for(int tick=0;tick<160;++tick) {
                        const auto bullet=path.pointAt(tick/32.f);
                        // Later banks are already in flight while the pilot walks to the next notch.
                        for(int i=1;i<pair.markCount;++i) {
                            const Vec2 a=pair.marks[i-1],b=pair.marks[i];
                            const float dx=b.x-a.x,dy=b.y-a.y;
                            const float along=std::clamp(((bullet.x-a.x)*dx+(bullet.y-a.y)*dy)/std::max(.001f,dx*dx+dy*dy),0.f,1.f);
                            require(distance(bullet,{a.x+along*dx,a.y+along*dy})>7.7f,"Crossfire clipped the walk between two announced marks");
                        }
                    }
                }
            }
        }
    }
    for(int sector:{2,3}) {
        SignaturePlan s;
        s.kind=sector==2 ? BossSignature::WingDive : BossSignature::RelayEcho;
        s.phase=1; s.difficulty=Difficulty::Ultimate; s.focus={11,619}; s.width=480; s.height=640; s.beats=s.authoredBeats();
        // The archived carrier used its separate wingman to close the previous pad.
        // A current carrier carries the pin in its signal ring, tested above.
        if(sector==3) s.distinctFigures=false;
        auto p=signatureCrossfire(s,sector,0);
        const auto needle=p.path(p.guideRay(1));
        require(distance(needle.pointAt(.58f),s.focus)<.1f && distance(p.gap,s.focus)>20.f,
                "The opening wing or carrier allowed a stationary pilot to ignore the lock");
        s.crossfireEnabled=false;
        require(s.echoTarget(0).x==s.focus.x && signatureCrossfire(s,sector,0).count()==0,
                "An old recording acquired the revised receiver or its pin");
    }
}

inline void checkMotion() {
    SignaturePlan plan{};
    plan.width=480.f; plan.height=FieldHeight; plan.focus={240.f,540.f};
    plan.phase=3; plan.difficulty=Difficulty::Hard;
    for (const auto technique : lateTechniques) {
        plan.kind=technique;
        plan.beats=plan.authoredBeats();
        for (int beat=0;beat<plan.beats;++beat) {
            const int count=plan.count(beat);
            require(count>8 && count<=115,"Late technique lost its shot budget");
            require(beat==0 ? plan.delay(beat)==0.f : plan.delay(beat)-plan.delay(beat-1)>.30f,
                    "Late technique released a beat before its warning could be read");
            for (int ray=0;ray<count;ray+=3) {
                const auto shot=plan.path(beat,ray);
                auto stepping=shot;
                constexpr float dt=1.f/60.f;
                for (int n=1;n<=162;++n) {
                    const auto end=stepping.pointAt(dt), velocity=stepping.velocityAt(dt);
                    const float released=std::max(0.f,dt-stepping.hold);
                    stepping.hold=std::max(0.f,stepping.hold-dt);
                    stepping.curveTime=std::max(0.f,stepping.curveTime-released);
                    stepping.origin=end; stepping.velocity=velocity;
                    require(distance(end,shot.pointAt(n*dt))<.024f,
                            "Live late technique diverged from its continuous warning");
                }
            }
        }
    }
    plan.kind=BossSignature::Maelstrom;
    const auto whirl=plan.path(0,4);
    auto wide=whirl;
    wide.origin.x*=2.8f; wide.velocity.x*=2.8f; wide.turnAspect*=2.8f;
    const auto hub=plan.anchor(0);
    const float radius=distance(whirl.origin,hub);
    for (float t : {.05f,.31f,.72f}) {
        const auto p=whirl.pointAt(t),w=wide.pointAt(t);
        require(std::abs(distance(p,hub)-radius)<.012f && distance(w,{p.x*2.8f,p.y})<.015f,
                "A resized whirlpool lost its orbit or the announced exit tangent");
    }
    plan.kind=BossSignature::Backscatter;
    const auto echo=plan.path(0,0);
    const auto returning=echo.velocityAt(echo.curveTime);
    require(returning.x*echo.velocity.x+returning.y*echo.velocity.y<0.f && echo.curveTime>0.f,
            "The returning echo never reversed towards its receiver");
    plan.kind=BossSignature::Palimpsest;
    const auto glyph=plan.path(2,0);
    require(glyph.hold>=.45f && distance(glyph.origin,glyph.pointAt(glyph.hold))==0.f &&
            distance(glyph.origin,glyph.pointAt(glyph.hold+.10f))>18.f && glyph.velocity.x==0.f,
            "The final vertical stroke moved before its ink dried");
    for (auto kind : {BossSignature::Seal,BossSignature::RelayEcho,BossSignature::Backscatter,
                      BossSignature::RoseWindow,BossSignature::Palimpsest}) {
        plan.kind=kind;
        plan.phase=3;
        auto reprise=plan;
        reprise.phase=8;
        require(plan.authoredBeats()==reprise.authoredBeats(),"A later reprise grew extra beats");
        for (int beat=0;beat<plan.authoredBeats();++beat) {
            require(plan.count(beat)==reprise.count(beat) && plan.delay(beat)==reprise.delay(beat),
                    "A later reprise lost its authored tempo or shot budget");
            for (int ray=0;ray<plan.count(beat);++ray)
                require(distance(plan.path(beat,ray).pointAt(.83f),reprise.path(beat,ray).pointAt(.83f))<.01f,
                        "A later reprise changed its announced geometry");
        }
    }
}

struct Emission {
    BarragePath path;
    float release;
};

// Wait a quarter second after the lamp, then use real focused movement to
// reach the advertised opening. Test closest approach between ticks as well.
inline void fly(const SignaturePlan& plan) {
    constexpr float dt=1.f/30.f;
    const float warning=.92f;
    std::vector<Emission> pattern;
    const int sector=signatureEntries[static_cast<unsigned>(plan.kind)].sector;
    for (int beat=0;beat<plan.beats;++beat) {
        for (int ray=0;ray<plan.count(beat);++ray) pattern.push_back({plan.path(beat,ray),warning+plan.delay(beat)});
        // Columns move monotonically to their exit X and then fall straight.
        // Checking both endpoints proves that every point of the focused
        // approach and the subsequent moves between refuges stay open.
        const auto field=plan.fieldCurtain(sector,beat);
        if(!field.count()) continue;
        for(int i=0;i<plan.beats;++i) {
            const float mark=plan.refugePoint(i).x;
            require(mark>=field.safeLeft && mark<=field.safeRight &&
                    plan.focus.x>=field.safeLeft && plan.focus.x<=field.safeRight,
                    "The column warning excluded a step of the route to the refuge");
        }
        for(int ray=0;ray<field.count();++ray) {
            const auto path=field.path(ray);
            const float a=path.origin.x,b=path.pointAt(4.f).x;
            require((std::min(a,b)>field.safeRight || std::max(a,b)<field.safeLeft) &&
                    std::abs(path.velocityAt(4.f).x)<.001f,
                    "A curling field column entered the advertised route");
        }
    }
    Vec2 pilot=plan.focus;
    int visibleBeat=0;
    Vec2 goal=plan.refugePoint(visibleBeat);
    for (int frame=0;frame<219;++frame) {
        const float time=frame*dt;
        const bool shutter=plan.kind==BossSignature::Oculus && plan.distinctFigures;
        if (visibleBeat+1<plan.beats && time>=warning+plan.delay(visibleBeat)+(shutter ? .47f : 0.f)) {
            const float progress=plan.beatProgress(visibleBeat+1,time-warning);
            if(!plan.authoredActions || !plan.hasActionVariant() ||
               plan.markedOpeningBeat(visibleBeat+1,progress)==visibleBeat+1)
                goal=plan.refugePoint(++visibleBeat);
        }
        const Vec2 previous=pilot;
        const float left=distance(goal,pilot);
        if (time>=.25f && left>0.f) {
            const float step=std::min(1.f,PlayerFocusSpeed*dt/left);
            pilot.x+=(goal.x-pilot.x)*step; pilot.y+=(goal.y-pilot.y)*step;
        }
        for (const auto& emission : pattern) {
            const auto& p=emission.path;
            const float age=time-emission.release;
            if (age+dt<=p.hold) continue;
            const float start=std::max(age,p.hold);
            const float finish=p.extinguishAtBend ? std::min(age+dt,p.hold+p.curveTime) : age+dt;
            if(start>=finish) continue;
            const auto first=p.pointAt(start),last=p.pointAt(finish);
            const float from=std::clamp((start-age)/dt,0.f,1.f),to=std::clamp((finish-age)/dt,0.f,1.f);
            const Vec2 a{first.x-std::lerp(previous.x,pilot.x,from),first.y-std::lerp(previous.y,pilot.y,from)};
            const Vec2 b{last.x-std::lerp(previous.x,pilot.x,to),last.y-std::lerp(previous.y,pilot.y,to)};
            const float dx=b.x-a.x,dy=b.y-a.y,sq=dx*dx+dy*dy;
            const float along=sq>0.f ? std::clamp(-(a.x*dx+a.y*dy)/sq,0.f,1.f) : 0.f;
            const float hit=PlayerHitRadius+(p.kind==BulletKind::Orb ? 4.2f : 3.5f);
            if (std::hypot(a.x+along*dx,a.y+along*dy)<hit+.5f) {
                throw std::runtime_error("Late barrage sealed its announced route: pattern="+std::to_string(int(plan.kind))+
                    " phase="+std::to_string(plan.phase)+" width="+std::to_string(plan.width)+
                    " rank="+std::to_string(int(plan.difficulty))+" side="+std::to_string(plan.side)+
                    " x="+std::to_string(plan.focus.x)+" y="+std::to_string(plan.focus.y));
            }
        }
    }
    require(distance(goal,pilot)<.01f,"Advertised quiet point is outside the pilot's reachable area");
}

inline bool threatensLock(const SignaturePlan& plan) {
    for (int beat=0;beat<plan.beats;++beat) for (int ray=0;ray<plan.count(beat);++ray) {
        const auto shot=plan.path(beat,ray);
        const float hit=PlayerHitRadius+(shot.kind==BulletKind::Orb ? 4.2f : 3.5f);
        for (int tick=0;tick<600;++tick)
            if (distance(shot.pointAt(tick/120.f),plan.focus)<hit) return true;
    }
    return false;
}

inline void checkOculusShadow() {
    for(auto rank:allDifficulties) for(float width:{240.f,480.f,795.f,1680.f}) for(int side:{-1,1}) {
        SignaturePlan p;
        p.kind=BossSignature::Oculus; p.width=width; p.height=640.f; p.side=side;
        p.difficulty=rank; p.phase=6; p.beats=p.authoredBeats();
        p.focus={side<0 ? 11.f : width-11.f,side<0 ? 19.f : 619.f};
        const auto first=scoreGeometry::oculusShutter(p,0),second=scoreGeometry::oculusShutter(p,1);
        require(distance(first.plate,second.plate)<.01f && distance(first.lamp,second.lamp)>50.f,
                "The cathedral lamps did not cast two shadows from one fixed shutter");
        for(int beat=0;beat<p.beats;++beat) {
            const auto cover=scoreGeometry::oculusShutter(p,beat);
            const auto shadow=p.readPoint(beat);
            bool left=false,right=false;
            for(int i=0;i<p.count(beat);++i) {
                const auto ray=p.path(beat,i);
                const auto incident=ray.pointAt(cover.arrival*scoreGeometry::OculusShutter::plateDepth);
                const auto end=ray.pointAt(cover.arrival);
                require(ray.extinguishAtBend==(std::abs(incident.x-cover.plate.x)<=cover.halfWidth+.001f),
                        "A cathedral ray disagreed with the visible shutter edge");
                if(ray.extinguishAtBend)
                    require(distance(incident,end)<.01f && std::abs(end.y-cover.plate.y)<.01f,
                            "The cathedral shutter let a stopped shot reach its shadow");
                else {
                    require(std::abs(end.y-shadow.y)<.01f && std::abs(end.x-shadow.x)>12.f,
                            "A cathedral ray hit inside the cast shadow");
                    left|=end.x<shadow.x; right|=end.x>shadow.x;
                }
            }
            require(left && right && distance(p.path(beat,0).pointAt(cover.arrival),beat ? p.readPoint(0) : p.focus)<.01f,
                    "Waiting at the old bearing avoided the exposed rays");
        }
        auto old=p; old.distinctFigures=false;
        require(old.anchor(0).x==old.focus.x && old.delay(1)<p.delay(1),
                "An archived shutter acquired a new lamp or a new tempo");
    }
}

inline void checkCathedralStrokes() {
    const auto hitsMark=[](const SignaturePlan& plan,int beat,Vec2 mark) {
        for(int ray=0;ray<plan.count(beat);++ray) {
            const auto shot=plan.path(beat,ray);
            for(int tick=0;tick<=120;++tick)
                if(distance(shot.pointAt(shot.hold+tick/90.f),mark)<6.5f) return true;
        }
        return false;
    };
    for(auto rank:allDifficulties) for(float width:{320.f,795.f,1680.f}) for(int side:{-1,1}) {
        SignaturePlan p;
        p.phase=3; p.kind=BossSignature::Palimpsest; p.width=width; p.height=640.f; p.difficulty=rank;
        p.focus={side>0 ? width-13.f : 13.f,side>0 ? 602.f : 31.f}; p.side=side; p.beats=p.authoredBeats();
        const auto first=p.refugePoint(0), slide=p.refugePoint(1);
        require(first.y==slide.y && distance(first,slide)>=42.f && distance(slide,p.refugePoint(2))<.01f,
                "The printing press failed to teach a turn along its open margin");
        require(hitsMark(p,0,p.focus) && hitsMark(p,2,first),"A pilot could ignore the locking type");
        auto archive=p;
        archive.revisedSteps=false;
        require(distance(archive.refugePoint(0),archive.refugePoint(1))<.01f &&
                distance(archive.refugePoint(1),archive.refugePoint(2))>40.f,
                "An archived press acquired the advance instruction");
        p.phase=8; p.kind=BossSignature::Coda; p.beats=p.authoredBeats();
        Vec2 previous=p.focus;
        for(int beat=0;beat<p.beats;++beat) {
            const auto gap=p.refugePoint(beat);
            const float minimumStep=p.focus.y<98.f ? 15.f : 32.f;
            require(distance(previous,gap)>minimumStep && (gap.x==previous.x || gap.y==previous.y),
                    "The cathedral finale no longer turns a corner between strokes");
            require(hitsMark(p,beat,previous),"A final stroke left the previous mark open");
            previous=gap;
        }
    }
}

// Follow the marks actually visible in a live encounter. A new warning can
// turn the pilot back towards the last volley even if both scores pass in
// isolation. Use real focus input, collision, boss timing and projectile culling.
inline void checkRepeatedWarnings() {
    enum class Start { Lower, Above, Beside };
    struct Encounter { int sector, phase; Start start{Start::Lower}; };
    constexpr Encounter encounters[]{
        {1,2},{1,3},{2,2},{2,3},{3,2},{3,3},{3,4},{4,2},{4,3},{4,4},{4,5},
        {5,2},{5,3},{5,4},{5,5},{5,6},{5,7},{5,8},
        {1,3,Start::Above},{2,3,Start::Beside},{3,4,Start::Above},{4,5,Start::Above},
        {5,3,Start::Above},{5,6,Start::Above},{5,6,Start::Beside},{5,8,Start::Above}
    };
    constexpr float dt=1.f/60.f;
    for(auto [sector,phase,start]:encounters) for(float width:{320.f,795.f}) for(auto rank:{Difficulty::Easy,Difficulty::Ultimate}) {
        Game game;
        game.difficulty=rank;
        game.startPractice(sector);
        game.setFieldWidth(width);
        game.bossPhase=phase;
        switch(start) {
        case Start::Lower: game.player.pos={width*.32f,540.f}; break;
        case Start::Above: game.player.pos={width*.5f,19.f}; break;
        case Start::Beside: game.player.pos={width*.38f-53.f,79.f}; break;
        }
        game.player.invulnerable=0.f;
        Enemy boss;
        boss.kind=EnemyKind::Boss;
        boss.pos={width*.5f,98.f};
        boss.radius=41.f;
        boss.maxHp=bossFor(sector).phaseHp(phase);
        boss.hp=boss.maxHp/2;
        boss.techniqueActive=true;
        boss.shotTimer=1.7f;
        game.enemies.push_back(boss);
        Vec2 goal=game.player.pos;
        int warnings=0, warnedAt=0;
        for(int frame=0;frame<5100 && warnings<5;++frame) {
            const auto& enemy=game.enemies.front();
            if(enemy.tell.pattern==AttackPattern::Signature && frame-warnedAt>=15)
                goal=enemy.tell.signature.refugePoint(0);
            if(enemy.sequence.kind!=BossSignature::None) {
                const auto& plan=enemy.sequence;
                const float progress=plan.beatProgress(enemy.nextBeat,enemy.sequenceAge);
                goal=plan.refugePoint(plan.markedOpeningBeat(enemy.nextBeat,progress));
            }
            if(enemy.counter.active() && enemy.counter.age>=15.f*dt &&
               (enemy.counter.temporary || enemy.partingScore.kind!=BossSignature::None))
                goal=enemy.counter.exit;
            Input input;
            input.focus=true;
            input.moveX=(goal.x-game.player.pos.x)/(dt*PlayerFocusSpeed);
            input.moveY=(goal.y-game.player.pos.y)/(dt*PlayerFocusSpeed);
            game.update(dt,input);
            for(const auto& event:game.events) {
                if(event.kind==EventKind::SignatureWarning) {warnedAt=frame; ++warnings;}
                if(event.kind==EventKind::CriticalContact || event.kind==EventKind::PlayerHit)
                    throw std::runtime_error("Previous barrage obstructed next mark in district "+std::to_string(sector)+
                        " bar "+std::to_string(phase)+" warning "+std::to_string(warnings)+" width "+std::to_string(width)+
                        " start "+std::to_string(int(start))+" rank "+std::to_string(int(rank)));
            }
        }
        require(warnings==5,"Late guardian stopped issuing moves between the marked steps");
    }
}

inline void checkIndividualFigures() {
    using enum BossSignature;
    SignaturePlan p;
    p.width=480.f; p.height=640.f; p.focus={193.f,527.f}; p.side=1; p.phase=2;
    for(auto rank:allDifficulties) for(auto kind:{Perforation,Counterweight,BeatNote,Sounding,Signet,ScissorDive,Siphon,Quire}) {
        p.difficulty=rank; p.kind=kind; p.beats=p.authoredBeats();
        const auto first=p.readPoint(0), next=p.readPoint(1);
        require(distance(first,next)>40.f,"The second movement could be ignored");
        auto old=p; old.distinctFigures=false;
        require(distance(old.readPoint(0),old.readPoint(1))<=6.f,"An archived motion inherited the new walk");
        bool shut=false;
        for(int i=0;i<p.count(1) && !shut;++i) {
            const auto path=p.path(1,i);
            for(int tick=0;tick<430 && !shut;++tick)
                shut=distance(path.pointAt(tick/90.f),first)<7.f;
        }
        require(shut,"A signature marked a move without closing the previous opening");
        if(kind==Sounding) require(distance(next,p.focus)<.01f,"A reflected sounding lost its return to the bait");
        if(kind==Perforation || kind==Quire || kind==Counterweight)
            require(first.x==next.x && first.y!=next.y,"A crosscut, page or cable lost its right-angle escape");
    }
    p.difficulty=Difficulty::Ultimate;
    for(auto kind:{Maelstrom,Backscatter,Signet,RoseWindow,RouteSwitch,RelayEcho}) {
        p.kind=kind; p.beats=p.authoredBeats();
        const int sector=signatureEntries[static_cast<unsigned>(kind)].sector;
        for(int beat=0;beat<p.beats;++beat)
            require(!p.fieldCurtain(sector,beat).count() && !signatureCrossfire(p,sector,beat).count(),
                    "A solo figure was obscured by a generic curtain or wingman");
    }
    constexpr std::pair<BossSignature,OuterFigure> flights[]{
        {Crossing,OuterFigure::Signal},{ScissorDive,OuterFigure::Pinion},{Interference,OuterFigure::Carrier},
        {Spillway,OuterFigure::Surge},{Quire,OuterFigure::Leaves}
    };
    for(auto [kind,figure]:flights) {
        p.kind=kind; p.beats=p.authoredBeats();
        const int sector=signatureEntries[static_cast<unsigned>(kind)].sector;
        const auto outer=p.fieldCurtain(sector,0);
        require(outer.count()>0 && outer.rows==1 && outer.figure==figure,"A district lost its own outer flight");
        auto old=p; old.distinctFigures=false;
        require(old.fieldCurtain(sector,0).figure==OuterFigure::Columns,"A recorded curtain changed shape");
    }
}

inline void checkSignalContactAndPump() {
    SignaturePlan p;
    p.kind=BossSignature::GateLatch; p.phase=2; p.width=480.f; p.height=640.f;
    p.focus={204.f,522.f}; p.difficulty=Difficulty::Ultimate; p.beats=p.authoredBeats();
    for(int side:{-1,1}) for(int beat=0;beat<p.beats;++beat) {
        p.side=side;
        const auto contact=districtSignal::blockContact(p,beat);
        const auto start=districtSignal::blockRunner(p,beat,0.f);
        const auto end=districtSignal::blockRunner(p,beat,1.f);
        require(distance(end,contact)<.01f && distance(start,end)>45.f &&
                distance(contact,p.anchor(beat))<.01f,"The block runner did not make contact with the armed signal");
        require(std::abs(p.refugePoint(beat).y-contact.y)>45.f,"A matched siding closed over the pilot");
        for(int i=0;i<p.count(beat);++i) {
            const auto shot=p.path(beat,i);
            require(std::abs(shot.origin.y-contact.y)<=11.1f && shot.velocity.y==0.f && shot.curveTime==0.f,
                    "A signal closed a track whose sign did not light");
        }
    }
    p.kind=BossSignature::Maelstrom; p.phase=3; p.beats=p.authoredBeats();
    const auto wait=p.readPoint(0), land=p.readPoint(1);
    require(distance(wait,land)>50.f && p.markedOpeningBeat(1,.99f)==0,
            "The upper gauge sent the pilot downstream before the pump engaged");
    for(bool current:{true,false}) {
        Game g;
        g.startPractice(4); g.bossPhase=3; g.player.pos=wait;
        auto attack=AttackTell{}; attack.pattern=AttackPattern::Signature; attack.signature=p;
        attack.signature.distinctFigures=current;
        g.bossDischarge={attack,g.elapsed,1};
        for(int i=0;i<11;++i) g.update(1.f/60.f,{});
        const auto middle=g.player.pos;
        Input pause; pause.pause=true; g.update(1.f/60.f,pause);
        g.update(.20f,{});
        require(distance(middle,g.player.pos)<.01f,"A paused sluice continued carrying the ship");
        g.update(1.f/60.f,pause);
        reentry_tests::finishCountdown(g);
        for(int i=0;i<33;++i) g.update(1.f/60.f,{});
        require(distance(g.player.pos,current ? land : wait)<.03f,
                "The sluice thrust disagreed with its projected landing or displaced an archived pilot");
    }
    for(int ray=5*(5+int(p.difficulty));ray<p.count(1);++ray) {
        const auto gauge=p.path(1,ray);
        const float time=(ray-(5*(5+int(p.difficulty))))/6*.045f+.25f+gauge.hold;
        require(time>.44f && distance(gauge.pointAt(time),wait)<6.f && distance(gauge.pointAt(time),land)>45.f,
                "The closing gauge hit the projected landing or opened before the drift ended");
    }
}

inline void checkSignalAndWaterActions() {
    using enum BossSignature;
    for(auto rank:allDifficulties) for(int side:{-1,1}) {
        SignaturePlan p;
        p.width=480.f; p.height=640.f; p.focus={240.f,506.f}; p.side=side; p.phase=2; p.difficulty=rank;
        for(auto kind:{ForkProngs,Overtone,Interference,Bobline,Mooring}) {
            p.kind=kind; p.beats=p.authoredBeats();
            auto archived=p; archived.authoredActions=false;
            require(!signalWater::active(archived) && p.delay(1)>archived.delay(1),
                    "A saved version-seven drill acquired the live instrument");
            const auto first=p.refugePoint(0),second=p.refugePoint(1);
            require(distance(first,second)>35.f && p.markedOpeningBeat(1,.10f)==0 && p.markedOpeningBeat(1,.55f)==1,
                    "The route lost its wait or the transfer through the opening");
            bool catchesWait=false;
            for(int ray=0;ray<p.count(1);++ray) {
                const auto path=p.path(1,ray);
                for(int tick=0;tick<120;++tick) {
                    const float age=tick/120.f;
                    if(age>=path.hold && age<path.hold+path.curveTime && distance(path.pointAt(age),first)<6.f)
                        catchesWait=true;
                }
            }
            require(catchesWait,"A pilot could camp at the first reading through both exposures");
        }
        p.kind=Interference;
        const auto crest=p.path(0,0),trough=p.path(0,1),neighbor=p.path(0,2);
        require(crest.extinguishAtBend && trough.extinguishAtBend && crest.curveTime==trough.curveTime &&
                distance(crest.pointAt(crest.curveTime),trough.pointAt(trough.curveTime))<.01f &&
                neighbor.curveTime>crest.curveTime+.4f,"The null cut more than the cancelling pair");
        p.kind=ForkProngs;
        require(p.path(0,0).curveTime>.85f && p.path(0,1).curveTime<.30f &&
                p.path(0,0).velocity.y!=p.path(0,1).velocity.y,"The muted tine never separated from the sounding one");
        p.kind=Overtone;
        const auto hub=signalWater::ringHub(p), near=p.refugePoint(0),far=p.refugePoint(1);
        const auto inner=signalWater::direction(hub,near),outer=signalWater::direction(hub,far);
        require(distance(hub,far)>distance(hub,near)+15.f && inner.x*outer.x+inner.y*outer.y<.83f,
                "The two harmonic gaps collapsed onto the same radial line");
        p.kind=Bobline;
        require(p.path(0,12).curveTime<p.path(0,17).curveTime &&
                p.path(0,37).hold<p.path(0,42).hold && p.path(0,17).origin.y==p.path(0,42).origin.y,
                "The sinking buoy did not reappear at its own slot after the transfer");
        p.kind=Mooring;
        const int edge=p.count(0)/3;
        const auto buoy=signalWater::mooringVertex(p,2,0.f),adrift=signalWater::mooringVertex(p,2,1.22f);
        require(distance(buoy,adrift)>19.f && distance(signalWater::mooringVertex(p,0,0.f),signalWater::mooringVertex(p,0,1.22f))<.01f &&
                p.path(0,edge+edge/2).curveTime<.3f && p.path(0,edge/2).curveTime>1.f &&
                p.path(0,2*edge+edge/2).curveTime>1.f,"A taut mooring line opened with the slack edge");
    }
    for(auto kind:{Interference,ForkProngs,Overtone,Bobline,Mooring}) {
        Game g;
        g.startPractice(kind==Bobline || kind==Mooring ? 4:3);
        g.bossPhase=2; g.player.invulnerable=2.f;
        auto& boss=g.enemies.emplace_back();
        boss.kind=EnemyKind::Boss; boss.pos=boss.origin={240.f,98.f};
        boss.maxHp=600; boss.hp=280; boss.techniqueActive=true; boss.shotTimer=10.f; boss.nextBeat=1;
        auto& p=boss.sequence;
        p.kind=kind; p.width=480.f; p.height=640.f; p.focus=g.player.pos; p.phase=2; p.beats=p.authoredBeats();
        const float opens=signalWater::openingTime(p);
        int sounds=0;
        for(int tick=0;tick<54;++tick) {
            g.update(1.f/60.f,{});
            for(const auto& event:g.events) if(event.kind==EventKind::InstrumentOpening) {
                require(event.signature==kind && std::abs((tick+1)/60.f-opens)<.018f,
                        "An instrument accent sounded outside its real opening tick");
                ++sounds;
            }
        }
        require(sounds==1,"The instrument opening was silent or doubled");
    }
    AttackTell fork{};
    fork.tuningTines=true; fork.pattern=AttackPattern::Ring; fork.count=16; fork.speed=182.f;
    fork.spacing=.3926991f; fork.echo={12,BulletKind::Diamond,.2f,.5235988f,114.f};
    const auto bass=fork.rayPath({240,100},false,1), high=fork.rayPath({240,100},true,1);
    require(bass.origin.x+40.f<high.origin.x && high.hold>bass.hold+.08f &&
            bass.acceleration.x!=high.acceleration.x,"Both branches of the tuning fork used one pulse");
}

inline void check() {
    checkSignalAndWaterActions();
    checkIndividualFigures();
    checkSignalContactAndPump();
    checkCrossfireRoutes();
    checkReceiverAndWaterLevels();
    checkMotion();
    checkCathedralStrokes();
    checkOculusShadow();
    for (float width : {360.f,795.f,1680.f}) for (auto rank : allDifficulties) {
        for (Vec2 start : {Vec2{11.f,619.f},Vec2{width*.5f,FieldHeight*.5f},Vec2{width-11.f,19.f}}) {
            for (auto kind : lateTechniques) {
                SignaturePlan plan{};
                plan.kind=kind; plan.phase=kind>=BossSignature::Doppler ? 8 : kind>=BossSignature::RoseWindow ? 3 : 2;
                plan.width=width; plan.height=FieldHeight; plan.focus=start;
                plan.difficulty=rank; plan.side=start.x<width*.5f ? -1 : 1;
                plan.beats=plan.authoredBeats();
                fly(plan);
                if (kind>=BossSignature::Doppler)
                    require(threatensLock(plan),"A late guardian allowed the pilot to ignore its warning");
            }
        }
    }
}
} // namespace neon::late_barrage_tests
