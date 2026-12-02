#pragma once

#include "Game.hpp"
#include <stdexcept>

namespace neon::railWingEncoreTests {

inline void check() {
    constexpr float tick=1.f/60.f;
    for(int sector:{1,2}) for(auto rank:{Difficulty::Easy,Difficulty::Ultimate}) {
        const auto kind=sector==1 ? BossSignature::BlockToken : BossSignature::WakeShadow;
        for(int draw=0;draw<=3;++draw) for(int wrong=0;wrong<=(draw ? 2 : 1);++wrong) {
            Game game;
            game.setFieldWidth(480.f);
            TechniqueTake take;
            take.kind=kind; take.sector=sector; take.phase=2; take.volley=1;
            take.beats=sector==1 ? 2 : 3; take.side=1; take.power=1; take.difficulty=rank;
            take.focusX=take.playerX=.5f; take.focusY=take.playerY=550.f; take.bossY=98.f;
            take.warning=1.28f*difficultyTuning(rank).warningTime; take.routeVariant=draw;
            game.journal.push_back(take);
            Input menu,library,select;
            menu.menu.openPractice=true; library.menu.techniques=true; select.menu.techniqueRow=0;
            for(const auto input:{menu,library,select}) game.update(tick,input);
            int beatsFired=0, ticksAfterLast=0;
            bool hit=false;
            Vec2 target=game.player.pos;
            for(int frame=0;frame<500 && !hit && ticksAfterLast<55;++frame) {
                const auto& enemy=game.enemies.front();
                if(enemy.tell.signature.kind==kind)
                    target=enemy.tell.signature.refugePoint(0);
                if(enemy.sequence.kind==kind) {
                    const auto& plan=enemy.sequence;
                    const int next=enemy.nextBeat;
                    const float elapsed=enemy.sequenceAge-.25f;
                    if(elapsed>=plan.delay(next-1)) {
                        const int signalled=plan.markedOpeningBeat(next,plan.beatProgress(next,elapsed));
                        target=plan.refugePoint(signalled);
                        // Fly each of the two other possible draws on purpose.
                        // Before the draw existed, staying in the first gap was the mistake.
                        if(wrong && signalled>0)
                            target=draw ? railWingEncore::routeMark(plan,signalled,1+(draw-1+wrong)%3)
                                        : plan.refugePoint(0);
                    }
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
            if(hit!=(wrong!=0) || (!wrong && ticksAfterLast<55))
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
