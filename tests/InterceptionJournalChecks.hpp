#pragma once

#include "FlightRecord.hpp"
#include "Game.hpp"
#include <cmath>
#include <sstream>
#include <stdexcept>

namespace neon::interception_journal_tests {

inline void check() {
    constexpr float tick=1.f/60.f;
    const auto require=[](bool valid,const char* reason) {
        if (!valid) throw std::runtime_error(reason);
    };
    Game flight;
    flight.startPractice(4);
    flight.setFieldWidth(480.f);
    flight.sectorTime=MidbossTime-tick*.5f;
    flight.update(tick,{});
    Input turn;
    turn.advance=true;
    for (int i=0;i<40 && flight.screen==Screen::Dialogue;++i) {
        flight.update(tick,turn);
        flight.update(tick,{});
    }
    for (int i=0;i<240 && (flight.bossIntro.active() || flight.phaseBreak>0.f);++i)
        flight.update(tick,{});
    require(flight.midbossPhase==1 && flight.bossPhase==0,"The road did not launch the interceptor");
    auto& emitter=flight.enemies.front();
    // Read the middle bar in the real interception, from a known off-centre position.
    emitter.hp=1;
    flight.shots.push_back({emitter.pos,{}});
    flight.update(tick,{});
    while (flight.phaseBreak>0.f) flight.update(tick,{});
    flight.player.pos={128.f,503.f};
    emitter.hp=emitter.maxHp/2+1;
    flight.shots.push_back({emitter.pos,{}});
    flight.update(tick,{});
    Vec2 recordedHull{};
    for (int i=0;i<210 && flight.journal.empty();++i) {
        flight.update(tick,{});
        for (const auto& event:flight.events)
            if (event.kind==EventKind::SignatureWarning) recordedHull=emitter.pos;
    }
    require(flight.journal.size()==1 && !flight.bullets.empty(),"Midboss fire did not unlock a journal exercise");
    const auto entry=flight.journal.front();
    require(entry.midboss() && entry.valid() && entry.phase==2 && entry.kind==midbossTechnique(4,2) &&
            entry.name()==phaseTitle(4,2,true) && recordedHull.y>0.f,
            "The journal labelled an interceptor with the stage guardian's art");
    const auto liveShot=flight.bullets.front();
    require(liveShot.trainingVolley>=0 && liveShot.guardianRound,"A midboss shot lost its training origin");
    FlightRecord saved;
    saved.capture(flight,false,8,9);
    std::stringstream bytes;
    saved.write(bytes);
    Game replay;
    FlightRecord::read(bytes).restoreSelections(replay);
    replay.setFieldWidth(480.f);
    require(replay.journal==flight.journal,"A midboss exercise did not round-trip through the flight record");
    Input open,library,select;
    open.menu.openPractice=true; library.menu.techniques=true; select.menu.techniqueRow=0;
    for (const auto input:{open,library,select}) replay.update(tick,input);
    require(replay.drillIndex==0 && replay.midbossActive() && replay.midbossPhase==2 && replay.bossPhase==0 &&
            replay.enemies.front().kind==EnemyKind::Midboss && replay.enemies.front().radius==emitter.radius,
            "Practice substituted a guardian for the recorded midboss");
    bool locked=false;
    for (int i=0;i<210 && replay.bullets.empty();++i) {
        replay.update(tick,{});
        for (const auto& event:replay.events) {
            if (event.kind!=EventKind::SignatureWarning) continue;
            const auto hull=replay.enemies.front().pos;
            locked=std::hypot(hull.x-recordedHull.x,hull.y-recordedHull.y)<.01f;
        }
    }
    require(locked && !replay.bullets.empty() && replay.sectorTime==MidbossTime,
            "The midboss replay changed the original lock or advanced the road");
    const auto shot=replay.bullets.front();
    require(shot.signature==entry.kind && std::hypot(shot.pos.x-liveShot.pos.x,shot.pos.y-liveShot.pos.y)<.01f,
            "The midboss replay opened on a different trajectory");
}

} // namespace neon::interception_journal_tests
