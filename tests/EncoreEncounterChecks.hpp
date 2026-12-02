#pragma once

#include "FlightRecord.hpp"
#include <sstream>
#include <stdexcept>

namespace neon::encoreEncounterTests {

inline int flyDraw(Game& game,bool blockApproach) {
    constexpr float tick=1.f/60.f;
    game.startPractice(1);
    game.setFieldWidth(480.f);
    game.bossPhase=2;
    game.player.pos={240.f,515.f};
    game.player.invulnerable=30.f;
    auto& boss=game.enemies.emplace_back();
    boss.kind=EnemyKind::Boss;
    boss.pos=boss.origin={240.f,98.f};
    boss.maxHp=bossFor(1).phaseHp(2);
    boss.hp=boss.maxHp/2;
    boss.techniqueActive=true;
    boss.shotTimer=.8f;
    boss.volley=1;
    if(blockApproach) {
        EnemyBullet tail;
        tail.pos={250.f,515.f};
        tail.fieldRound=true;
        game.bullets.push_back(tail);
    }
    int warned=0;
    for(int frame=0;frame<400;++frame) {
        if(blockApproach && frame==30) game.bullets.clear();
        game.update(tick,{});
        for(const auto& e:game.events) {
            if(e.kind==EventKind::SignatureWarning) {
                if(blockApproach && frame<30) throw std::runtime_error("Announced a route across a live curtain");
                warned=game.enemies.front().tell.signature.routeVariant;
            }
            if(e.kind!=EventKind::EnemyShot || e.signature!=BossSignature::BlockToken) continue;
            const auto& plan=game.bossDischarge.attack.signature;
            if(warned<1 || warned>3 || plan.routeVariant!=warned)
                throw std::runtime_error("A live cast rerolled between its warning and release");
            if(e.beat==plan.beats-1) return warned;
        }
    }
    throw std::runtime_error("A drawn route never finished");
}

inline void checkDraws() {
    Game normal(1987), delayed(1987), other(99181);
    int seen=0, previous=0;
    bool different=false;
    for(int attempt=0;attempt<9;++attempt) {
        const int route=flyDraw(normal,false);
        if(flyDraw(delayed,true)!=route) throw std::runtime_error("A deferred warning consumed extra draws");
        if(flyDraw(other,false)!=route) different=true;
        if(route==previous) throw std::runtime_error("Back-to-back identical routes across retries");
        previous=route;
        seen|=1<<route;
        if(attempt%3==2) {
            if(seen!=14) throw std::runtime_error("A route was missing from a complete draw of three");
            seen=0;
        }
    }
    if(!different || normal.journal.size()!=1 || delayed.journal.size()!=1)
        throw std::runtime_error("Random starts failed or a single technique gained extra practice entries");
    FlightRecord record;
    record.journal=normal.journal;
    std::stringstream file;
    record.write(file);
    if(FlightRecord::read(file).journal!=record.journal) throw std::runtime_error("Technique lost during save/load");

    // A development save stored three entries. They now open a single drill
    // that draws a fresh warning on each retry, including the immediate retry.
    std::stringstream old;
    old<<"0 0 10 10 0\ndifficulties-v1 1 0 0 0 0 0\ntechniques-v6 3\n";
    for(int variant=1;variant<=3;++variant)
        old<<int(BossSignature::BlockToken)<<" 1 0 1 2 2 1 1 2 0.50 515 0.50 515 98 0 1.28 0 1 1 1 "<<variant<<'\n';
    Game drill(1357);
    FlightRecord::read(old).restoreSelections(drill);
    Input open,library,select;
    open.menu.openPractice=true; library.menu.techniques=true; select.menu.techniqueRow=0;
    constexpr float tick=1.f/60.f;
    for(auto input:{open,library,select}) drill.update(tick,input);
    seen=0;
    for(int attempt=0;attempt<3;++attempt) {
        for(int frame=0;frame<180 && drill.bossDischarge.attack.pattern==AttackPattern::None;++frame) drill.update(tick,{});
        const auto& plan=drill.bossDischarge.attack.signature;
        if(plan.kind!=BossSignature::BlockToken || plan.routeVariant<1 || plan.routeVariant>3 || drill.techniqueCount()!=1)
            throw std::runtime_error("Training offered a saved route instead of drawing within one technique");
        seen|=1<<plan.routeVariant;
        drill.update(tick,library);
    }
    if(seen!=14) throw std::runtime_error("The technique drill repeated a fixed route");
}

inline void checkResizedWarning(const TechniqueTake& take) {
    Game game;
    game.setFieldWidth(480.f);
    auto& tell=game.enemies.emplace_back().tell;
    tell.pattern=AttackPattern::Signature;
    tell.signature=take.plan(game.fieldWidth,FieldHeight);
    tell.signature.difficulty=Difficulty::Hard;
    tell.curtain=tell.signature.fieldCurtain(take.sector,0);
    for(float width:{795.f,240.f}) {
        game.setFieldWidth(width);
        const auto released=tell.signature.fieldCurtain(take.sector,0);
        if(tell.curtain.count()!=released.count() || tell.curtain.safeLeft!=released.safeLeft ||
           tell.curtain.safeRight!=released.safeRight)
            throw std::runtime_error("Resizing a signature warning changed its firing grid without updating the guide");
        for(int i=0;i<released.count();++i) {
            const auto shown=tell.curtain.path(i).pointAt(.5f), fired=released.path(i).pointAt(.5f);
            if(std::hypot(shown.x-fired.x,shown.y-fired.y)>.01f)
                throw std::runtime_error("A resized curtain fires outside its warning");
        }
    }
}

inline void check() {
    checkDraws();
    constexpr float tick=1.f/60.f;
    constexpr std::array bars{2,2,2,3,4};
    constexpr std::array replies{BossSignature::BlockToken,BossSignature::WakeShadow,BossSignature::RelayMute,
                                 BossSignature::FloodLock,BossSignature::CarbonCopy};
    for(int sector=1;sector<=FinalSector;++sector) {
        const int phase=bars[sector-1];
        const auto reply=replies[sector-1], opening=guardianTechnique(sector,phase,0);
        Game game;
        game.setFieldWidth(480.f);
        game.startPractice(sector);
        game.bossPhase=phase;
        auto& enemy=game.enemies.emplace_back();
        enemy.kind=EnemyKind::Boss;
        enemy.maxHp=bossFor(sector).phaseHp(phase);
        enemy.hp=enemy.maxHp/2+1;
        enemy.radius=41.f;
        enemy.pos=enemy.origin={240.f,98.f};
        game.shots.push_back({enemy.pos,{}});
        game.player.invulnerable=60.f;
        int casts=0, releases=0;
        for(int i=0;i<60*60 && casts<3;++i) {
            game.update(tick,{});
            for(const auto& e:game.events) {
                if(e.kind==EventKind::SignatureWarning) {
                    if(e.signature!=(casts==1 ? reply : opening))
                        throw std::runtime_error("A district telegraphed the wrong reply");
                    ++casts;
                }
                if(e.kind==EventKind::EnemyShot && e.signature==reply) {
                    if(casts!=2 || e.beat!=releases++)
                        throw std::runtime_error("A reply fired before its cue or skipped a beat");
                }
            }
        }
        if(casts!=3 || game.journal.size()!=2 || game.journal[0].kind!=opening || game.journal[1].kind!=reply ||
           game.journal[1].beats!=releases || game.journal[1].midboss() ||
           game.journal[1].name()!=techniqueName(reply,releases))
            throw std::runtime_error("A new boss movement failed to return to its opener or enter practice");
        checkResizedWarning(game.journal[1]);

        // Before these replies existed the odd-numbered salvo also played the opener.
        FlightRecord record;
        auto previous=game.journal.front();
        previous.volley=1;
        record.journal={previous,game.journal[1]};
        std::stringstream file;
        record.write(file);
        auto restored=FlightRecord::read(file);
        if(restored.journal!=record.journal) throw std::runtime_error("An old or new odd-volley recording was lost");
        for(const auto& take:restored.journal) {
            Game drill;
            drill.journal.push_back(take);
            Input menu,library,select;
            menu.menu.openPractice=true; library.menu.techniques=true; select.menu.techniqueRow=0;
            for(auto input:{menu,library,select}) drill.update(tick,input);
            // Inspect the recorded score all the way through its opening
            // discharge, even if the new crossing bank catches this observer.
            drill.player.invulnerable=take.warning+1.f;
            for(int i=0;i<180 && drill.bossDischarge.attack.pattern==AttackPattern::None;++i) drill.update(tick,{});
            if(drill.drillIndex!=0 || drill.bossDischarge.attack.signature.kind!=take.kind)
                throw std::runtime_error("Practice substituted a different attack for a saved warning");
        }
    }
}
} // namespace neon::encoreEncounterTests
