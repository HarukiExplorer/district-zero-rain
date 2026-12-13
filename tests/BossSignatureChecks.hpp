#pragma once
#include "ReentryChecks.hpp"

#include "Game.hpp"
#include "DistrictBosses.hpp"
#include "GuardianScore.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace neon::boss_signature_tests {

inline constexpr float tick = 1.f/60.f;
inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
inline bool near(Vec2 a, Vec2 b, float tolerance=.012f) {
    return std::hypot(a.x-b.x,a.y-b.y) < tolerance;
}
inline EnemyBullet releasedRound(const Game& g,const BarragePath& path) {
    const auto it=std::find_if(g.bullets.begin(),g.bullets.end(),[&](const auto& b) {
        return !b.fieldRound && !b.crossfireRound && b.kind==path.kind &&
               near(b.pos,path.pointAt(tick)) && near(b.velocity,path.velocityAt(tick),.03f);
    });
    require(it!=g.bullets.end(),"A lit barrel did not release its announced round");
    return *it;
}
// Edge guns can release on the same tick as a primary beat. Check every
// edge shot against its displayed muzzle, then inspect the primary score.
inline void checkEdgeShots(Game& g,const SignatureAperture& prior) {
    std::size_t index=0;
    if(prior.active() && !prior.fired && prior.age+tick>=prior.windup) {
        for(int edge=0;edge<4;++edge) for(int port=0;port<prior.edgeCount(edge);++port) {
            const auto path=prior.path(edge,port);
            require(index<g.bullets.size() && g.bullets[index].fieldRound &&
                    g.bullets[index].extinguishAtBend==path.extinguishAtBend && near(g.bullets[index].pos,path.pointAt(tick),.025f),
                    "An outer gun missed its displayed stroke");
            ++index;
        }
        g.bullets.erase(g.bullets.begin(),g.bullets.begin()+index);
    }
}
inline Game encounter(int sector, int phase, Difficulty difficulty, float width, Vec2 player) {
    Game g;
    g.setFieldWidth(width);
    g.difficulty=difficulty; g.sector=sector; g.bossPhase=phase; g.screen=Screen::Playing;
    g.player.pos=player;
    auto& boss=g.enemies.emplace_back();
    boss.kind=EnemyKind::Boss; boss.pos=boss.origin={width*.5f,98.f};
    boss.maxHp=bossFor(sector).phaseHp(phase); boss.hp=boss.maxHp/2; boss.radius=41.f;
    boss.techniqueActive=true;
    boss.volley=sector==1 ? 1 : 0; // Use the second crossing to exercise both tracks.
    boss.shotTimer=1.65f;
    return g;
}

// Journals from earlier releases keep the precise phase, focus, and side of
// their original crossing, even after that bar receives a new authored attack.
inline Game replaySecondBar(BossSignature kind,int sector,Difficulty rank,float width,Vec2 player) {
    const bool sideWall=kind==BossSignature::Counterflow;
    const int side=sideWall && player.y>FieldHeight*.5f ? -1 : 1;
    const float focusY=sideWall ? std::clamp(player.y+50.f*side,60.f,FieldHeight-60.f) : player.y;
    TechniqueTake saved{kind,rank,Pilot::Nagi,sector,2,kind==BossSignature::RelayEcho?3:2,side,5,
                        3,player.x/width,focusY,player.x/width,player.y,98.f,0.f,
                        (sideWall ? 1.15f : 1.02f)*difficultyTuning(rank).warningTime,true};
    saved.mobileCounter=false; // Exercise the original second-bar recording before crossing banks were authored.
    require(saved.valid(),"A previously recorded second-bar technique became unreadable");
    Game game;
    game.setFieldWidth(width);
    game.journal.push_back(saved);
    Input open,library,select;
    open.menu.openPractice=true; library.menu.techniques=true; select.menu.techniqueRow=0;
    for(const auto& input:{open,library,select}) game.update(tick,input);
    require(game.drillIndex==0 && game.bossPhase==2,"Technique library did not launch the recorded bar");
    return game;
}
inline Game returningScore(bool archived,BossSignature kind,int sector,Difficulty rank,float width,Vec2 player) {
    if (archived) return replaySecondBar(kind,sector,rank,width,player);
    auto game=encounter(sector,1,rank,width,player);
    game.enemies.front().volley=1;
    return game;
}
inline SignaturePlan lock(Game& g) {
    for (int i=0; i<110; ++i) {
        g.update(tick,{});
        const auto& tell=g.enemies.front().tell;
        if (tell.pattern!=AttackPattern::Signature) continue;
        require(tell.progress < .025f && g.events.size()==1 && g.events.front().kind==EventKind::SignatureWarning &&
                g.events.front().value==g.sector, "Signature did not announce the first frame of its full lock");
        return tell.signature;
    }
    throw std::runtime_error("District signature never locked");
}

