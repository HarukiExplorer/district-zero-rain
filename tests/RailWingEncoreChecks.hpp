#pragma once

#include "Game.hpp"
#include <stdexcept>

namespace neon::railWingEncoreTests {

inline void check() {
    constexpr float tick=1.f/60.f;
    for(int sector:{1,2}) for(auto rank:{Difficulty::Easy,Difficulty::Ultimate}) {
        const auto kind=sector==1 ? BossSignature::BlockToken : BossSignature::WakeShadow;
        for(bool ignoreHandoff:{false,true}) {
            Game game;
            game.setFieldWidth(480.f);
            game.difficulty=rank;
            game.startPractice(sector);
            game.bossPhase=2;
            game.player.pos={240.f,550.f};
            game.player.invulnerable=0.f;
            auto& boss=game.enemies.emplace_back();
            boss.kind=EnemyKind::Boss;
            boss.pos=boss.origin={240.f,98.f};
            boss.radius=41.f;
            boss.maxHp=bossFor(sector).phaseHp(2);
            boss.hp=boss.maxHp/2;
            boss.techniqueActive=true;
            boss.shotTimer=1.6f;
            boss.volley=1;
            int beatsFired=0, ticksAfterLast=0;
            bool hit=false;
            Vec2 target=game.player.pos;
            for(int frame=0;frame<500 && !hit && ticksAfterLast<55;++frame) {
                const auto& enemy=game.enemies.front();
                if(enemy.tell.signature.kind==kind)
                    target=enemy.tell.signature.refugePoint(0);
                if(enemy.sequence.kind==kind && !ignoreHandoff) {
                    const auto& plan=enemy.sequence;
                    const int next=enemy.nextBeat;
                    const float elapsed=enemy.sequenceAge-.25f;
                    if(elapsed>=plan.delay(next-1))
                        target=plan.refugePoint(plan.markedOpeningBeat(next,plan.beatProgress(next,elapsed)));
                }
                Input in;
                in.focus=true;
                in.moveX=(target.x-game.player.pos.x)/(tick*PlayerFocusSpeed);
                in.moveY=(target.y-game.player.pos.y)/(tick*PlayerFocusSpeed);
                game.update(tick,in);
                for(const auto& event:game.events) {
                    if(event.kind==EventKind::EnemyShot && event.signature==kind) ++beatsFired;
                    if(event.kind==EventKind::CriticalContact || event.kind==EventKind::PlayerHit) hit=true;
                }
                if(beatsFired==(sector==1 ? 2 : 3)) ++ticksAfterLast;
            }
            if(hit!=ignoreHandoff || (!ignoreHandoff && ticksAfterLast<55))
                throw std::runtime_error("The exchange or feather wake did not reward following the marked handoff");
        }
    }
    SignaturePlan roof;
    roof.kind=BossSignature::GateLatch;
    roof.width=480.f; roof.height=FieldHeight; roof.focus={240.f,18.f};
    const Vec2 first=roof.refugePoint(0);
    roof.focus=first;
    const Vec2 next=roof.refugePoint(0);
    if(first.y>50.f || next.y>50.f || std::abs(first.y-next.y)<28.f)
        throw std::runtime_error("The returning barriers led the next token exchange through the guardian hull");
}
} // namespace neon::railWingEncoreTests
