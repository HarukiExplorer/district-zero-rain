#pragma once

#include "Game.hpp"
#include "DistrictBosses.hpp"
#include "WarningStroke.hpp"
#include "WarningCurveChecks.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace neon::difficulty_combat_tests {

inline constexpr float tick = 1.f / 60.f;

inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

inline Game encounter(Difficulty difficulty, EnemyKind kind, int sector, int phase, int volley, float width) {
    Game game;
    game.setFieldWidth(width);
    game.difficulty = difficulty;
    game.screen = Screen::Playing;
    game.sector = sector;
    game.bossPhase = phase;
    game.player.pos = {width * .5f, 550.f};
    auto& enemy = game.enemies.emplace_back();
    enemy.kind = kind;
    enemy.pos = enemy.origin = {width * .5f, 98.f};
    enemy.hp = enemy.maxHp = kind == EnemyKind::Boss ? bossFor(sector).phaseHp(phase) : 500;
    enemy.radius = 30.f;
    enemy.volley = volley;
    enemy.shotTimer = 1.5f;
    return game;
}

struct RoadTraffic {
    int total{}, wardens{}, afterInterception{}, peakVisible{};
};

inline RoadTraffic roadTraffic(int sector, Difficulty difficulty) {
    Game game;
    game.difficulty = difficulty;
    game.startPractice(sector);
    game.player.invulnerable = 3600.f;
    RoadTraffic traffic;
    for (int frame = 0; frame < 8000; ++frame) {
        Input input;
        input.advance = game.screen == Screen::Dialogue && frame % 2 == 0;
        if (game.midbossActive() && game.screen == Screen::Playing && game.phaseBreak == 0.f &&
            !game.bossIntro.active() && game.enemies.front().hp > 0) {
            game.enemies.front().hp = 1;
            game.shots.push_back({game.enemies.front().pos, {}});
        }
        game.update(tick, input);
        if (game.screen == Screen::Dialogue && !game.midbossActive()) return traffic;
        int wardensInFlight = 0, visible = 0;
        for (const Enemy& enemy : game.enemies) {
            if (enemy.kind == EnemyKind::Midboss || enemy.kind == EnemyKind::Boss) continue;
            if (enemy.age == tick) {
                ++traffic.total;
                if (game.midbossCleared()) ++traffic.afterInterception;
            }
            if (enemy.pos.y >= 0.f && enemy.pos.y <= FieldHeight && !enemy.retreat) ++visible;
            if(enemy.tell.pattern!=AttackPattern::None) {
                require(enemy.pos.x>=enemy.radius && enemy.pos.x<=game.fieldWidth-enemy.radius,
                        "A firing patrol has drifted out of sight");
                for(const auto& other:game.enemies) {
                    if(&enemy==&other || other.pos.y<0.f) continue;
                    require(std::hypot(enemy.pos.x-other.pos.x,enemy.pos.y-other.pos.y)>
                            enemy.radius+other.radius-7.f,"A patrol is aiming from inside another hull");
                }
            }
            if (enemy.kind != EnemyKind::Warden) continue;
            ++wardensInFlight;
            require(enemy.maxHp == 24 + 4*sector && enemy.radius == 23.f, "Warden lost its armored hull");
            if (enemy.age == tick) {
                if(sector!=ExtraSector) require((traffic.wardens == 0 && !game.midbossCleared() && enemy.origin.x < game.fieldWidth / 2.f) ||
                        (traffic.wardens == 1 && game.midbossCleared() && enemy.origin.x > game.fieldWidth / 2.f),
                        "Armored patrols should bracket the interception and enter from opposite sides");
                ++traffic.wardens;
            }
        }
        traffic.peakVisible = std::max(traffic.peakVisible, visible);
        if(sector!=ExtraSector) require(wardensInFlight <= 1, "One district dispatched overlapping Warden patrols");
    }
    throw std::runtime_error("Road formations did not lead to the district guardian");
}

