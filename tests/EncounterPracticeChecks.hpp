#pragma once

#include "Game.hpp"
#include "Menu.hpp"
#include "Music.hpp"

#include <algorithm>
#include <stdexcept>

namespace neon::encounter_practice_tests {

inline void check() {
    constexpr float dt=1.f/60.f;
    const Input open{.menu={.openPractice=true}},confirm{.start=true},pause{.pause=true},back{.menu={.back=true}};
    const Input step{.menu={.practiceBarStep=1}};
    const auto require=[](bool ok,const char* message){ if(!ok) throw std::runtime_error(message); };
    for(int district=1;district<=ExtraSector;++district) {
        const bool extra=district==ExtraSector;
        for(const bool intercept:{true,false}) {
            const auto& target=intercept?midbossFor(district):bossFor(district);
            for(int bar=1;bar<=target.phases;++bar) {
                Game g;
                g.difficulty=Difficulty::Hard;
                g.pilot=Pilot::Kohaku;
                g.update(dt,open);
                for(int i=1;i<district;++i) g.update(dt,{.menu={.direction=1}});
                g.update(dt,{.menu={.horizontal=1}});
                if(!intercept) g.update(dt,{.menu={.horizontal=1}});
                for(int i=1;i<bar;++i) g.update(dt,step);
                if(bar==target.phases) g.update(dt,step);
                const auto plan=g.practicePlan;
                require(plan.firstBar==bar && plan.interceptor()==intercept && g.practiceSector==district,
                        "The selected practice bar or district drifted");
                g.update(dt,confirm);
                g.update(dt,{});
                if(extra) {
                    require(g.screen==Screen::PilotSelect,"Extra practice displayed a difficulty selector");
                    g.update(dt,back);
                    require(g.screen==Screen::PracticeSelect && g.practicePlan==plan,"Extra roster forgot the starting bar");
                } else require(g.screen==Screen::DifficultySelect,"A district skipped difficulty selection");
                g.update(dt,confirm);
                g.update(dt,{});
                require(g.screen==Screen::PilotSelect,"Practice did not open the roster");
                g.update(dt,confirm);
                const auto ready=[&] {
                    require(g.screen==Screen::Playing && g.practice && g.sector==district && g.extra==extra &&
                            g.difficulty==(extra?Difficulty::Ultimate:Difficulty::Hard) &&
                            g.pilot==Pilot::Kohaku && g.player.power==(extra?4:intercept?2:3) &&
                            g.player.lives==3 && g.player.bombs==3 && g.phaseSeal.attempted==1 && g.recordScore()==0,
                            "Encounter did not start with practice stock or used the wrong rank");
                    require(g.midbossPhase==(intercept?bar:0) && g.bossPhase==(intercept?0:bar) &&
                            g.enemies.size()==1 && g.enemies.front().hp==target.phaseHp(bar) &&
                            g.enemies.front().hp==g.enemies.front().maxHp && !g.enemies.front().techniqueActive &&
                            g.enemies.front().kind==(intercept?EnemyKind::Midboss:EnemyKind::Boss),
                            "Practice spawned the wrong encounter, bar or HP");
                };
                ready();
                const auto approach=g.enemies.front().pos;
                require(g.bossIntro.active() && approach.y>=-80.f && approach.y<0.f &&
                        g.bossIntro.cameraBlend()==0.f && g.bossIntro.bossVisibility()>.99f,
                        "Rehearsal did not begin at the edge of the field");
                g.update(dt,pause);
                g.update(dt,{.menu={.restartPractice=true}});
                ready();
                require(g.enemies.front().pos.x==approach.x && g.enemies.front().pos.y==approach.y,
                        "The retry did not repeat the same approach");
                int ticks=0;
                while(g.bossIntro.active() && ticks<40) {
                    const auto previous=g.enemies.front().pos;
                    g.update(dt,{.fire=true});
                    const auto current=g.enemies.front().pos;
                    require(current.y>=previous.y && current.y-previous.y<24.f &&
                            current.x==previous.x && g.shots.empty() && g.bullets.empty(),
                            "A ship jumped or fired during the approach");
                    ++ticks;
                }
                require(!g.bossIntro.active() && ticks>=24 && ticks<=27 &&
                        g.phaseBreak>.68f && g.phaseBreak<=PracticeGuard &&
                        g.player.invulnerable==g.phaseBreak,"The rehearsal lost its control or shield window");
                const auto last=g.enemies.front().pos;
                g.update(dt,{.fire=true});
                const auto& banked=g.enemies.front();
                require(banked.flightBank*banked.flightVelocity.x<=0.f && std::abs(banked.flightBank)<.011f,
                        "The arriving hull banked against its motion or rolled too fast");
                require(!g.shots.empty() && std::abs(last.x-g.enemies.front().pos.x)<3.f,
                        "First controllable practice tick lost the shot or teleported the emitter");
                for(int f=0;f<660 && g.bullets.empty();++f) g.update(dt,{});
                require(!g.bullets.empty(),"The chosen bar has no ordinary barrage");
                auto& enemy=g.enemies.front();
                g.shots.insert(g.shots.end(),(enemy.maxHp+1)/2,PlayerShot{enemy.pos,{}});
                g.update(dt,{});
                const auto expected=encounterTechnique(district,bar,0,intercept);
                require(enemy.techniqueActive && std::any_of(g.events.begin(),g.events.end(),[&](const Event& e) {
                    return e.kind==EventKind::TechniqueShift && e.signature==expected && e.bossPhase==bar;
                }),"Half HP did not announce the chosen bar's technique");
                g.shots.insert(g.shots.end(),enemy.hp+4,PlayerShot{enemy.pos,{}});
                g.update(dt,{});
                require(g.phaseSeal.taken==1 && g.phaseSeal.newDecodes==1 && g.recordScore()==0,
                        "Practice counted skipped bars as earned seals");
                const auto& marks=g.encounters.marks(district,g.difficulty,intercept);
                require(marks.grade(bar)==BarGrade::Rehearsed && marks.cleared==EncounterMarks::bit(bar) &&
                        marks.decodedCount()==1 && !marks.inFlight &&
                        !g.encounters.marks(district,g.difficulty,!intercept).cleared,
                        "Practice recorded the wrong phase, encounter or kind of flight");
                if(bar<target.phases) {
                    require((intercept?g.midbossPhase:g.bossPhase)==bar+1 && g.phaseSeal.attempted==2,
                            "Starting partway through an encounter skipped the next bar");
                    g.update(dt,pause);
                } else {
                    for(int f=0;f<660 && g.screen==Screen::Playing;++f) {
                        g.update(dt,{});
                        require(g.enemies.size()<=1 && g.bullets.empty(),"Road formations interrupted a practice exit");
                    }
                    require(g.screen==Screen::PracticeClear && g.recordScore()==0,"A direct interception resumed the campaign");
                    g.update(dt,confirm);
                    ready();
                    g.update(dt,pause);
                }
                g.update(dt,back);
                require(g.encounters.marks(district,g.difficulty,intercept).grade(bar)==BarGrade::Rehearsed,
                        "The practice selector forgot the last seal");
                require(g.screen==Screen::PracticeSelect && g.practiceSector==district && g.practicePlan==plan &&
                        g.difficulty==Difficulty::Hard && !g.extra,"Leaving practice lost the course or changed campaign difficulty");
            }
        }
    }
    for(auto [w,h]:{std::pair{540,720},std::pair{1280,720},std::pair{1920,810}}) {
        const auto hit=[&](Screen screen,MenuButton b,bool enabled){
            auto v=screen==Screen::Paused?pauseViewport(w,h):practiceViewport(w,h);
            return menuAt(screen,int(v.x+(b.x+b.width*.5f)*v.scale),int(v.y+(b.y+b.height*.5f)*v.scale),
                          w,h,true,false,0,false,false,enabled,enabled);
        };
        require(hit(Screen::PracticeSelect,practiceRow(ExtraSector),true)==MenuCommand::PracticeExtra &&
                hit(Screen::PracticeSelect,InterceptButton,true)==MenuCommand::PracticeIntercept &&
                hit(Screen::PracticeSelect,NextBarButton,true)==MenuCommand::NextBar &&
                hit(Screen::PracticeSelect,PreviousBarButton,false)==MenuCommand::None &&
                hit(Screen::Paused,RestartPracticeButton,true)==MenuCommand::RestartPractice &&
                hit(Screen::Paused,RestartPracticeButton,false)==MenuCommand::None,"Practice controls lost pointer alignment");
    }
}

} // namespace neon::encounter_practice_tests