inline void reachFirstBeat(Game& g) {
    // This fixture inspects the emitter from a fixed camera throughout its
    // warning. A focused pilot in a live encounter must leave its first lock.
    g.player.invulnerable=std::max(g.player.invulnerable,g.enemies.front().tell.duration+.05f);
    const int limit=int(std::ceil(g.enemies.front().tell.duration/tick))+2;
    for(int i=0;i<limit;++i) {
        g.update(tick,{});
        if (std::any_of(g.events.begin(),g.events.end(),[](const Event& e){
            return e.kind==EventKind::EnemyShot && e.enemyAttack==EnemyAttack::Signature;
        })) return;
    }
    throw std::runtime_error("Opening signature note never fired");
}

inline void verifyScore(int sector, int phase, Difficulty difficulty, float width) {
    auto g=encounter(sector,phase,difficulty,width,{width*.48f,530.f});
    g.player.invulnerable=30.f;
    auto plan=lock(g);
    require(plan.phase==phase && plan.kind==guardianTechnique(sector,phase,g.enemies.front().volley) &&
            plan.beats==plan.authoredBeats(), "Wrong district or phase score");
    int beat=0, started=-1;
    const float duration=g.enemies.front().tell.duration;
    const int last=plan.beats-1;
    float recovery=plan.recoveryAfterLastBeat();
    if (plan.kind==BossSignature::Spillway)
        recovery=std::max(recovery,plan.path(last,plan.count(last)-1).curveTime+TideValve::Window);
    const int deadline=static_cast<int>((duration+plan.delay(plan.beats-1)+recovery+(plan.mobileCounter?5.5f:2.f))/tick);
    for (int frame=1; frame<=deadline; ++frame) {
        Input move;
        move.moveX=frame<70 ? 1.f : -.25f;
        const bool tracking=!beat && plan.trackingRailAim() && g.enemies.front().tell.progress<SignaturePlan::RailAimLock;
        g.bullets.clear();  // Compare only the newly emitted beat with its original, frozen score.
        const auto edgeGuns=g.enemies.front().aperture;
        g.update(tick,move);
        checkEdgeShots(g,edgeGuns);
        if(tracking) plan.focus=g.player.pos;
        for (const auto& event:g.events) {
            if (event.kind==EventKind::SignatureWarning) {
                const auto& next=g.enemies.front().tell;
                require(beat==plan.beats && next.progress<.025f && next.pattern==AttackPattern::Signature &&
                        (frame-started)*tick-plan.delay(beat-1)>=recovery-2.f*tick,
                        "The next signature interrupted the previous score or truncated its warning");
                return;
            }
            if (event.kind!=EventKind::EnemyShot || event.enemyAttack!=EnemyAttack::Signature) continue;
            if (!beat) {
                started=frame;
                require(std::abs(frame*tick-duration)<2*tick,"Opening lock was truncated");
            }
            require(event.value==sector && g.bossDischarge.beat==beat && g.bossDischarge.attack.progress==1.f &&
                    near(event.pos,plan.anchor(beat)) &&
                    std::abs((frame-started)*tick-plan.delay(beat)) < 1.1f*tick, "Signature fired off its announced beat");
            const auto curtain=plan.fieldCurtain(sector,beat);
            const auto crossfire=signatureCrossfire(plan,sector,beat);
            require(int(g.bullets.size())==plan.count(beat)+curtain.count()+crossfire.count(), "Unannounced projectile or missing barrel");
            for (int i=0; i<plan.count(beat); ++i) {
                const auto path=plan.path(beat,i); const auto& shot=g.bullets[i];
                require(shot.signature==plan.kind && shot.kind==path.kind && near(shot.pos,path.pointAt(tick)),
                        "Emitter or heading disagrees with the original warning");
            }
            for(int i=0;i<curtain.count();++i) {
                const auto& shot=g.bullets[plan.count(beat)+i];
                require(shot.fieldRound && shot.signature==plan.kind && shot.trainingVolley==g.bullets.front().trainingVolley &&
                        near(shot.pos,curtain.path(i).pointAt(tick)) &&
                        (shot.pos.x<curtain.safeLeft || shot.pos.x>curtain.safeRight),
                        "A field column missed its warning, its drill, or the locked escape route");
            }
            for(int i=0;i<crossfire.count();++i) {
                const auto path=crossfire.path(i);
                const auto& shot=g.bullets[plan.count(beat)+curtain.count()+i];
                require(shot.crossfireRound && shot.guardianRound && shot.signature==plan.kind && shot.kind==path.kind &&
                        shot.trainingVolley==g.bullets.front().trainingVolley && near(shot.pos,path.pointAt(tick)),
                        "The intersecting fire departed from its frozen warning or lost its recorded impact");
            }
            if (!beat) {
                Input pause; pause.pause=true;
                g.update(tick,pause);
                const auto age=g.enemies.front().sequenceAge;
                g.update(.25f,{});
                require(g.screen==Screen::Paused && g.enemies.front().sequenceAge==age && g.events.empty(),
                        "A paused score advanced its echo timer");
                g.update(tick,pause);
                reentry_tests::finishCountdown(g);
            }
            ++beat;
            break;
        }
        if (beat==plan.beats)
            require(g.enemies.front().sequence.kind==BossSignature::None,"Finished signature still active");
    }
    throw std::runtime_error("Signature did not complete and rearm");
}