inline void checkSkyGalleries() {
    using Gallery=EncounterCurtain::Gallery;
    for(int sector=1;sector<=5;++sector) for(auto gun:{Gallery::Midboss,Gallery::Boss}) {
        const bool mid=gun==Gallery::Midboss;
        auto g=encounter(Difficulty::Ultimate,mid ? EnemyKind::Midboss : EnemyKind::Boss,
                         sector,1,sector==4 && !mid ? 1 : 0,480.f);
        if(mid) {g.bossPhase=0;g.midbossPhase=1;}
        g.enemies.front().shotTimer=.3f;
        g.update(tick,{});
        const auto ready=g.enemies.front().tell.curtain;
        require(ready.gallery==gun && ready.count()>0,"A normal flight did not light its district rail");
        for(int f=0;f<65 && g.bossDischarge.attack.pattern==AttackPattern::None;++f) g.update(tick,{});
        require(g.bossDischarge.attack.curtain==ready,"Firing moved the locked rail");
        int i=0;
        for(const auto& b:g.bullets) if(b.fieldRound) {
            const auto p=ready.path(i++);
            const auto at=p.pointAt(tick);
            require(b.concealUntilRelease && b.kind==p.kind && std::hypot(b.pos.x-at.x,b.pos.y-at.y)<.002f &&
                    std::abs(b.holdTime-std::max(0.f,p.hold-tick))<.001f,
                    "A gallery pulse disagreed with its loaded sleeve");
        }
        require(i==ready.count(),"An occupied rail lost a round");

        for(float width:{240.f,480.f,720.f}) for(float lock:{11.f,.5f*width,width-11.f})
        for(auto rank:allDifficulties) {
            auto bank=encounterCurtain(rank,sector,5,width,lock,lock,false);
            bank.gallery=gun;
            if(!bank.count()) continue;
            const int span=bank.count()/bank.rows;
            for(int row=0;row<bank.rows;++row) {
                std::array<float,7> last{};
                float lo=1e4f,hi=0.f;
                for(int j=0;j<span;++j) {
                    const auto p=bank.path(row*span+j);
                    require(p.hold>=row*EncounterCurtain::RankDelay && p.hold<(row+1)*EncounterCurtain::RankDelay &&
                            p.origin.y>0.f && p.origin.y<12.f && p.origin==bank.path(j).origin &&
                            p.pointAt(p.hold)==p.origin,"A delayed rail was fired before its sleeve was lit");
                    lo=std::min(lo,p.pointAt(1.4f).y);
                    hi=std::max(hi,p.pointAt(1.4f).y);
                    int k=0;
                    for(float t:{0.f,.13f,.25f,.45f,.75f,1.4f,5.7f}) {
                        const auto point=p.pointAt(t);
                        require(point.x>0.f && point.x<width && p.velocityAt(t).y>0.f &&
                                (j<bank.beforeGap ? point.x<bank.safeLeft : point.x>bank.safeRight),
                                "An outer rank invaded the advertised passage or left the glass sideways");
                        require(j==0 || point.x-last[k]>.45f*width/bank.columns,
                                "Two neighbouring lamps collapsed onto the same clamped trajectory");
                        last[k++]=point.x;
                    }
                }
                if(span>=9) require(hi-lo>12.f,"A normal rank lost its shaped front");
            }
        }
    }
}

