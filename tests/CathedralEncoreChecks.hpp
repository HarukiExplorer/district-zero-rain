#pragma once

#include "Game.hpp"
#include <cmath>
#include <stdexcept>

namespace neon::cathedralEncoreTests {

inline void checkShoulderTransfer() {
    Game game;
    game.setFieldWidth(240.f);
    game.startPractice(5);
    game.difficulty=Difficulty::Ultimate;
    game.bossPhase=4;
    game.player.pos={197.f,98.f};
    game.player.invulnerable=0.f;
    auto& boss=game.enemies.emplace_back();
    boss.kind=EnemyKind::Boss; boss.pos=boss.origin={120.f,98.f}; boss.radius=41.f;
    boss.maxHp=bossFor(5).phaseHp(4); boss.hp=boss.maxHp/2;
    boss.techniqueActive=true; boss.volley=1; boss.shotTimer=1.7f;
    Vec2 target=game.player.pos;
    int warned=0, fired=0;
    constexpr float tick=1.f/60.f;
    for(int frame=0;frame<420 && fired<3;++frame) {
        if(boss.tell.pattern==AttackPattern::Signature && ++warned>=15)
            target=boss.tell.signature.refugePoint(0);
        if(boss.sequence.kind==BossSignature::CarbonCopy) {
            const auto& s=boss.sequence;
            target=s.refugePoint(s.markedOpeningBeat(boss.nextBeat,s.beatProgress(boss.nextBeat,boss.sequenceAge)));
        }
        if(boss.counter.temporary && boss.counter.age>=15.f*tick) target=boss.counter.exit;
        Input in; in.focus=true;
        in.moveX=(target.x-game.player.pos.x)/(PlayerFocusSpeed*tick);
        in.moveY=(target.y-game.player.pos.y)/(PlayerFocusSpeed*tick);
        game.update(tick,in);
        for(const auto& e:game.events) {
            if(e.kind==EventKind::EnemyShot && e.signature==BossSignature::CarbonCopy) ++fired;
            if(e.kind==EventKind::CriticalContact || e.kind==EventKind::PlayerHit)
                throw std::runtime_error("The narrow carbon sheet steered the pilot through Haruna's hull");
        }
    }
    if(fired!=3) throw std::runtime_error("The carbon plate lost an impression");
}

inline void checkDraws(SignaturePlan p) {
    const auto fold=cathedralEncore::crease(p);
    const float pitch=cathedralEncore::pitch(p)*cathedralEncore::firstSide(p);
    // Physical columns at the receiving line, relative to the lock's handedness.
    constexpr int openings[][3]{{1,-1,0},{1,0,-1},{0,-1,1}};
    for(int draw=1;draw<=3;++draw) {
        p.routeVariant=draw;
        for(int beat=0;beat<3;++beat) {
            const auto gap=p.refugePoint(beat);
            const int blank=openings[draw-1][beat];
            if(std::abs(gap.x-(fold.x+pitch*blank))>.005f || gap.y!=fold.y)
                throw std::runtime_error("The paper feed revealed a different opening to its guide");
            bool printed[3]{};
            for(int ray=0;ray<p.count(beat);++ray) {
                const auto pen=p.path(beat,ray);
                const float crossing=(fold.y-pen.origin.y)/pen.velocity.y;
                const float x=pen.pointAt(crossing).x;
                for(int column=-1;column<=1;++column)
                    printed[column+1]|=std::abs(x-(fold.x+column*pitch))<7.f;
                if(crossing<0.f || crossing+8.f/std::abs(pen.velocity.y)>SignaturePlan::OpeningReleaseHold ||
                   std::abs(x-gap.x)<17.f)
                    throw std::runtime_error("Drawn type crossed the marked opening or lingered past its cue");
            }
            for(int column=-1;column<=1;++column)
                if(printed[column+1]!=(column!=blank))
                    throw std::runtime_error("The drawn plates did not punish both incorrect columns");
        }
    }
}

inline void check() {
    checkShoulderTransfer();
    for(auto rank:allDifficulties) for(float width:{240.f,480.f,1138.f}) {
        for(float startX:{11.f,width*.5f,width-11.f}) for(float y:{18.f,180.f,552.f}) {
            SignaturePlan p{};
            p.kind=BossSignature::CarbonCopy; p.phase=4; p.beats=3; p.side=-1;
            p.width=width; p.height=FieldHeight; p.focus={startX,y}; p.difficulty=rank;
            checkDraws(p);
            const auto fold=cathedralEncore::crease(p), first=p.refugePoint(0), second=p.refugePoint(1);
            if(std::abs((first.x+second.x)*.5f-fold.x)>.005f ||
               std::abs(first.x-second.x)<55.f || p.refugePoint(2).x!=fold.x)
                throw std::runtime_error("The reflected carbon opening moved off its physical crease");
            for(int i=0;i<p.count(0);++i) for(float t:{0.f,.031f,.12f,.24f}) {
                const auto a=p.path(0,i).pointAt(t), b=p.path(1,i).pointAt(t);
                if(std::abs(a.x+b.x-2.f*fold.x)>.015f || std::abs(a.y-b.y)>.002f)
                    throw std::runtime_error("The second plate did not mirror the first impression");
            }
            for(int beat=0;beat<p.beats;++beat) {
                const auto gap=p.refugePoint(beat);
                const Vec2 wrongA=beat==0 ? p.focus : first;
                const Vec2 wrongB=beat==2 ? second : wrongA;
                bool stampsA=false, stampsB=false;
                for(int i=0;i<p.count(beat);++i) {
                    const auto pen=p.path(beat,i);
                    const float passage=(gap.y-pen.origin.y)/pen.velocity.y;
                    const auto ink=pen.pointAt(passage);
                    if(passage<=0.f || passage+8.f/std::abs(pen.velocity.y)>SignaturePlan::OpeningReleaseHold ||
                       std::abs(ink.x-gap.x)<17.f)
                        throw std::runtime_error("The carbon mark changed before the moving ink cleared its gap");
                    for(auto entry:{std::pair{wrongA,&stampsA},std::pair{wrongB,&stampsB}}) {
                        const float contact=(entry.first.y-pen.origin.y)/pen.velocity.y;
                        if(contact>=0.f && std::abs(pen.pointAt(contact).x-entry.first.x)<6.f) *entry.second=true;
                    }
                }
                if(!stampsA || !stampsB) throw std::runtime_error("A marked carbon plate failed to stamp its old opening");
            }
        }
    }
}

} // namespace neon::cathedralEncoreTests