inline void checkLateRepertoire() {
    using enum BossSignature;
    constexpr std::array alternate{Interference,Backscatter,Spillway,Maelstrom,RoseWindow,Palimpsest};
    for (std::size_t i=0;i<alternate.size();++i) for (auto rank:allDifficulties) {
        const int sector=3+int(i)/2;
        const int phase=i%2==0 ? 2 : 3;
        auto g=encounter(sector,phase,rank,480.f,{240.f,555.f});
        g.player.invulnerable=20.f;
        const auto plan=lock(g);
        require(plan.kind==alternate[i] && g.events.front().signature==plan.kind &&
                g.enemies.front().tell.duration>=1.f,"Late technique lost its warning or place in the fight");
        int beats=0;
        for (int frame=0;frame<250 && beats<plan.beats;++frame) {
            g.bullets.clear();
            const auto edgeGuns=g.enemies.front().aperture;
            g.update(tick,{});
            checkEdgeShots(g,edgeGuns);
            for (const auto& event:g.events) {
                if (event.kind!=EventKind::EnemyShot || event.enemyAttack!=EnemyAttack::Signature) continue;
                require(event.signature==plan.kind && event.beat==beats &&
                        int(g.bullets.size())==plan.count(beats)+plan.fieldCurtain(sector,beats).count()+signatureCrossfire(plan,sector,beats).count(),
                        "Late guardian discharged a different pattern from its warning");
                for (int ray=0;ray<plan.count(beats);++ray)
                    require(near(g.bullets[ray].pos,plan.path(beats,ray).pointAt(tick)),"Late barrel missed its announced origin");
                ++beats;
            }
        }
        require(beats==plan.beats,"Late guardian skipped a beat");
    }

    // A held glyph can be touched safely. Its first live slice can still hit.
    auto ink=encounter(5,2,Difficulty::Normal,480.f,{240.f,510.f});
    ink.enemies.clear();
    auto& glyph=ink.bullets.emplace_back();
    glyph.signature=Palimpsest; glyph.pos=ink.player.pos; glyph.radius=3.5f;
    glyph.velocity={70.f,0.f}; glyph.holdTime=2.5f*tick;
    for (int i=0;i<2;++i) {
        ink.update(tick,{});
        require(ink.player.deathbombTime==0.f && ink.player.grazes==0 && near(ink.bullets.front().pos,ink.player.pos),
                "Dormant ink moved, grazed, or hit the pilot");
    }
    ink.update(tick,{});
    require(ink.player.deathbombTime>0.f && std::count_if(ink.events.begin(),ink.events.end(),
            [](const Event& e){return e.kind==EventKind::InkRelease;})==1,"Released ink lost its hit or audible accent");

    auto flight=encounter(4,3,Difficulty::Normal,480.f,{240.f,550.f});
    const auto vortex=lock(flight);
    reachFirstBeat(flight);
    const auto path=vortex.path(0,3);
    const auto shot=releasedRound(flight,path);
    flight.enemies.clear(); flight.bullets.assign(1,shot);
    for (int frame=2;frame<=74;++frame) {
        if (frame==21) flight.setFieldWidth(960.f);
        flight.update(tick,{});
        const auto p=path.pointAt(frame*tick);
        require(flight.bullets.size()==1 && near(flight.bullets.front().pos,{p.x*(frame<21?1.f:2.f),p.y},.05f),
                "Live whirlpool diverged from the warning on resize or tangent release");
    }
}