inline void checkShiftingGate() {
    // Track already-fired rounds through both warning and release, including a
    // crossed route, an older field column and a crossfire held at its emitter.
    auto finalGate=encounter(Difficulty::Ultimate,EnemyKind::Boss,5,8,4,480.f);
    finalGate.enemies.front().shotTimer=.3f;
    finalGate.player.invulnerable=20.f;
    for(float y:{220.f,finalGate.player.pos.y}) {
        auto& shot=finalGate.bullets.emplace_back();
        shot.pos={finalGate.player.pos.x,y};
        shot.velocity={80.f,0.f};
        shot.acceleration={-30.f,8.f};
        shot.curveTime=.4f;
        shot.holdTime=.12f;
        shot.guardianRound=shot.crossfireRound=true;
        shot.relayId=900;
    }
    auto column=finalGate.bullets.back();
    column.crossfireRound=false;
    column.fieldRound=true;
    finalGate.bullets.push_back(column);
    finalGate.update(tick,{});
    const auto& gate=finalGate.enemies.front().tell;
    require(gate.pattern==AttackPattern::Curtain && gate.crossfire.count()==0 && finalGate.bullets.size()==3,
            "The fast gate erased a live round when it locked");
    float previousProgress=gate.progress;
    for(int i=0;i<24 && finalGate.bossDischarge.attack.pattern==AttackPattern::None;++i) {
        finalGate.update(tick,{});
        if(finalGate.bossDischarge.attack.pattern!=AttackPattern::None) break;
        require(gate.progress>previousProgress && gate.progress<1.f && finalGate.bullets.size()==3,
                "A curtain fired before its arrow reached the end");
        previousProgress=gate.progress;
    }
    require(finalGate.bossDischarge.attack.pattern==AttackPattern::Curtain && finalGate.bossDischarge.attack.progress==1.f &&
            finalGate.enemies.front().releasedCurtain.at==finalGate.elapsed &&
            std::count_if(finalGate.bullets.begin(),finalGate.bullets.end(),[](const auto& b){return b.relayId==900;})==3,
            "Releasing the fast gate erased earlier rounds");

    const BarragePath crossing{{-100.f,150.f},{600.f,0.f}};
    const auto rail=WarningStroke{0.f,1.20f}.visible(crossing,480.f,FieldHeight,12);
    require(std::abs(crossing.pointAt(rail.timeAt(0.f)).x-6.f)<.3f &&
            std::abs(crossing.pointAt(rail.timeAt(.5f)).x-240.f)<.3f &&
            std::abs(crossing.pointAt(rail.timeAt(1.f)).x-474.f)<.3f,
            "The arrow did not sweep all the way between visible ends of a warning rail");

    for(int sector:{1,4}) for(auto kind:{EnemyKind::Boss,EnemyKind::Midboss}) {
        if(sector==4 && kind==EnemyKind::Boss) continue;
        for(float x:{11.f,240.f,469.f}) {
            Game moving=encounter(Difficulty::Ultimate,kind,sector,1,sector==1 ? 2 : 3,480.f);
            if(kind==EnemyKind::Midboss) {
                moving.bossPhase=0;
                moving.midbossPhase=1;
                moving.sectorTime=MidbossTime+1.f; // Keep the isolated midboss clear of scripted road spawns.
            }
            moving.player.pos={x,24.f};
            auto standing=moving;
            float mark=x;
            int warned=0,after=0;
            bool hit=false,pin=false;
            for(int frame=0;frame<160 && after<12;++frame) {
                Input move;
                move.focus=true;
                if(warned>=15) move.moveX=std::clamp((mark-moving.player.pos.x)/(tick*PlayerFocusSpeed),-1.f,1.f);
                moving.update(tick,move);
                standing.update(tick,{});
                const auto& tell=moving.enemies.front().tell;
                if(tell.curtain.lockX>=0.f) {
                    const float next=(tell.curtain.safeLeft+tell.curtain.safeRight)*.5f;
                    require(tell.curtain.lockX==x && (!warned || next==mark),"Shifting gate tracked a moving pilot");
                    mark=next;
                    ++warned;
                }
                if(!moving.bullets.empty()) {
                    ++after;
                    pin|=std::any_of(moving.bullets.begin(),moving.bullets.end(),[&](const EnemyBullet& b) {
                        return b.fieldRound && b.kind==BulletKind::Diamond && b.pos.x==x && b.velocity.x==0.f;
                    });
                }
                hit|=standing.player.deathbombTime>0 || standing.player.lives<3;
                require(moving.player.lives==3 && moving.player.deathbombTime==0.f,
                        "Focused pilot could not reach a shifting gate after a quarter-second reaction");
            }
            require(warned>=49 && std::abs(mark-x)>=64.f && std::abs(moving.player.pos.x-mark)<1.f && pin && hit,
                    "Shifting gate failed to open a reachable new route and strike the former one");
        }
    }
    // Start on the preceding searchlight. When the next semaphore is shown,
    // its old fan is still in the air at the transfer altitude.
    for(float y:{240.f,548.f}) for(float x:{36.f,144.f,240.f,396.f,444.f}) {
        Game game=encounter(Difficulty::Ultimate,EnemyKind::Boss,1,2,0,480.f);
        game.player.pos={x,y};
        game.player.invulnerable=20.f;
        int windup=-1,release=-1,tailPassed=-1;
        float target=x;
        for(int frame=0;frame<540 && frame!=tailPassed;++frame) {
            Input move;
            move.focus=true;
            if(windup>=0 && frame-windup>=15)
                move.moveX=std::clamp((target-game.player.pos.x)/(tick*PlayerFocusSpeed),-1.f,1.f);
            game.update(tick,move);
            const auto& tell=game.enemies.front().tell;
            if(windup<0 && tell.curtain.lockX>=0.f) {
                target=tell.gateX;
                windup=frame;
                game.player.invulnerable=0.f;
            }
            const auto& discharge=game.bossDischarge;
            if(release<0 && discharge.attack.curtain.lockX>=0.f) {
                release=frame;
                const auto& field=discharge.attack.curtain;
                const auto tail=field.path(field.count()-1);
                tailPassed=frame+int(std::ceil((y+12.f-tail.origin.y)/tail.velocity.y/tick));
            }
            if(windup>=0) require(game.player.lives==3 && game.player.deathbombTime==0.f,
                                   "A previous searchlight crossed the marked transfer before the last pin passed");
        }
        require(windup>=0 && release>windup && tailPassed>release && std::abs(game.player.pos.x-target)<1.f,
                "Occupied-field transfer did not reach its announced opening");
    }
}

