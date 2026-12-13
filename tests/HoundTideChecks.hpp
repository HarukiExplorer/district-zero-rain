#pragma once

#include "Game.hpp"
#include "DistrictMidbosses.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace neon::hound_tide_tests {

inline constexpr float tick=1.f/60.f;
inline void require(bool condition,const char* message) {
    if (!condition) throw std::runtime_error(message);
}
inline bool received(const Game& game,EventKind kind) {
    return std::any_of(game.events.begin(),game.events.end(),[&](const Event& e){return e.kind==kind;});
}
inline Game practiceTechnique(int sector,int phase,Difficulty difficulty,float width) {
    Game g;
    g.setFieldWidth(width);
    g.difficulty=difficulty;
    Input menu,district,start;
    menu.menu.openPractice=true;
    district.menu.practiceStart=PracticeStart::Guardian;
    district.menu.practiceStage=sector;
    start.start=true;
    for (const auto& input:{menu,district,start,Input{},start}) g.update(tick,input);
    g.player.invulnerable=80.f;
    while (g.bossIntro.active() || g.phaseBreak>0.f) g.update(tick,{});
    while (g.bossPhase<phase) {
        const auto& boss=g.enemies.front();
        g.shots.assign(boss.hp,PlayerShot{boss.pos,{}});
        g.update(tick,{});
        while (g.phaseBreak>0.f) g.update(tick,{});
    }
    const auto& boss=g.enemies.front();
    g.shots.assign(boss.hp-boss.maxHp/2,PlayerShot{boss.pos,{}});
    g.update(tick,{});
    require(boss.techniqueActive,"The selected guardian bar did not enter its technique");
    return g;
}

inline void checkCrossings() {
    for (auto difficulty:allDifficulties) {
        Game g=practiceTechnique(1,1,difficulty,480.f);
        int warnings=0,shots=0;
        for (int frame=0;frame<60*20 && shots<3;++frame) {
            g.update(tick,{});
            for (const Event& event:g.events) {
                if (event.signature!=BossSignature::Crossing) continue;
                if (event.kind==EventKind::SignatureWarning) {
                    ++warnings;
                    require(g.enemies.front().tell.signature.beats==warnings,
                            "The first crossing must introduce one occupied track before the double");
                } else if (event.kind==EventKind::EnemyShot) {
                    if (++shots==1)
                        require(g.enemies.front().sequence.kind==BossSignature::None,"A single track fired an unannounced echo");
                    require(event.beat==(shots==3?1:0),"The two-track crossing lost its delay");
                }
            }
        }
        require(warnings==2 && shots==3,"The Hound never escalated from one to two tracks");
    }
}

inline void checkRailAndWingFinishers() {
    for(auto kind:{BossSignature::RouteSwitch,BossSignature::RavenSlip}) for(auto rank:allDifficulties) {
        SignaturePlan plan{};
        plan.kind=kind; plan.phase=3; plan.width=480.f; plan.height=FieldHeight;
        plan.focus={240.f,540.f}; plan.side=-1; plan.difficulty=rank; plan.beats=plan.authoredBeats();
        const auto first=plan.refugePoint(0), second=plan.refugePoint(1), last=plan.refugePoint(2);
        require(std::abs(first.x-plan.focus.x)>45.f && second.x==first.x && last.x==plan.focus.x,
                "The rail or wing finisher never handed the original lane back");
        require((kind==BossSignature::RouteSwitch ? std::abs(second.y-first.y)>42.f : second.y==first.y) &&
                last.y==second.y,"The switchback and the wing wake asked for the same maneuver");
        for(int beat=0;beat<3;++beat) {
            const Vec2 missed=beat==0 || (kind==BossSignature::RavenSlip && beat==1) ? plan.focus : plan.refugePoint(beat-1);
            const Vec2 correct=plan.refugePoint(beat);
            float missDistance=1e5f, clearDistance=1e5f;
            for(int ray=0;ray<plan.count(beat);++ray) {
                const auto path=plan.path(beat,ray);
                for(int tick=0;tick<=120;++tick) {
                    const auto at=path.pointAt(tick/120.f);
                    missDistance=std::min(missDistance,std::hypot(at.x-missed.x,at.y-missed.y));
                    clearDistance=std::min(clearDistance,std::hypot(at.x-correct.x,at.y-correct.y));
                }
            }
            require(missDistance<7.f && clearDistance>10.f,"A rail or wing warning marked the wrong lane");
        }
        plan.revisedSteps=false;
        require(plan.refugePoint(2).x!=last.x && plan.delay(1)==.67f,
                "A saved flight from before the rail and wing changes lost its original route or timing");
    }
}