inline void checkCrossfireFlight() {
    auto game=encounter(5,8,Difficulty::Ultimate,480.f,{263.f,550.f});
    game.player.invulnerable=30.f;
    lock(game);
    game.setFieldWidth(795.f);
    const auto bank=game.enemies.front().tell.crossfire;
    require(bank.count()>0,"The final bar lost its crossfire on resize");
    reachFirstBeat(game);
    const auto first=std::find_if(game.bullets.begin(),game.bullets.end(),[](const auto& b){return b.crossfireRound;});
    require(std::distance(first,game.bullets.end())==bank.count(),"The first volley did not release both locked banks");
    for(int i=0;i<bank.count();++i)
        require(near(first[i].pos,bank.path(i).pointAt(tick)),"Window resize moved a round away from its visible warning");
    const int ray=bank.guideRay(0);
    const auto shot=first[ray];
    auto contact=game;
    auto impact=shot;
    impact.pos=contact.player.pos;
    impact.velocity=impact.acceleration={};
    impact.holdTime=0.f;
    contact.bullets.assign(1,impact);
    contact.player.invulnerable=0.f;
    contact.update(tick,{});
    require(contact.canRevisitHit() && contact.journal.at(contact.hitTechnique).crossfireEnabled,
            "An impact from the crossing bank did not bookmark the new Ultimate drill");

    game.enemies.clear();
    game.bullets.assign(1,shot);
    Input pause; pause.pause=true;
    game.update(tick,pause);
    game.update(.2f,{});
    require(near(game.bullets.front().pos,shot.pos) && game.bullets.front().holdTime==shot.holdTime,
            "Crossing fire advanced while the fight was paused");
    game.update(tick,pause);
    reentry_tests::finishCountdown(game);
    const auto path=bank.path(ray);
    for(int frame=2;frame<=30;++frame) {
        if(frame==13) game.setFieldWidth(480.f);
        game.update(tick,{});
        const auto p=path.pointAt(frame*tick);
        require(game.bullets.size()==1 && near(game.bullets.front().pos,{p.x*(frame<13?1.f:480.f/795.f),p.y},.04f),
                "Released crossing fire changed its timing or trajectory on resize");
    }
}

inline void checkBarOpenings() {
    using enum BossSignature;
    struct Opening { int sector, phase; BossSignature kind; int beats; };
    for (const Opening bar : {Opening{2,1,WingDive,1}, {2,2,ScissorDive,2},
                              {3,1,RelayEcho,3}, {3,3,Backscatter,2},
                              {5,1,Seal,2}, {5,2,RoseWindow,2}, {5,3,Palimpsest,3}}) {
        auto game=encounter(bar.sector,bar.phase,Difficulty::Normal,480.f,{240.f,550.f});
        game.enemies.front().volley=0;
        game.player.invulnerable=12.f;
        SignaturePlan opening{};
        for (int frame=0;frame<300 && opening.kind==None;++frame) {
            game.update(tick,{});
            const auto& tell=game.enemies.front().tell;
            if (tell.pattern==AttackPattern::Signature) opening=tell.signature;
        }
        require(opening.kind==bar.kind && opening.beats==bar.beats,"Boss opened its technique half with the wrong attack");
    }
    auto raven=replaySecondBar(WingDive,2,Difficulty::Normal,480.f,{222.f,550.f});
    const auto wings=lock(raven);
    require(wings.kind==WingDive && wings.beats==2 && (wings.anchor(0).x<240.f)!=(wings.anchor(1).x<240.f),
            "The recorded answering wing did not fire from the opposite bank");
}