// Let the locked gun release through the game, then fly its own bullets in
// an empty field so offscreen culling or the next wing cannot spoil the sample.
inline void checkLivePatrolGeometry(Game approach, const Enemy& emitter) {
    const AttackTell tell=emitter.tell;
    approach.enemies={emitter};
    approach.bullets.clear();
    for(int frame=0;approach.bullets.empty() && frame<90;++frame) approach.update(tick,{});
    require(approach.bullets.size()==static_cast<size_t>(tell.count+tell.echo.count),
            "The patrol changed the number of spokes between the lock and the live volley");
    const Vec2 source=approach.enemies.front().pos;
    const auto flash=std::find_if(approach.events.begin(),approach.events.end(),[](const Event& event){
        return event.kind==EventKind::EnemyShot;
    });
    require(flash!=approach.events.end() && flash->pos.x==source.x && flash->pos.y==source.y &&
            flash->relayId==emitter.relayId,"A patrol flash lost its transmitter or stayed behind the emitter");
    const auto warning=tell.patrolLamps();
    for(bool reply:{false,true}) {
        const auto& before=reply?warning.echo:warning.primary;
        const auto& after=reply?flash->patrol.echo:flash->patrol.primary;
        const auto rays=reply?tell.echo:tell.primary();
        require(before.count==rays.count && before.kind==rays.kind && before.count==after.count &&
                before.kind==after.kind && before.halfSpan==after.halfSpan,
                "The patrol changed the number or ink of its ports on release");
        for(int i=0;i<rays.count;++i) {
            const auto port=tell.rayPath(source,reply,i).origin;
            require(std::abs(source.x+after.offset(i)-port.x)<.001f && port.y==source.y,
                    "The patrol lit a different point than the actual firing port");
        }
    }
    Game flight;
    flight.screen=Screen::Playing;
    flight.player.invulnerable=3.f;
    flight.bullets=approach.bullets;
    const Vec2 centre{flight.fieldWidth*.5f,FieldHeight*.5f};
    for(auto& b:flight.bullets) { b.pos.x+=centre.x-source.x; b.pos.y+=centre.y-source.y; }
    const auto arm=[&](int i){const auto p=flight.bullets[i].pos; return Vec2{p.x-centre.x,p.y-centre.y};};
    for(int frame=1;frame<=61;++frame) {
        if(frame>1) flight.update(tick,{});
        if(frame!=12 && frame!=36 && frame!=61) continue;
        require(flight.bullets.size()==approach.bullets.size(),"Live patrol silhouette lost a spoke during flight");
        if(tell.patrol.district==1) {
            const float c=std::cos(tell.angle),s=std::sin(tell.angle);
            const Vec2 outer=arm(0);
            const float nose=std::hypot(arm(tell.count/2).x,arm(tell.count/2).y);
            const float slope=(nose-(outer.x*c+outer.y*s))/std::abs(-outer.x*s+outer.y*c);
            for(int i=0;i<tell.count;++i) {
                const Vec2 p=arm(i),q=arm(tell.count-1-i);
                require(std::abs(p.x*c+p.y*s+slope*std::abs(-p.x*s+p.y*c)-nose)<.025f &&
                        std::abs((-p.x*s+p.y*c)+(-q.x*s+q.y*c))<.025f,
                        "A live signal wing left the two mirrored straight arms of its chevron");
            }
            continue;
        }
        if(tell.patrol.district==2) {
            // Compare the two feathers in their own launch frames. Their
            // different speeds change their lengths, but the arcs reflect.
            const auto local=[&](int i,float angle) {
                const Vec2 p=arm(i);
                const float len=std::hypot(p.x,p.y),c=std::cos(angle),s=std::sin(angle);
                return Vec2{(p.x*c+p.y*s)/len,(-p.x*s+p.y*c)/len};
            };
            for(bool last:{false,true}) {
                const int ray=last ? tell.count-1 : 0,reply=last ? tell.echo.count-1 : 0;
                const Vec2 fast=local(ray,tell.primary().angleAt(ray));
                const Vec2 slow=local(tell.count+reply,tell.echo.angleAt(reply));
                require(std::abs(fast.x-slow.x)<.001f && std::abs(fast.y+slow.y)<.001f &&
                        std::abs(fast.y)>.03f,"The two live viaduct banks lost their mirrored feather arcs");
            }
            continue;
        }
        if(tell.patrol.district==4) {
            // Remove each nozzle's own offset and the shared fall. Samples
            // of a sine wave at equal phases obey the same second recurrence.
            const float age=frame*tick;
            const auto radius=[&](int i) {
                const auto path=tell.rayPath({},false,i);
                const float bend=std::min(age,path.curveTime);
                auto p=arm(i);
                p.x-=path.origin.x;
                p.y-=path.acceleration.y*bend*(age-.5f*bend);
                return std::hypot(p.x,p.y);
            };
            const float phaseStep=2.f*3.14159265f/(tell.count-1);
            const auto recurrence=[&](int i) {
                return radius(i-1)+radius(i+1)-2.f*std::cos(phaseStep)*radius(i);
            };
            require(std::abs(radius(0)-radius(tell.count-1))<.025f &&
                    radius(tell.count/2)>radius(0)*1.2f,"The sluice no longer sampled a complete flowing crest");
            for(int i=2;i<tell.count-1;++i)
                require(std::abs(recurrence(i)-recurrence(1))<.035f,"The live nozzle rounds left their shared sine wave");
            continue;
        }
        const int outerFold=tell.patrol.district==3 ? 3 : tell.patrol.district==5 ? 6 : 2;
        const int innerFold=tell.patrol.district==ExtraSector ? 2 : 3;
        for(bool echo:{false,true}) {
            const int fold=echo ? innerFold : outerFold;
            const int start=echo ? tell.count : 0,count=echo ? tell.echo.count : tell.count;
            require(count%fold==0,"A lobe lost its matching spoke in the adjacent sector");
            const float turn=2.f*3.14159265f/fold,c=std::cos(turn),s=std::sin(turn);
            for(int i=0;i<count;++i) {
                const Vec2 p=arm(start+i),q=arm(start+(i+count/fold)%count);
                require(std::hypot(p.x*c-p.y*s-q.x,p.x*s+p.y*c-q.y)<.025f,
                        "Live patrol rounds lost the rotational symmetry of the locked figure");
            }
            if(tell.patrol.district!=ExtraSector) continue;
            // Fit the two semiaxes from real positions, then check every
            // other point against x²/a² + y²/b² = 1 in that moving frame.
            const Vec2 tip=arm(start),nearMinor=arm(start+count/4);
            const float major=std::hypot(tip.x,tip.y),ux=tip.x/major,uy=tip.y/major;
            const float majorTerm=(nearMinor.x*ux+nearMinor.y*uy)/major;
            const float minor=std::abs(-nearMinor.x*uy+nearMinor.y*ux)/std::sqrt(1.f-majorTerm*majorTerm);
            require(major>1.4f*minor,"The observatory's orbital path collapsed into a circle");
            for(int i=0;i<count;++i) {
                const Vec2 p=arm(start+i);
                const float x=(p.x*ux+p.y*uy)/major,y=(-p.x*uy+p.y*ux)/minor;
                require(std::abs(x*x+y*y-1.f)<.001f,"A live road projectile left its advancing ellipse");
            }
        }
        if(tell.patrol.district==ExtraSector) {
            const auto p=arm(0),q=arm(tell.count);
            require(std::abs(p.x*q.x+p.y*q.y)<.001f*std::hypot(p.x,p.y)*std::hypot(q.x,q.y),
                    "The two observatory ellipses lost their right angle during precession");
        }
    }
}

