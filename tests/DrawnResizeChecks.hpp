#pragma once

#include "FlightLayout.hpp"
#include <stdexcept>

namespace neon::drawnResizeTests {

inline void check() {
    constexpr float dt=1.f/60.f;
    for(bool cancel:{false,true}) {
        Game game(241);
        game.setFieldWidth(240.f);
        game.startPractice(3);
        game.bossPhase=2;
        game.player.invulnerable=0.f;
        game.player.pos={26.4f,550.f};
        auto& boss=game.enemies.emplace_back();
        boss.kind=EnemyKind::Boss; boss.pos=boss.origin={120.f,98.f};
        boss.radius=41.f; boss.maxHp=bossFor(3).phaseHp(2); boss.hp=boss.maxHp/2;
        boss.techniqueActive=true; boss.volley=1; boss.shotTimer=1.3f;
        auto target=game.player.pos;
        int releases=0;
        bool firstWarning=false, resized=false;
        for(int frame=0;frame<450;++frame) {
            if(boss.tell.pattern==AttackPattern::Signature && isEncore(boss.tell.signature.kind)) {
                if(!firstWarning) {
                    // Shrink during the first cue, then cancel before the first shot.
                    game.setFieldWidth(200.f);
                    if(game.fieldWidth!=240.f) throw std::runtime_error("A first cue moved while the pilot was reading it");
                    game.setFieldWidth(240.f);
                    firstWarning=true;
                }
                target=boss.tell.signature.refugePoint(0);
            }
            if(isEncore(boss.sequence.kind)) {
                if(!resized) {
                    Input pause; pause.pause=true;
                    game.update(dt,pause);
                    game.setFieldWidth(480.f);
                    game.update(dt,{});
                    game.setFieldWidth(795.f);
                    if(cancel) game.setFieldWidth(240.f);
                    if(game.fieldWidth!=240.f || game.screen!=Screen::Paused)
                        throw std::runtime_error("A paused resize moved a live relay's receiver");
                    // Returning to stage practice abandons the old warning immediately.
                    auto retry=game;
                    retry.startPractice(3);
                    if(retry.fieldWidth!=(cancel?240.f:795.f))
                        throw std::runtime_error("A retry kept the previous viewport");
                    game.update(dt,pause);
                    resized=true;
                }
                const auto& p=boss.sequence;
                target=p.refugePoint(p.markedOpeningBeat(boss.nextBeat,p.beatProgress(boss.nextBeat,boss.sequenceAge)));
            }
            Input input;
            input.focus=true;
            input.moveX=(target.x-game.player.pos.x)/(PlayerFocusSpeed*dt);
            input.moveY=(target.y-game.player.pos.y)/(PlayerFocusSpeed*dt);
            game.update(dt,input);
            for(const auto& event:game.events) {
                if(event.kind==EventKind::CriticalContact || event.kind==EventKind::PlayerHit)
                    throw std::runtime_error("A resized relay struck a pilot following its marked route");
                if(event.kind==EventKind::EnemyShot && event.signature==BossSignature::RelayMute) {
                    ++releases;
                    if(game.fieldWidth!=240.f) throw std::runtime_error("A resize split the beats of a single draw");
                }
            }
            if(releases==2 && boss.tell.pattern==AttackPattern::Signature) break;
        }
        if(!firstWarning || !resized || releases!=2 || game.fieldWidth!=(cancel?240.f:795.f))
            throw std::runtime_error("The latest resize did not settle after the final pulse");
    }
    for(auto original:{flightLayout(320,900),flightLayout(1440,900)}) for(float logical:{240.f,795.f}) {
        auto view=original;
        view.fitField(logical);
        if(std::abs(view.worldWidth()-logical)>.01f || view.field.width>original.field.width+.01f ||
           view.field.height>original.field.height+.01f ||
           std::abs(view.field.x+.5f*view.field.width-original.field.x-.5f*original.field.width)>.01f ||
           std::abs(view.field.y+.5f*view.field.height-original.field.y-.5f*original.field.height)>.01f)
            throw std::runtime_error("A window resize clipped or stretched the held playing field");
    }
}
} // namespace neon::drawnResizeTests
