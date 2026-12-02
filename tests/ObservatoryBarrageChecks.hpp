#pragma once

#include "Game.hpp"
#include <set>
#include <stdexcept>

namespace neon::observatoryTests {

inline void checkOptics() {
    using enum BossSignature;
    SignaturePlan plan;
    plan.width=480.f; plan.height=640.f; plan.phase=5; plan.focus={217.f,523.f};
    const auto paths=[&](BossSignature kind) {
        plan.kind=kind; plan.beats=plan.authoredBeats();
        return observatory::bankSize(plan);
    };
    for(bool mid:{true,false}) for(int phase=1;phase<=(mid?5:10);++phase) {
        paths(encounterTechnique(ExtraSector,phase,0,mid));
        if(plan.fieldCurtain(ExtraSector,0).count()!=0)
            throw std::runtime_error("A common curtain masked an optical signature");
        for(int hand:{-1,1}) {
            plan.side=hand;
            for(int beat=0;beat<plan.beats;++beat) {
                const auto gap=plan.refugePoint(beat);
                for(int i=0;i<plan.count(beat);++i) {
                    const auto round=plan.path(beat,i);
                    for(int frame=0;frame<60;++frame) {
                        const auto v=round.pointAt(frame/60.f);
                        if(std::hypot(v.x-gap.x,v.y-gap.y)<11.f)
                            throw std::runtime_error("An optical bank crossed its advertised refuge");
                    }
                }
            }
        }
    }
    for(auto kind:{Catalogue,Saros}) {
        paths(kind); plan.side=1;
        const auto first=plan.refugePoint(0),second=plan.refugePoint(1),third=plan.refugePoint(2);
        if(plan.beats!=3 || std::hypot(first.x-second.x,first.y-second.y)<24.f ||
           std::hypot(first.x-third.x,first.y-third.y)<24.f)
            throw std::runtime_error("The three missing observations collapsed to one refuge");
        plan.side=-1;
        if(plan.refugePoint(0).x!=third.x || plan.refugePoint(0).y!=third.y ||
           plan.refugePoint(2).x!=first.x || plan.refugePoint(2).y!=first.y)
            throw std::runtime_error("The returning order changed without its optical chart");
        std::set<std::array<int,3>> orders;
        for(int draw=1;draw<=3;++draw) {
            plan.routeVariant=draw;
            const std::array sequence{observatory::exposure(plan,0),observatory::exposure(plan,1),
                                      observatory::exposure(plan,2)};
            auto sorted=sequence;
            std::sort(sorted.begin(),sorted.end());
            if(sorted!=std::array{0,1,2} || !orders.insert(sequence).second)
                throw std::runtime_error("Two drawn charts had the same route or a missing observation");
        }
        plan.routeVariant=0;
    }
    for(auto [kind,expected]:{std::pair{BinaryStar,2},std::pair{Syzygy,3},std::pair{FirstLight,10}}) {
        const int n=paths(kind);
        std::set<std::pair<float,float>> sources;
        for(int i=0;i<4*n;++i) {
            const auto at=plan.path(0,i).origin;
            sources.emplace(at.x,at.y);
        }
        if(static_cast<int>(sources.size())!=expected)
            throw std::runtime_error("The binary, conjunction or mirror row lost an emitter");
    }
    paths(SplitPrism);
    const auto inner=plan.path(0,0),outer=plan.path(0,observatory::bankSize(plan)-1);
    if(inner.origin.x!=outer.origin.x || inner.origin.y!=outer.origin.y ||
       std::hypot(inner.pointAt(.30f).x-outer.pointAt(.30f).x,inner.pointAt(.30f).y-outer.pointAt(.30f).y)<90.f)
        throw std::runtime_error("The prism failed to split one incident ray into a spectrum");
    paths(Libration);
    const auto arm=plan.path(0,0);
    const auto a=arm.velocityAt(0.f),b=arm.velocityAt(.30f);
    if(a.x*b.x+a.y*b.y>=0.f) throw std::runtime_error("The librating arm never reversed");

    paths(Occultation);
    for(int hand:{-1,1}) {
        plan.side=hand;
        const Vec2 lens=observatory::eclipseCentre(plan);
        for(int beat=0;beat<3;++beat) {
            const bool enter=observatory::eclipseInside(plan,beat);
            if(enter==observatory::eclipseInside(plan,beat+1)) throw std::runtime_error("The aperture did not flip");
            // A wrong stay in the previously safe zone must be hit by the
            // exposure itself, even when there are no other enemies or shots.
            for(int spoke=0;spoke<24;++spoke) {
                const auto axis=observatory::unit(spoke*scoreGeometry::tau/24.f);
                const auto stale=observatory::offset(lens,axis,enter?53.f:2.f);
                bool hit=false;
                for(int i=0;i<plan.count(beat);++i) {
                    const auto round=plan.path(beat,i);
                    if(!round.extinguishAtBend) throw std::runtime_error("A lunar pulse leaked past its rim");
                    for(int f=0;f<=20;++f) {
                        const auto at=round.pointAt(f/60.f);
                        const float r=std::hypot(at.x-lens.x,at.y-lens.y);
                        if(enter ? r<17.9f : r>34.1f) throw std::runtime_error("An aperture entered the safe region");
                        if(std::hypot(at.x-stale.x,at.y-stale.y)<6.f) hit=true;
                    }
                }
                if(!hit) throw std::runtime_error("Holding the previous side of the shutter was free");
            }
        }
    }
    // The screen is sampled at whole ticks. Walking into a pulse AFTER its
    // shutter closed in that same tick must not count as a hit.
    for(bool stillLit:{false,true}) {
        constexpr float tick=1.f/60.f;
        Game game;
        game.startPractice(1);
        game.player.pos={120,470}; game.player.invulnerable=0.f;
        auto& pulse=game.bullets.emplace_back();
        pulse.pos={130,470}; pulse.radius=3.f; pulse.signature=Occultation;
        pulse.curveTime=stillLit ? 2.f*tick : .1f*tick; pulse.extinguishAtBend=true;
        game.bullets.emplace_back().pos={300,320};
        Input right; right.moveX=1.f;
        game.update(tick,right);
        const bool hit=std::any_of(game.events.begin(),game.events.end(),[](const Event& e){
            return e.kind==EventKind::CriticalContact || e.kind==EventKind::PlayerHit;
        });
        if(hit!=stillLit || game.bullets.size()!=1+int(stillLit))
            throw std::runtime_error("Closing a shutter hit a late arrival or erased an unrelated round");
    }
}

// Fly through two casts without cancelling a bullet, moving only when the
// visible bracket changes and allowing fifteen frames to read each new cue.
inline bool fly(bool mid,int bar,Vec2 start,bool follow,int casts=2) {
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
    int warnings=0,releases=0,locksInCast=0,since=0,previous=-1,draws=0;
    Vec2 target=start;
    for(int frame=0;frame<(casts+1)*600;++frame) {
        const auto& plan=enemy.tell.pattern==AttackPattern::Signature ? enemy.tell.signature : enemy.sequence;
        if(plan.kind==kind && follow) {
            const int step=enemy.tell.pattern==AttackPattern::Signature ? 0 :
                plan.markedOpeningBeat(enemy.nextBeat,plan.beatProgress(enemy.nextBeat,enemy.sequenceAge));
            if(step!=previous) { since=frame; previous=step; }
            if(frame-since>=15) target=plan.refugePoint(step);
        } else previous=-1;
        if(follow && enemy.counter.active() && enemy.counter.age>=15.f*dt &&
           (enemy.counter.temporary || enemy.partingScore.kind!=BossSignature::None))
            target=enemy.counter.exit;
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
                if(++warnings==casts+1) return releases==casts*enemy.tell.signature.authoredBeats();
                if(enemy.tell.signature.orderedPreviewCount()) {
                    const int variant=enemy.tell.signature.routeVariant;
                    if(variant<1 || variant>3 || (draws&(1<<variant)))
                        throw std::runtime_error("Extra drew a repeated or invalid chart before emptying its bag");
                    draws|=1<<variant;
                }
            }
        }
    }
    throw std::runtime_error("The observatory stopped firing");
}

inline void check() {
    checkOptics();
    std::set<std::string_view> titles;
    for(bool mid:{true,false}) for(int phase=1;phase<=(mid?5:10);++phase) {
        const auto kind=encounterTechnique(ExtraSector,phase,0,mid);
        const auto title=phaseTitle(ExtraSector,phase,mid);
        if(!isObservatoryArt(kind) || mid!=isMidbossSignature(kind) || title.empty() || !titles.insert(title).second)
            throw std::runtime_error("A chart is missing its own bar and technique name");
        if(!fly(mid,phase,{240.f,550.f},true) || !fly(mid,phase,{45.f,70.f},true))
            throw std::runtime_error("An observatory sequence blocked its own warning");
        if(hasOrderedPreview(kind) && (!fly(mid,phase,{20.f,590.f},true,3) || !fly(mid,phase,{459.f,24.f},true,3)))
            throw std::runtime_error("A drawn memory chart blocked its promised transfer at the edge");
        if(fly(mid,phase,{240.f,550.f},false))
            throw std::runtime_error("Ignoring two sets of observatory warnings left the original position safe");
    }
}
} // namespace neon::observatoryTests