// Watch the actual opening pass with every escort present. Only rounds
// owned by the featured relay qualify, including its slower return bank.
inline int framedPatrolFrames(int sector,Difficulty difficulty) {
    Game game;
    game.difficulty=difficulty;
    if(sector==ExtraSector) {
        Input extra,confirm;
        extra.menu.openExtra=true;
        confirm.start=true;
        game.update(tick,extra);
        game.update(tick,confirm);
    } else game.startPractice(sector);
    int rounds=0,flightFrames=0,run=0,longest=0;
    std::uint32_t relay=0;
    for(int frame=0;frame<60*16 && flightFrames<70;++frame) {
        Input input;
        input.advance=game.screen==Screen::Prologue && frame%3<2;
        game.player.invulnerable=2.f;
        game.update(tick,input);
        for(const auto& e:game.enemies)
            if(e.opensInboard && e.volley==0 && e.tell.pattern==AttackPattern::Ring) {
                relay=e.relayId;
                rounds=e.tell.count+e.tell.echo.count;
            }
        if(!relay) continue;
        int observed=0;
        float left=game.fieldWidth,right=0.f,top=FieldHeight,bottom=0.f;
        bool fits=true;
        for(const auto& b:game.bullets) if(b.relayId==relay) {
            ++observed;
            left=std::min(left,b.pos.x); right=std::max(right,b.pos.x);
            top=std::min(top,b.pos.y); bottom=std::max(bottom,b.pos.y);
            fits &= b.pos.x-b.radius>=10.f && b.pos.x+b.radius<=game.fieldWidth-10.f &&
                    b.pos.y-b.radius>=14.f && b.pos.y+b.radius<=FieldHeight-14.f;
        }
        if(!observed && !flightFrames) continue;
        ++flightFrames;
        run=fits && observed==rounds && right-left>=150.f && bottom-top>=130.f ? run+1 : 0;
        longest=std::max(longest,run);
    }
    return longest;
}

