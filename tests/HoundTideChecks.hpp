#pragma once

#include "Game.hpp"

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
inline Game practiceBoss(int sector,Difficulty difficulty,float width) {
    Game g;
    g.setFieldWidth(width);
    g.difficulty=difficulty;
    Input menu,district,start;
    menu.menu.openPractice=true;
    district.menu.practiceFromBoss=true;
    district.menu.practiceStage=sector;
    start.start=true;
    for (const auto& input:{menu,district,start,Input{},start}) g.update(tick,input);
    g.player.invulnerable=80.f;
    return g;
}

inline void checkCrossings() {
    for (auto difficulty:allDifficulties) {
        Game g=practiceBoss(1,difficulty,480.f);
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
    require(interrupted.bossPhase==2 && !e.tideValve.open() && e.tideValve.side==0 &&
            interrupted.bullets.empty(),"A broken bar left a live pressure valve");
}

inline void checkValve(Difficulty difficulty,float width) {
    Game g=practiceBoss(4,difficulty,width);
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
            } else if (event.kind==EventKind::SignatureWarning && event.signature==BossSignature::Maelstrom) {
                require(closed>=0 && e.tell.signature.side==-bank,"The vent failed to feed the announced vortex");
                return;
            }
        }
    }
    throw std::runtime_error("The fountain never vented into the following vortex");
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
    auto& mid=g.enemies.front();
    mid.hp=1;
    g.shots.push_back({mid.pos,{}});
    g.update(tick,{});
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
    for (auto difficulty:allDifficulties) checkValve(difficulty,480.f);
    checkValve(Difficulty::Ultimate,795.f);
    checkRoad();
}
} // namespace neon::hound_tide_tests
