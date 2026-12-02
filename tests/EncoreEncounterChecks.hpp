#pragma once

#include "FlightRecord.hpp"
#include <sstream>
#include <stdexcept>

namespace neon::encoreEncounterTests {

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
            for(int i=0;i<180 && drill.bossDischarge.attack.pattern==AttackPattern::None;++i) drill.update(tick,{});
            if(drill.drillIndex!=0 || drill.bossDischarge.attack.signature.kind!=take.kind)
                throw std::runtime_error("Practice substituted a different attack for a saved warning");
        }
    }
}
} // namespace neon::encoreEncounterTests