// Lock from both flanks at every rank. The second row samples the
// half steps of the first one, even when the budget was rounded.
inline void checkLancePairs() {
    for(int district=1;district<=ExtraSector;++district)
        for(auto rank:allDifficulties) for(int side:{-1,1}) {
            if(district==ExtraSector && rank!=Difficulty::Ultimate) continue;
            Game g=encounter(rank,EnemyKind::Lancer,district,1,0,480.f);
            auto& emitter=g.enemies.front();
            emitter.pos.x=emitter.origin.x=240.f+side*64.f;
            emitter.shotTimer=1.5f*tick;
            g.update(tick,{});
            const auto tell=g.enemies.front().tell;
            const auto blades=tell.primary(), pearls=tell.echo;
            require(tell.patrol.pairedLance && blades.count==pearls.count+1 &&
                    std::abs(blades.spacing*(blades.count-1)-.16f*(2+2*district))<.0001f,
                    "A paired lancer lost its authored opening or an answering pearl");
            for(int i=0;i<pearls.count;++i)
                require(std::abs(pearls.angleAt(i)-.5f*(blades.angleAt(i)+blades.angleAt(i+1)))<.0001f,
                        "A return did not leave halfway between its two neighbours");
            g.update(tick,{});
            const Vec2 source=g.enemies.front().pos;
            for(int frame=1;frame<=36;++frame) {
                if(frame>1) g.update(tick,{});
                if(frame!=1 && frame!=12 && frame!=36) continue;
                require(g.bullets.size()==size_t(blades.count+pearls.count),
                        "A lancer changed the size of a locked figure");
                for(int i=0;i<blades.count+pearls.count;++i) {
                    const bool echo=i>=blades.count;
                    const auto path=tell.rayPath(source,echo,echo ? i-blades.count : i);
                    const auto p=path.pointAt(frame*tick),q=g.bullets[i].pos;
                    require(std::hypot(path.origin.x-source.x,path.origin.y-source.y)<12.f &&
                            std::hypot(p.x-q.x,p.y-q.y)<.005f,
                            "A live patrol round left its indicated port or curve");
                }
            }
        }
}

inline void checkPatrolFigures() {
    for(int sector=1;sector<=ExtraSector;++sector) {
        const auto rank=sector==ExtraSector ? Difficulty::Ultimate : Difficulty::Normal;
        float cycle=0.f;
        for(int beat=0;beat<4;++beat) {
            auto game=encounter(rank,EnemyKind::Scout,sector,1,beat,480.f);
            auto& first=game.enemies.front();
            first.origin.x=first.pos.x=145.f;
            first.shotTimer=1.5f*tick;
            Enemy mirror=first;
            mirror.origin.x=mirror.pos.x=335.f;
            game.enemies.push_back(mirror);
            game.update(tick,{});
            const auto& left=game.enemies[0].tell;
            const auto& right=game.enemies[1].tell;
            const auto& wing=game.enemies.front();
            require(wing.flightBank*wing.flightVelocity.x<=0.f && std::abs(wing.flightBank)<.08f &&
                    std::abs(wing.flightBank+game.enemies[1].flightBank)<.0001f,
                    "Mirror escorts did not ease into opposing banks on approach");
            const float interval=left.interval/difficultyTuning(rank).volleyInterval;
            const int count=(beat+sector-1)%4;
            require(left.pattern==AttackPattern::Fan && left.interval==right.interval &&
                    std::abs(interval-((count==0 || count==3) ? 2.25f : 2.55f))<.001f,
                    "Two sister scouts lost the district's shared four-beat phrase");
            cycle+=interval;
        }
        require(std::abs(cycle-9.6f)<.001f,"The scout phrase changed the mean patrol tempo");
    }
    for(int sector:{3,5,ExtraSector})
        for(auto rank:{Difficulty::Normal,Difficulty::Ultimate})
            if(sector!=ExtraSector || rank==Difficulty::Ultimate)
                require(framedPatrolFrames(sector,rank)>=28,
                        "The first relay's fully opened figure was clipped too soon in the actual arena");
    for(int sector=1;sector<=ExtraSector;++sector) {
        Game game;
        if(sector==ExtraSector) {
            Input extra,confirm;
            extra.menu.openExtra=true;
            confirm.start=true;
            game.update(tick,extra);
            game.update(tick,confirm);
        } else game.startPractice(sector);
        bool witnessed=false;
        for(int frame=0;frame<60*15 && !witnessed;++frame) {
            Input input;
            input.advance=game.screen==Screen::Prologue && frame%3<2;
            game.player.invulnerable=2.f;
            game.update(tick,input);
            for(const auto& e:game.enemies) {
                const auto& tell=e.tell;
                if(tell.pattern!=AttackPattern::Fan && tell.pattern!=AttackPattern::Ring) continue;
                require(tell.patrol.district==sector && tell.patrol.pulse==e.volley,
                        "A district patrol lost the figure locked for this firing beat");
                const auto lead=tell.rayPath(e.pos,false,0);
                const auto middle=tell.rayPath(e.pos,false,tell.count/2);
                const auto last=tell.rayPath(e.pos,false,tell.count-1);
                const auto speed=[](const BarragePath& p){ return std::hypot(p.velocity.x,p.velocity.y); };
                if(sector==1 && e.kind==EnemyKind::Scout) {
                    require(speed(middle)>1.25f*speed(lead) && std::abs(speed(lead)-speed(last))<.01f,
                            "Signal wing lost its paired chevron and leading point");
                } else if(sector==2 && e.kind==EnemyKind::Lancer) {
                    const auto echo=tell.rayPath(e.pos,true,0);
                    require(lead.turnRate*echo.turnRate<0.f && lead.curveTime>.6f,
                            "Viaduct wings stopped banking in opposing arcs");
                } else if(sector==4 && e.kind==EnemyKind::Relay) {
                    require(last.origin.x-lead.origin.x>20.f && lead.acceleration.y>70.f,
                            "Floodgate valves lost their distinct outlets or falling crest");
                } else if((sector==3 || sector==5 || sector==ExtraSector) && e.kind==EnemyKind::Relay) {
                    int lobes=0;
                    for(int i=0;i<tell.count;++i) {
                        const float v=speed(tell.rayPath(e.pos,false,i));
                        if(v>speed(tell.rayPath(e.pos,false,(i+tell.count-1)%tell.count))+.001f &&
                           v>=speed(tell.rayPath(e.pos,false,(i+1)%tell.count))-.001f) ++lobes;
                    }
                    require(lobes==(sector==3 ? 3 : sector==5 ? 6 : 2),
                            "The spire, cathedral or observatory lost the silhouette of its relay pulse");
                } else continue;
                checkLivePatrolGeometry(game,e);
                witnessed=true;
                break;
            }
        }
        require(witnessed,"A road did not present its district's volley figure during the actual approach");
    }
}

