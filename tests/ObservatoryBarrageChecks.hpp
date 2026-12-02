#pragma once

#include "Game.hpp"
#include <set>
#include <stdexcept>

namespace neon::observatoryTests {

// Fly through two casts without cancelling a bullet, moving only when the
// visible bracket changes and allowing fifteen frames to read each new cue.
inline bool fly(bool mid,int bar,Vec2 start,bool follow) {
    constexpr float dt=1.f/60.f;
    Game game;
    game.startPractice(1);
    game.setFieldWidth(480.f);
    game.extra=true;
    game.sector=ExtraSector;
    game.difficulty=Difficulty::Ultimate;
    game.bossPhase=mid ? 1 : bar; // Hold the road schedule for this isolated encounter.
    game.midbossPhase=mid ? bar : 0;
    game.player.pos=start;
    game.player.invulnerable=0.f;
    auto& enemy=game.enemies.emplace_back();
    enemy.kind=mid ? EnemyKind::Midboss : EnemyKind::Boss;
    enemy.pos=enemy.origin={240.f,98.f};
    enemy.radius=mid ? 28.f : 41.f;
    enemy.maxHp=(mid ? midbossFor(ExtraSector) : bossFor(ExtraSector)).phaseHp(bar);
    enemy.hp=enemy.maxHp/2;
    enemy.techniqueActive=true;
    enemy.shotTimer=1.3f;
    const auto kind=encounterTechnique(ExtraSector,bar,0,mid);
    int warnings=0,releases=0,locksInCast=0,since=0,previous=-1;
    Vec2 target=start;
    for(int frame=0;frame<1400;++frame) {
        const auto& plan=enemy.tell.pattern==AttackPattern::Signature ? enemy.tell.signature : enemy.sequence;
        if(plan.kind==kind && follow) {
            const int step=enemy.tell.pattern==AttackPattern::Signature ? 0 :
                plan.markedOpeningBeat(enemy.nextBeat,plan.beatProgress(enemy.nextBeat,enemy.sequenceAge));
            if(step!=previous) { since=frame; previous=step; }
            if(frame-since>=15) target=plan.refugePoint(step);
        } else previous=-1;
        Input input;
        input.focus=true;
        input.moveX=(target.x-game.player.pos.x)/(dt*PlayerFocusSpeed);
        input.moveY=(target.y-game.player.pos.y)/(dt*PlayerFocusSpeed);
        const float previousAge=enemy.sequenceAge;
        game.update(dt,input);
        for(const auto& event:game.events) {
            if(event.kind==EventKind::PlayerHit || event.kind==EventKind::CriticalContact) return false;
            if(event.kind==EventKind::EnemyShot && event.signature==kind) ++releases;
            if(event.kind==EventKind::ObservatoryLock) {
                const auto& score=enemy.sequence;
                ++locksInCast;
                if(event.signature!=kind || event.value!=ExtraSector || event.impactTarget!=enemy.kind ||
                    event.bossPhase!=bar || event.beat!=locksInCast || event.beat!=enemy.nextBeat ||
                    score.markedOpeningBeat(event.beat,score.beatProgress(event.beat,enemy.sequenceAge))!=event.beat ||
                    score.markedOpeningBeat(event.beat,score.beatProgress(event.beat,previousAge))!=event.beat-1)
                    throw std::runtime_error("An instrument lock was out of step with its visible mark");
            }
            if(event.kind==EventKind::SignatureWarning) {
                if(event.signature!=kind) throw std::runtime_error("An Extra bar announced another instrument");
                if(warnings>0 && locksInCast!=enemy.tell.signature.authoredBeats()-1)
                    throw std::runtime_error("An observatory cast skipped an instrument lock");
                locksInCast=0;
                if(++warnings==3) return releases==2*enemy.tell.signature.authoredBeats();
            }
        }
    }
    throw std::runtime_error("The observatory stopped firing");
}

inline void check() {
    std::set<std::string_view> titles;
    for(bool mid:{true,false}) for(int phase=1;phase<=(mid?5:10);++phase) {
        const auto kind=encounterTechnique(ExtraSector,phase,0,mid);
        const auto title=phaseTitle(ExtraSector,phase,mid);
        if(!isObservatoryArt(kind) || mid!=isMidbossSignature(kind) || title.empty() || !titles.insert(title).second)
            throw std::runtime_error("A chart is missing its own bar and technique name");
        if(!fly(mid,phase,{240.f,550.f},true) || !fly(mid,phase,{45.f,70.f},true))
            throw std::runtime_error("An observatory sequence blocked its own warning");
        if(fly(mid,phase,{240.f,550.f},false))
            throw std::runtime_error("Ignoring two sets of observatory warnings left the original position safe");
    }
}
} // namespace neon::observatoryTests