inline void checkAimedShots(const Game& open) {
    for (const Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
        Game g=open;
        g.pilot=pilot;
        auto& e=g.enemies.front();
        const int prior=e.hp;
        bool heard=false;
        for (int i=0;i<52;++i) {
            g.player.pos={e.tideValve.position(e.pos).x,265.f};
            Input shot; shot.fire=shot.focus=true;
            g.update(tick,shot);
            heard |= received(g,EventKind::ValveHit);
        }
        require(heard && prior-e.hp>=9,"A pilot could not punish the open valve with regular shots");
    }
    for (bool wing:{false,true}) {
        Game g=open;
        const auto& e=g.enemies.front();
        const int prior=e.hp;
        const Vec2 target=wing ? e.tideValve.position(e.pos) : e.pos;
        g.shots.push_back({{target.x,target.y+33.f},{0.f,-2100.f}});
        g.update(tick,{});
        require(prior-e.hp==(wing?3:1) && received(g,EventKind::ValveHit)==wing,
                "The exposed port and ordinary armour did not resolve independent damage");
    }
    Game interrupted=open;
    auto& e=interrupted.enemies.front();
    e.hp=1;
    interrupted.shots.push_back({e.tideValve.position(e.pos),{}});
    interrupted.update(tick,{});
    require(interrupted.bossPhase==open.bossPhase+1 && !e.tideValve.open() && e.tideValve.side==0 &&
            interrupted.bullets.empty(),"A broken bar left a live pressure valve");

    Game defeated=open;
    auto& last=defeated.enemies.front();
    defeated.bossPhase=bossFor(4).phases;
    last.hp=1;
    last.flightBank=.066f;
    defeated.shots.push_back({last.tideValve.position(last.pos),{}});
    defeated.update(tick,{});
    const auto& impact=defeated.wreckImpact;
    require(impact.bank>.055f && impact.bank<=.073f,"The destroyed hull snapped back to level flight");
    const Vec2 port=impact.valve.position(defeated.wreck);
    require(defeated.finale>0.f && impact.valve.open() && impact.hullAge>0.f &&
            std::abs(impact.contact.x-port.x)<.01f && std::abs(impact.contact.y-port.y)<.01f,
            "A fatal valve shot broke the hull at the wrong mounting");
    defeated.setFieldWidth(defeated.fieldWidth*1.25f);
    const auto movedPort=impact.valve.position(defeated.wreck);
    require(std::abs(impact.contact.x-movedPort.x)<.01f && impact.contact.y==movedPort.y,
            "The fatal contact detached from its valve when the flight field was resized");
}

inline void checkValve(Difficulty difficulty,float width) {
    Game g=practiceTechnique(4,2,difficulty,width);
    int finalBeat=-1,opened=-1,closed=-1,bank=0;
    float fall=0.f;
    for (int frame=0;frame<60*30;++frame) {
        g.update(tick,{});
        auto& e=g.enemies.front();
        if (received(g,EventKind::ValveOpen)) {
            require(finalBeat>=0 && std::abs((frame-finalBeat)*tick-fall)<2.f*tick,
                    "The valve opened before the last crest fell");
            require(e.tideValve.open(),"Opening cue and hittable wing disagreed");
            opened=frame; bank=e.tideValve.side;
            if (difficulty==Difficulty::Normal || difficulty==Difficulty::Ultimate) checkAimedShots(g);
        }
        if (opened>=0 && closed<0 && !e.tideValve.open()) {
            closed=frame;
            require(std::abs((closed-opened)*tick-TideValve::Window)<2.f*tick,
                    "Valve window did not allow a complete counterattack");
        }
        for (const Event& event:g.events) {
            if (event.kind==EventKind::EnemyShot && event.signature==BossSignature::Spillway && event.beat==2) {
                const auto& plan=g.bossDischarge.attack.signature;
                fall=plan.path(2,plan.count(2)-1).curveTime;
                finalBeat=frame;
                require(!e.tideValve.open() && e.tideValve.side!=0,"A primed valve was already vulnerable");
            } else if (event.kind==EventKind::SignatureWarning && event.signature==BossSignature::ValveWake) {
                require(closed>=0 && e.tell.signature.side==-bank,"The open valve did not feed the finishing wake");
                return;
            }
        }
    }
    throw std::runtime_error("The fountain never vented into its closing wake");
}

inline void checkRoad() {
    Game g;
    g.setFieldWidth(480.f);
    g.startPractice(4);
    g.sectorTime=MidbossTime-tick*.5f;
    g.update(tick,{});
    for (int i=0;i<50 && g.screen==Screen::Dialogue;++i) {
        Input next; next.advance=true;
        g.update(tick,next); g.update(tick,{});
    }
    for (int i=0;i<160 && (g.bossIntro.active() || g.phaseBreak>0.f);++i) g.update(tick,{});
    for (int phase=1;phase<=midbossFor(4).phases;++phase) {
        auto& mid=g.enemies.front();
        mid.hp=1;
        g.shots.push_back({mid.pos,{}});
        g.update(tick,{});
        while(g.phaseBreak>0.f) g.update(tick,{});
    }
    require(g.midbossCleared(),"Missing road after the sluice midboss");
    g.player.invulnerable=15.f;
    int lamps=0,pulses=0;
    SignaturePlan locked{};
    for (int i=0;i<340;++i) {
        g.update(tick,{});
        for (const Event& event:g.events) {
            if (event.signature!=BossSignature::Spillway) continue;
            if (event.kind==EventKind::SignatureWarning) {
                ++lamps;
                require(g.bossPhase==0 && g.tidePrimer.signature.beats==1,"Road lamp warned a full guardian attack");
                g.setFieldWidth(700.f);
                locked=g.tidePrimer.signature;
            }
            if (event.kind==EventKind::EnemyShot) {
                ++pulses;
                require(locked.width==700.f && event.beat==0,"Single road nozzle fired without its refitted warning");
                const auto& shots=g.bullets;
                int ray=0;
                for (const auto& bullet:shots) if (bullet.signature==BossSignature::Spillway) {
                    require(bullet.trainingVolley<0,"Road fountain was attributed to a guardian drill");
                    const auto mark=locked.path(0,ray++).pointAt(tick);
                    require(std::hypot(bullet.pos.x-mark.x,bullet.pos.y-mark.y)<.025f,"Road fountain diverged from the guardian's preview");
                }
                require(ray==locked.count(0),"Unexpected extra outlet in the road demonstration");
            }
        }
    }
    require(lamps==1 && pulses==1 && g.techniqueCount()==0,"Road fountain was repeated or unlocked a boss technique");
}

inline void check() {
    checkCrossings();
    checkRailAndWingFinishers();
    for (auto difficulty:allDifficulties) checkValve(difficulty,480.f);
    checkValve(Difficulty::Ultimate,795.f);
    checkRoad();
}
} // namespace neon::hound_tide_tests