inline void check() {
    checkPatrolFigures();
    checkLancePairs();
    warning_curve_tests::check();
    checkShiftingGate();
    checkSkyGalleries();
    constexpr std::array normalRoadCounts{26, 38, 40, 22, 35};
    for (int sector = 1; sector <= FinalSector; ++sector) {
        int previous = 0;
        for (Difficulty difficulty : allDifficulties) {
            const auto traffic = roadTraffic(sector, difficulty);
            const int current = traffic.total;
            require(current > previous && current <= 128, "District enemy population did not follow the five ranks");
            require(traffic.afterInterception > 0 && traffic.afterInterception < current,
                    "The interception removed one half of the road");
            require(traffic.wardens == (difficulty == Difficulty::Ultimate ? 2 : 0),
                    "Exclusive Warden patrol did not respect the district or difficulty");
            if (difficulty == Difficulty::Normal)
                require(current == normalRoadCounts[sector - 1], "Authored Normal road population changed");
            if (difficulty == Difficulty::Ultimate)
                require(current >= 75 && current >= 2 * normalRoadCounts[sector - 1] && traffic.peakVisible >= 15,
                        "Ultimate lost its sustained multi-wing approach");
            previous = current;
        }
    }

    const auto survey=roadTraffic(ExtraSector,Difficulty::Ultimate);
    require(survey.wardens>2 && survey.afterInterception>0,"Survey flights lost the paired outer guards");

    for (int beat : {0, 1}) {
        Game ward = encounter(Difficulty::Ultimate, EnemyKind::Warden, 3, 1, beat, 480.f);
        ward.enemies.front().origin = {76.f, -164.f};
        ward.enemies.front().age = 1.85f;
        AttackTell locked;
        for (int frame = 0; frame < 110 && ward.bullets.empty(); ++frame) {
            Input move;
            move.moveX = locked.count ? 1.f : 0.f;
            ward.update(tick, move);
            const auto& shown = ward.enemies.front().tell;
            if (shown.pattern == AttackPattern::None) continue;
            if (locked.count) require(locked.angle == shown.angle && locked.echo.angle == shown.echo.angle,
                                      "Warden tracked the pilot after committing");
            locked = shown;
        }
        require(locked.pattern == AttackPattern::Fan && (beat == 0 ?
                (locked.echo.count > 0 && locked.echo.angleAt(0) - locked.primary().angleAt(locked.count-1) > .40f) :
                (locked.echo.count == 0 && locked.kind == BulletKind::Orb && locked.speed < 230.f)),
                "Warden lost its central escape or slower sweeping response");
        require(ward.bullets.size() == static_cast<std::size_t>(locked.count + locked.echo.count) &&
                std::any_of(ward.events.begin(), ward.events.end(), [](const Event& event) {
                    return event.kind == EventKind::EnemyShot && event.enemyAttack == EnemyAttack::WardenSalvo;
                }), "Warden fired a different barrage from the lock or used the wrong firing cue");

        if (beat == 0) {
            ward.player.pos.x = ward.enemies.front().pos.x;
            ward.phaseBreak = .4f; // An escort has no guardian immunity, even during a phase break.
            Input bomb;
            bomb.bomb = true;
            ward.update(tick, bomb);
            require(ward.enemies.empty() && ward.pickups.size() == 1 && ward.player.score == 650 &&
                    ward.finale == 0.f && !ward.midbossCleared(), "Warden defeat did not behave as an armored road target");
        } else {
            ward.withdrawing = true;
            for (int frame = 0; frame < 90 && !ward.enemies.empty(); ++frame) {
                ward.update(tick, {});
                require(std::none_of(ward.events.begin(), ward.events.end(), [](const Event& event) {
                    return event.kind == EventKind::EnemyShot;
                }), "A withdrawing Warden kept attacking");
            }
            require(ward.enemies.empty() && ward.pickups.empty() && ward.player.score == 0,
                    "Warden failed to withdraw cleanly");
        }
    }

    for (EnemyKind kind : {EnemyKind::Relay, EnemyKind::Midboss, EnemyKind::Boss}) {
        int previousCount = 0;
        float previousSpeed = 0.f, previousInterval = 100.f, previousWarning = 100.f;
        for (Difficulty difficulty : allDifficulties) {
            Game game = encounter(difficulty, kind, kind == EnemyKind::Boss ? 5 : 3, 2, 0, 480.f);
            if(kind==EnemyKind::Midboss) {
                game.bossPhase=0;
                game.midbossPhase=2;
                game.sectorTime=MidbossTime+1.f;
            }
            AttackTell tell;
            for (int frame = 0; frame < 110 && game.bullets.empty(); ++frame) {
                game.update(tick, {});
                if (game.enemies.front().tell.pattern != AttackPattern::None) tell = game.enemies.front().tell;
            }
            const int count = tell.count + tell.echo.count;
            require(tell.pattern == AttackPattern::Ring && count > previousCount &&
                    tell.speed > previousSpeed && tell.interval < previousInterval && tell.duration < previousWarning,
                    "Road, midboss or guardian barrage lost its density, speed, cadence or warning progression");
            require(game.bullets.size() == static_cast<std::size_t>(count+tell.curtain.count()+tell.crossfire.count()), "Displayed density differs from live fire");
            const bool extraBanks=difficulty==Difficulty::Ultimate && kind!=EnemyKind::Relay;
            require((tell.crossfire.count()>0)==extraBanks &&
                    std::count_if(game.bullets.begin(),game.bullets.end(),[](const auto& b){ return b.crossfireRound && b.guardianRound; })==tell.crossfire.count(),
                    "Intersecting banks appeared at the wrong rank or failed to follow their warning");
            int index = 0;
            for (bool echo : {false,true}) {
                const auto bank=echo ? tell.echo : tell.primary();
                for (int i = 0; i < bank.count; ++i) {
                    const Vec2 v = game.bullets[index++].velocity;
                    const auto launch=tell.rayPath(game.enemies.front().pos,echo,i);
                    const auto expected=launch.velocityAt(tick);
                    require(std::abs(v.x - expected.x) < .01f && std::abs(v.y - expected.y) < .01f,
                            "A difficulty-adjusted spoke diverged from its warning");
                }
            }
            if (kind == EnemyKind::Boss && difficulty == Difficulty::Normal)
                require(count > 53 && tell.speed > 199.f && tell.interval > 1.f &&
                        tell.interval < 1.5f && tell.duration == .40f,
                        "The second bar did not intensify the authored spiral while preserving its warning");
            previousCount = count;
            previousSpeed = tell.speed;
            previousInterval = tell.interval;
            previousWarning = tell.duration;
        }
    }

    for (Difficulty difficulty : allDifficulties) {
        auto grouped = encounter(difficulty, EnemyKind::Boss, 5, 4, 3, 480.f);
        for (int frame = 0; frame < 100 && grouped.enemies.front().tell.pattern == AttackPattern::None; ++frame)
            grouped.update(tick, {});
        const auto& fan = grouped.enemies.front().tell;
        require(fan.pattern == AttackPattern::Fan && fan.echo.count > 0, "Final guardian lost its interlocking fans");
        for (const auto bank : {fan.primary(), fan.echo}) {
            require(bank.count % (2 * bank.group.size) == 0 &&
                    bank.angleAt(bank.count/2) - bank.angleAt(bank.count/2 - 1) > bank.group.centreGap,
                    "Graduated fan lost complete groups or sealed its central aisle");
        }
        for (float width : {360.f, 795.f, 1680.f}) {
            for (int sector : {4, 5}) {
                for (float x : {11.f, width * .5f, width - 11.f}) {
                    Game game = encounter(difficulty, EnemyKind::Boss, sector, sector == 5 ? 4 : 2, 2, width);
                    game.player.pos = {x, 20.f};
                    int warningFrames = 0;
                    float gate = 0.f;
                    bool fired = false;
                    for (int frame = 0; frame < 110; ++frame) {
                        Input move;
                        move.focus = true;
                        if (warningFrames >= 15)
                            move.moveX = std::clamp((gate-game.player.pos.x)/(tick*PlayerFocusSpeed), -1.f, 1.f);
                        game.update(tick, move);
                        fired |= !game.bullets.empty();
                        const auto& tell = game.enemies.front().tell;
                        if (tell.pattern == AttackPattern::Curtain) {
                            require(warningFrames == 0 || tell.gateX == gate, "Marked lane followed the pilot");
                            ++warningFrames;
                            gate = tell.gateX;
                        }
                        require(game.player.lives == 3 && game.player.deathbombTime == 0.f,
                                "Focused pilot could not dodge a gate after a quarter-second reaction");
                    }
                    require(warningFrames >= 40 && fired, "Gate omitted its warning or live rows");
                }
            }
        }
    }
}

} // namespace neon::difficulty_combat_tests