inline void checkRecall(int sector,int phase,BossSignature kind,bool midboss,Difficulty rank) {
    auto game=encounter(sector,phase,rank,480.f,{240.f,510.f});
    auto& enemy=game.enemies.front();
    game.extra=sector==ExtraSector;
    if(midboss) {
        game.midbossPhase=phase;
        game.bossPhase=0;
        enemy.kind=EnemyKind::Midboss;
        enemy.maxHp=midbossFor(sector).phaseHp(phase);
        enemy.hp=enemy.maxHp/2;
    }
    enemy.volley=0;
    enemy.shotTimer=.18f; // An abbreviated approach must still show the entire cast.
    game.player.invulnerable=30.f;
    int cards=0,shots=0,blankFrames=0,lastCard=-1;
    for(int frame=0;frame<700 && shots<3;++frame) {
        Input move; move.moveX=frame<25 ? 1.f : 0.f;
        game.update(tick,move);
        for(const auto& event:game.events) {
            if(event.signature!=kind) continue;
            if(event.kind==EventKind::SignatureWarning || event.kind==EventKind::SignaturePreview) {
                const auto& tell=game.enemies.front().tell;
                if(shots!=0 || cards>=3 || event.beat!=cards || orderExposure(tell.progress).beat!=event.beat ||
                   tell.signature.orderedPreviewCount()!=3)
                    throw std::runtime_error("Incorrect recall card in sector "+std::to_string(sector)+
                        ", frame "+std::to_string(frame)+", emitted "+std::to_string(event.beat)+
                        ", visible "+std::to_string(orderExposure(tell.progress).beat)+", expected "+std::to_string(cards));
                ++cards;
            } else if(event.kind==EventKind::EnemyShot && event.enemyAttack==EnemyAttack::Signature) {
                require(cards==3 && blankFrames>=18 && event.beat==shots,
                        "Recall fired early, skipped the blackout, or changed order");
                ++shots;
            }
        }
        const auto& tell=game.enemies.front().tell;
        if(tell.signature.kind!=kind) continue;
        const int card=orderExposure(tell.progress).beat;
        if(card<0) { ++blankFrames; continue; }
        require(card>=lastCard && card<=lastCard+1,"Skipped or repeated a recall exposure");
        lastCard=card;
        if(frame==28) {
            Input pause; pause.pause=true;
            const float clock=tell.progress;
            game.update(tick,pause);
            for(int i=0;i<8;++i) game.update(tick,{});
            require(game.screen==Screen::Paused && game.enemies.front().tell.progress==clock,"A paused read lost its place");
            game.update(tick,pause);
            reentry_tests::finishCountdown(game);
        }
    }
    require(cards==3 && shots==3,"An ordered recall move failed to finish");
}

inline void checkSealMargin() {
    for(auto rank:allDifficulties) for(float x:{150.f,350.f}) for(float y:{14.f,450.f,590.f}) {
        auto initial=encounter(5,1,rank,480.f,{x,y});
        const auto plan=lock(initial);
        require(plan.rulesMargin() && near(plan.sealSight(),{x,y}) && plan.sealStroke==SealStroke::Reading &&
                plan.marginDrops(1)==1+(int(rank)+1)/2 && !plan.marginDrops(0),
                "The nib lost the pilot's actual altitude or fired both ways");
        const int first=plan.ribbonCount();
        for(float vertical:{0.f,1.f,-1.f}) {
            auto reading=initial;
            reading.player.invulnerable=2.f;
            Input move; move.moveY=vertical;
            while(reading.enemies.front().tell.signature.sealStroke==SealStroke::Reading) reading.update(tick,move);
            const auto& enemy=reading.enemies.front();
            const auto& intent=enemy.tell.signature;
            const float targetY=reading.player.pos.y+vertical*PlayerCruiseSpeed*(enemy.shotTimer+intent.delay(1));
            require(enemy.tell.progress>=SignaturePlan::SealLock && enemy.shotTimer+intent.delay(1)>.79f &&
                    (intent.sealStroke==SealStroke::Up)==(targetY<SignaturePlan::SealMuzzleY) &&
                    near(intent.sealSight(),plan.sealSight()),"The nib chose empty air or tracked the lane after its warning");
            for(int i=0;i<intent.marginDrops(1);++i) {
                const auto p=intent.path(1,first+i);
                require(near(p.origin,{x,58.f}) && p.velocity.x==0.f && (p.velocity.y<0.f)==(intent.sealStroke==SealStroke::Up) &&
                        std::abs(p.hold-.105f*i)<.001f,"A registration pulse did not follow the committed tip");
            }
            const auto fired=intent.sealStroke;
            move.moveY=vertical>0.f ? -1.f : 1.f;
            for(int i=0;i<8;++i) reading.update(tick,move);
            require(reading.enemies.front().tell.signature.sealStroke==fired,"The ruled nib reversed after the sight locked");
        }
        auto stamped=plan; stamped.setReprise(1); stamped.beats=stamped.authoredBeats();
        auto archived=stamped; archived.ruledSeal=false;
        require(stamped.beats>=3 && stamped.count(2)==archived.count(2),"The aimed rule changed the ring's population");
        for(int i=0;i<stamped.count(2);++i)
            require(near(stamped.path(2,i).origin,archived.path(2,i).origin) &&
                    near(stamped.path(2,i).velocity,archived.path(2,i).velocity),
                    "The independent ring followed the pilot outside its fixed stamp");

        const int frames=int((initial.enemies.front().tell.duration+plan.delay(1)+.38f)/tick);
        for(bool sidestep:{false,true}) {
            auto game=initial;
            bool hit=false;
            for(int n=0;n<frames && !hit;++n) {
                Input move;
                if(n>=15) {
                    move.moveY=sidestep && y<58.f ? 1.f : -1.f;
                    if(sidestep) {
                        const float lane=x+(x<240.f ? 16.f : -16.f);
                        move.moveX=std::clamp((lane-game.player.pos.x)/(tick*PlayerCruiseSpeed),-1.f,1.f);
                    }
                }
                game.update(tick,move);
                hit=game.player.deathbombTime>0.f || game.player.lives<3;
            }
            require(hit!=sidestep,"The ruled seal either allowed a straight climb or closed its marked side exits");
        }
    }
}

