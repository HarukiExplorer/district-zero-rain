#pragma once
#include "ReentryChecks.hpp"

#include "FlightLayout.hpp"
#include <array>
#include <stdexcept>
#include <utility>

namespace neon::drawnResizeTests {

inline void checkWindowSizes() {
    static_assert(FieldWidth == 480.f && FieldHeight == 640.f);
    Game reference(241);
    reference.startPractice(1);
    if(reference.fieldWidth!=FieldWidth || reference.player.pos.x!=FieldWidth*.5f)
        throw std::runtime_error("The ship did not start in the centre of the standard playing field");
    reference.bossPhase=2;
    reference.player.invulnerable=20.f;
    auto& boss=reference.enemies.emplace_back();
    boss.kind=EnemyKind::Boss;
    boss.pos=boss.origin={FieldWidth*.5f,98.f};
    boss.maxHp=bossFor(1).phaseHp(2);
    boss.hp=boss.maxHp/2; boss.volley=1; boss.techniqueActive=true; boss.shotTimer=.8f;
    Game resized=reference;
    const std::array sizes{std::pair{921,720},std::pair{922,720},std::pair{1024,768},
                           std::pair{540,960},std::pair{3440,1440},std::pair{1280,720}};
    const auto near=[](Vec2 a,Vec2 b){return std::abs(a.x-b.x)<.01f && std::abs(a.y-b.y)<.01f;};
    bool sawWarning=false,sawBullet=false;
    for(int frame=0;frame<270;++frame) {
        const auto [w,h]=sizes[(frame/11)%sizes.size()];
        const auto view=flightLayout(w,h);
        // Also exercise callers which still derive their simulation width from the visible rectangle.
        resized.setFieldWidth(view.worldWidth());
        Input input;
        input.moveX=frame%120<60 ? 1.f : -1.f;
        input.focus=frame%90<45;
        reference.update(1.f/60.f,input);
        resized.update(1.f/60.f,input);
        if(!near(reference.player.pos,resized.player.pos) || reference.bullets.size()!=resized.bullets.size())
            throw std::runtime_error("Resizing changed ship movement or the volley released for identical input");
        const auto& planned=reference.enemies.front().tell;
        const auto& other=resized.enemies.front().tell;
        if(planned.pattern!=other.pattern)
            throw std::runtime_error("The window aspect changed when a warning appeared");
        if(planned.pattern==AttackPattern::Signature) {
            sawWarning=true;
            if(planned.signature.routeVariant!=other.signature.routeVariant ||
               !near(planned.signature.refugePoint(0),other.signature.refugePoint(0)))
                throw std::runtime_error("A window resize moved the marked safe passage");
        }
        for(std::size_t i=0;i<reference.bullets.size();++i) {
            sawBullet=true;
            if(!near(reference.bullets[i].pos,resized.bullets[i].pos))
                throw std::runtime_error("The window aspect changed a live projectile path");
        }
    }
    if(!sawWarning || !sawBullet) throw std::runtime_error("No drawn warning and release were exercised");
}

inline void check() {
    checkWindowSizes();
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
                    reentry_tests::finishCountdown(game);
                    resized=true;
                }
                const auto& p=boss.sequence;
                target=p.refugePoint(p.markedOpeningBeat(boss.nextBeat,p.beatProgress(boss.nextBeat,boss.sequenceAge)));
            }
            if(boss.counter.active() && boss.counter.age>=15.f*dt &&
               (boss.counter.temporary || boss.partingScore.kind!=BossSignature::None))
                target=boss.counter.exit;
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
}
} // namespace neon::drawnResizeTests