inline void checkRelayReplies() {
    int previous=0;
    for(auto rank:allDifficulties) {
        SignaturePlan plan{BossSignature::RelayEcho,3,1,1,480.f,640.f,{156.f,505.f},rank};
        auto older=plan;
        older.relayReplies=false;
        const int replies=plan.count(0)-older.count(0);
        require(replies>previous,"Reverb's receiver chords did not grow across difficulty tiers");
        previous=replies;
        const auto left=plan.relayStation(0), right=plan.relayStation(1), centre=plan.relayStation(2);
        require(left.x<centre.x && centre.x<right.x && left.y==centre.y && centre.y==right.y,
                "Reverb's two side calls and central reply lost their physical placement");
        const int first=older.count(0)-1;
        for(int beat=0;beat<3;++beat) {
            const auto station=plan.relayStation(beat), mark=plan.echoTarget(beat);
            const float arrival=.54f/difficultyTuning(rank).bulletSpeed;
            int low=0,high=0;
            for(int i=first;i<plan.count(beat)-1;++i) {
                const auto p=plan.path(beat,i);
                require(p.origin==station && p.hold>.02f,"A radio reply left no physical sender or firing interval");
                const auto crossing=p.pointAt(p.hold+arrival);
                require(std::abs(crossing.y-mark.y)<.03f && std::abs(crossing.x-mark.x)>22.f,
                        "An answering fan sealed the announced receiver");
                low+=crossing.x<mark.x;
                high+=crossing.x>mark.x;
            }
            if(beat==2) require(low==high && low>0 && plan.path(beat,first).hold>.16f,
                                "The delayed centre response did not split around its opening");
        }
    }
    auto flight=encounter(3,1,Difficulty::Ultimate,480.f,{175.f,505.f});
    const auto plan=lock(flight);
    auto& boss=flight.enemies.front();
    flight.player.invulnerable=10.f;
    auto intact=flight;
    auto& conductor=intact.enemies.front();
    std::array<int,3> castoffs{};
    for(int frame=1;frame<=600 && !castoffs.back();++frame) {
        intact.update(tick,{});
        const auto& score=conductor.instruments;
        for(int beat=0;beat<3;++beat) {
            const auto& drone=score.banks[beat][0];
            if(!drone.returning || castoffs[beat]) continue;
            const auto& bank=score.charts.front().banks[beat];
            const float elapsed=conductor.age-score.firedAt-bank.starts;
            require(!drone.visible && std::abs(elapsed-drone.lastStrike)<2.1f*tick &&
                    std::any_of(conductor.returningDrones.begin(),conductor.returningDrones.end(),[&](const auto& home){
                        return home.age<=tick && near(home.from,drone.pose.nose);
                    }),"A completed relay chord did not cast off immediately from its own muzzle");
            if(beat<2) require(score.banks[beat+1][0].visible && !score.banks[beat+1][0].returning,
                              "One returning transmitter pulled a later receiver away before its response");
            castoffs[beat]=frame;
        }
    }
    require(castoffs[0]>0 && castoffs[0]<castoffs[1] && castoffs[1]<castoffs[2],
            "The three relay receivers did not return in their own score order");
    auto& wing=boss.instruments;
    require(plan.relayTrio() && wing.banks.size()==3,"Live Reverb did not commission its three conductors");
    const auto shootAt=[&](const InstrumentCarrier& gun,int pellets) {
        for(int i=0;i<pellets;++i)
            flight.shots.push_back({{gun.centre.x,gun.centre.y+6.f},{0.f,-860.f}});
        flight.update(tick,{});
    };
    const auto held=[&](int beat,bool delayed) {
        const auto tag=wing.tag(beat,0);
        return std::count_if(flight.bullets.begin(),flight.bullets.end(),[&](const EnemyBullet& b){
            return b.instrumentTag==tag && (b.holdTime>0.f)==delayed;
        });
    };
    auto& first=wing.banks[0][0];
    for(int i=0;i<180 && (!first.visible || first.travel<.78f);++i) flight.update(tick,{});
    require(first.visible && first.travel<1.f,"First radio wing lacked a real approach");
    shootAt(first,2);
    if(first.hp!=first.maxHp-2 || first.travel>=1.f) throw std::runtime_error(
        "Unexpected incoming radio impact at "+std::to_string(first.travel)+", HP "+std::to_string(first.hp)+"/"+std::to_string(first.maxHp));
    shootAt(first,first.hp);
    require(first.hp==0,"Pre-dock player fire failed to remove the first radio wing");
    for(int i=0;i<270 && (!held(1,true) || !held(1,false));++i) flight.update(tick,{});
    require(held(0,true)==0 && held(0,false)==0 && held(1,true)>0 && held(1,false)>0,
            "A cancelled wing fired or its linked counterpart failed to respond");
    auto& second=wing.banks[1][0];
    const auto live=held(1,false);
    shootAt(second,second.hp);
    require(second.hp==0 && !held(1,true) && held(1,false)>=live,
            "Disabling a firing wing failed to cancel its later chords or took back a released note");
    auto& reply=wing.banks[2][0];
    require(reply.armoured && reply.hp==reply.maxHp && reply.visible,"A fully disabled radio array left no threat");
    shootAt(reply,reply.hp+2);
    for(int i=0;i<180 && !held(2,false);++i) flight.update(tick,{});
    require(reply.hp==reply.maxHp && held(2,false)>0,
            "The protected centre drone failed to answer the two broken transmitters");
}

inline void check() {
    checkSealMargin();
    checkRelayReplies();
    for(const auto rank:allDifficulties) {
        checkRecall(1,3,BossSignature::RouteSwitch,false,rank);
        checkRecall(3,1,BossSignature::RelayEcho,false,rank);
    }
    checkRecall(ExtraSector,5,BossSignature::Catalogue,true,Difficulty::Ultimate);
    checkRecall(ExtraSector,9,BossSignature::Saros,false,Difficulty::Ultimate);
    checkCrossfireFlight();
    checkBarOpenings();
    checkLateRepertoire();
    for (int sector=1;sector<=FinalSector;++sector)
        for (int phase=1;phase<=bossFor(sector).phases;++phase)
            for (auto rank:allDifficulties)
                for (float width:{360.f,795.f}) verifyScore(sector,phase,rank,width);

    for(bool archive:{false,true}) {
        auto flight=archive ? replaySecondBar(BossSignature::WingDive,2,Difficulty::Ultimate,480.f,{240.f,590.f})
                            : encounter(2,1,Difficulty::Ultimate,480.f,{240.f,590.f});
        flight.player.invulnerable=30.f;
        const auto wings=lock(flight);
        reachFirstBeat(flight);
        const int ray=wings.count(0)/2;
        const auto path=wings.path(0,ray);
        if(archive) {
            require(!wings.railAction() && path.velocity.x*(path.velocity.x+path.acceleration.x*path.curveTime)<0.f,
                    "The archived Raven dive lost its hook");
        } else {
            const float arrival=(wings.focus.y-path.origin.y)/path.velocity.y;
            require(wings.trackingRailAim() && near(path.pointAt(arrival),wings.focus) &&
                    path.acceleration.x==0.f && path.acceleration.y==0.f,
                    "The folded Raven wing missed its locked flight line");
        }
        const auto feather=releasedRound(flight,path);
        flight.enemies.clear(); flight.bullets.assign(1,feather);
        for(int frame=2;frame<=55 && path.pointAt(frame*tick).y<FieldHeight;++frame) {
            flight.update(tick,{});
            require(flight.bullets.size()==1 && near(flight.bullets.front().pos,path.pointAt(frame*tick),.04f),
                    "The Raven feather diverged from its warning");
        }
    }

    auto interrupted=encounter(5,2,Difficulty::Ultimate,480.f,{240.f,540.f});
    lock(interrupted);
    reachFirstBeat(interrupted);
    auto& boss=interrupted.enemies.front();
    boss.hp=1;
    interrupted.shots.push_back({boss.pos,{}});
    interrupted.update(tick,{});
    require(interrupted.bossPhase==3 && boss.sequence.kind==BossSignature::None && interrupted.bullets.empty() &&
            interrupted.bossDischarge.attack.pattern==AttackPattern::None,"Broken gauge left a pending stamp");
    for(int frame=0;frame<85;++frame) {
        interrupted.update(tick,{});
        require(interrupted.bullets.empty() && interrupted.enemies.front().tell.pattern==AttackPattern::None,
                "An interrupted beat continued behind the next phase's shield");
    }

    // A resize during the first crossing keeps the follow-up on its new mark.
    auto resized=encounter(1,1,Difficulty::Normal,480.f,{218.f,570.f});
    lock(resized);
    reachFirstBeat(resized);
    const Vec2 frozen=resized.enemies.front().sequence.focus;
    resized.setFieldWidth(795.f);
    const auto adapted=resized.enemies.front().sequence;
    require(near(adapted.focus,{frozen.x*795.f/480.f,frozen.y}),"Queued crossing kept the old viewport lock");
    for(int frame=0;frame<40 && resized.enemies.front().nextBeat==1;++frame) resized.update(tick,{});
    require(resized.bossDischarge.beat==1 && near(resized.bullets.back().pos,
            adapted.path(1,adapted.count(1)-1).pointAt(tick)), "Refitted second crossing diverged from its track");

    // At the firing bank a fast side-wall arrives within one tick. Wait a
    // quarter-second after the warning, then reach both channels in focus.
    for(bool archived:{false,true}) for(float width:{360.f,795.f,1680.f})
        for(auto rank:allDifficulties) for(float y:{29.f,325.f,618.f}) {
        auto g=returningScore(archived,BossSignature::Counterflow,4,rank,width,{width-12.f,y});
        const auto plan=lock(g);
        require(plan.anchor(0).x!=plan.anchor(1).x && std::abs(plan.gateY(0)-plan.gateY(1))>=45.f,
                "The return tide omitted its second, displaced relief channel");
        Vec2 target{g.player.pos.x,(plan.gateY(0)+plan.gateY(1))*.5f};
        for(int n=0;n<185;++n) {
            // From the far bank the return may arrive before the outbound wave.
            // Both marks are visible: choose the shared part of the two openings.
            const auto& enemy=g.enemies.front();
            if(enemy.tell.pattern==AttackPattern::Signature) target={plan.focus.x,(plan.gateY(0)+plan.gateY(1))*.5f};
            if(enemy.counter.active() && enemy.counter.age>=15.f*tick &&
               (enemy.counter.temporary || enemy.partingScore.kind!=BossSignature::None))
                target=enemy.counter.exit;
            Input move;
            move.focus=true;
            if(n>=15) {
                move.moveX=(target.x-g.player.pos.x)/(tick*PlayerFocusSpeed);
                move.moveY=(target.y-g.player.pos.y)/(tick*PlayerFocusSpeed);
            }
            g.update(tick,move);
            require(g.player.lives==3 && g.player.deathbombTime==0.f,"Warned horizontal relief channel was unreachable");
            if (g.enemies.front().nextBeat==2) g.enemies.front().shotTimer=100.f;
        }
    }

    for(bool archived:{false,true}) for(float width:{360.f,795.f,1680.f})
        for(auto rank:allDifficulties) for(float x:{11.f,width*.5f,width-11.f}) {
        auto g=returningScore(archived,BossSignature::RelayEcho,3,rank,width,{x,545.f});
        const auto plan=lock(g);
        require(plan.echoTarget(2).x>=11.f && plan.echoTarget(2).x<=width-11.f &&
                std::abs(plan.echoTarget(2).x-x)>75.f, "Returning echoes lost their reachable moving receiver");
        float arrival[3]{};
        for(int beat=0;beat<3;++beat) {
            const auto mark=plan.echoTarget(beat), source=plan.anchor(beat);
            const auto path=plan.path(beat,0);
            arrival[beat]=plan.delay(beat)+(std::hypot(mark.x-source.x,mark.y-source.y)-17.f)/
                                           std::hypot(path.velocity.x,path.velocity.y);
        }
        require(arrival[0]<arrival[1] && arrival[1]<arrival[2],"Answering pulses overtook their announced call");
        const float warning=g.enemies.front().tell.duration;
        Vec2 target=plan.echoTarget(0);
        for(int n=0;n<300;++n) {
            const float t=n*tick-warning;
            const int beat=t>arrival[1] ? 2 : t>arrival[0]-.12f ? 1 : 0;
            Input move;
            move.focus=true;
            const auto& enemy=g.enemies.front();
            if(enemy.partingScore.kind==BossSignature::None || t<=arrival[2]) target=plan.echoTarget(beat);
            if(enemy.partingScore.kind!=BossSignature::None && enemy.counter.age>=15.f*tick)
                target=enemy.counter.exit;
            if(n>=15) {
                move.moveX=(target.x-g.player.pos.x)/(tick*PlayerFocusSpeed);
                move.moveY=(target.y-g.player.pos.y)/(tick*PlayerFocusSpeed);
            }
            g.update(tick,move);
            if(g.enemies.front().nextBeat==3) g.enemies.front().shotTimer=100.f;
            require(g.player.lives==3 && g.player.deathbombTime==0.f,"The pilot could not walk the returning echo gaps");
        }
    }
}

} // namespace neon::boss_signature_tests
