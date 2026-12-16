#pragma once

#include "Game.hpp"
#include "Menu.hpp"
#include "Music.hpp"
#include "FlightLayout.hpp"

#include <algorithm>
#include <stdexcept>

namespace neon::encounter_practice_tests {

inline void check() {
    constexpr float dt=1.f/60.f;
    const Input open{.menu={.openPractice=true}},confirm{.start=true},pause{.pause=true},back{.menu={.back=true}};
    const Input step{.menu={.practiceBarStep=1}};
    for(bool extra:{false,true}) {
        Game flight;
        flight.extra=extra;
        int seen=0;
        for(int d=extra?ExtraSector:1;d<=(extra?ExtraSector:FinalSector);++d)
            for(bool mid:{true,false}) {
                const auto& enemy=mid?midbossFor(d):bossFor(d);
                for(int n=1;n<=enemy.phases;++n) {
                    const int index=flight.stationBar(d,mid,n);
                    if(index!=seen++ || flight.phaseSeal.mark(index)!=PhaseSeal::Mark::Blank)
                        throw std::runtime_error("A district stamp overlapped a previous fight");
                    flight.phaseSeal.begin();
                    const bool clean=(n%2)==1;
                    flight.phaseSeal.eligible=clean;
                    flight.phaseSeal.finish(d,n,Difficulty::Hard);
                    if(flight.phaseSeal.mark(index)!=(clean?PhaseSeal::Mark::Decoded:PhaseSeal::Mark::Broken))
                        throw std::runtime_error("The ledger did not match its clean-clear bonus");
                }
            }
        if(seen!=PilotRecord::total(extra)) throw std::runtime_error("The route left gaps in the flight ledger");
    }
    const auto require=[](bool ok,const char* message){ if(!ok) throw std::runtime_error(message); };
    for(int district=1;district<=ExtraSector;++district) {
        const bool extra=district==ExtraSector;
        const int full=midbossFor(district).phases+bossFor(district).phases;
        require(PracticePlan{}.sealGoal(district)==full,"Full practice omitted an encounter from its goal");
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
                require(plan.sealGoal(district)==target.phases-bar+1,"The ticket counted bars outside the rehearsal");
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
                    require(g.practiceSealGoal()==target.phases-bar+1,"The cockpit and the ticket used different goals");
                    require(g.screen==Screen::Playing && g.practice && g.sector==district && g.extra==extra &&
                            g.difficulty==(extra?Difficulty::Ultimate:Difficulty::Hard) &&
                            g.pilot==Pilot::Kohaku && g.player.power==(extra?4:intercept?2:3) &&
                            g.player.lives==3 && g.player.bombs==3 && g.phaseSeal.attempted==1 && g.recordScore()==0,
                            "Encounter did not start with practice stock or used the wrong rank");
                    const auto dial=routeDial(g);
                    require(!dial.fromRoad && dial.stop==(intercept?RouteDial::Intercept:RouteDial::Guardian) &&
                            dial.progress==(intercept?dial.interception:1.f),"Practice marked a skipped station");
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
                require(g.practicePlan.sealGoal(district)==plan.sealGoal(district),
                        "Starting the next bar moved the practice goal");
                require(g.phaseSeal.taken==1 && g.phaseSeal.newDecodes==1 && g.recordScore()==0,
                        "Practice counted skipped bars as earned seals");
                for(bool mid:{true,false}) {
                    const auto& craft=mid?midbossFor(district):bossFor(district);
                    for(int slot=1;slot<=craft.phases;++slot) {
                        const auto mark=g.phaseSeal.mark(g.stationBar(district,mid,slot));
                        const bool current=mid==intercept && slot==bar;
                        const bool started=mid==intercept && slot==bar+1;
                        require(mark==(current?PhaseSeal::Mark::Decoded:started?PhaseSeal::Mark::Broken:PhaseSeal::Mark::Blank),
                                "Partial practice stamped a skipped bar or moved the seal to the other encounter");
                    }
                }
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
                    require(g.phaseSeal.taken==g.practiceSealGoal(),
                            "A clean final bar did not complete a one-bar ticket");
                    const auto follow=g.nextPractice();
                    require(bool(follow)==(intercept || district<FinalSector),"Wrong final practice stop");
                    auto carry=g;
                    carry.update(dt,{.menu={.nextPractice=true}});
                    if(follow) {
                        const int to=intercept?district:district+1;
                        const auto kind=intercept?PracticeStart::Guardian:PracticeStart::Midboss;
                        require(carry.screen==Screen::Playing && carry.sector==to && carry.practiceSector==to &&
                                carry.practicePlan==PracticePlan{kind,1} && carry.practice && carry.extra==extra &&
                                carry.pilot==g.pilot && carry.difficulty==g.difficulty && carry.player.score==0 &&
                                carry.bests==g.bests && carry.encounters==g.encounters &&
                                (intercept?carry.bossPhase:carry.midbossPhase)==1,
                                "Next practice stop lost the pilot, records or route");
                        carry.update(dt,pause);
                        carry.update(dt,back);
                        require(carry.difficulty==Difficulty::Hard && carry.practiceSector==to &&
                                carry.practicePlan==PracticePlan{kind,1},"Leaving a continued practice changed campaign difficulty");
                    } else require(carry.screen==Screen::PracticeClear,"A hidden button crossed into Extra");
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
    for(int district=1;district<=ExtraSector;++district) {
        Game run;
        run.pilot=Pilot::Shion;
        run.startPractice(district);
        require(run.practiceSealGoal()==midbossFor(district).phases+bossFor(district).phases,
                "The cockpit skipped part of a full district");
        const Input following{.menu={.nextPractice=true}};
        for(auto screen:{Screen::Paused,Screen::GameOver}) {
            run.screen=screen;
            run.update(dt,following);
            require(!run.nextPractice() && run.screen==screen,"The next practice input skipped a pause or loss");
        }
        run.screen=Screen::PracticeClear;
        run.training.lesson=Lesson::Complete;
        require(!run.nextPractice(),"The school certificate offered a hidden practice jump");
        run.training.lesson=Lesson::Off;
        run.update(dt,following);
        if(district<FinalSector) {
            require(run.sector==district+1 && run.practice && !run.extra && run.pilot==Pilot::Shion &&
                    !run.practicePlan.direct() && run.screen==Screen::Playing && run.player.score==0,
                    "Practice did not start at the road in the next district");
        } else require(run.screen==Screen::PracticeClear && !run.nextPractice(),"Practice crossed its final stop");
    }
    for(auto [w,h]:{std::pair{360,800},std::pair{540,720},std::pair{1280,720},std::pair{1920,810}}) {
        const auto approach=[&](Screen screen,bool active) {
            const auto view=practiceViewport(w,h);
            const auto& b=NextPracticeButton;
            return menuAt(screen,int(view.x+(b.x+b.width*.5f)*view.scale),
                          int(view.y+(b.y+b.height*.5f)*view.scale),w,h,true,false,0,false,false,false,
                          false,false,false,false,{.nextPractice=active});
        };
        require(approach(Screen::PracticeClear,true)==MenuCommand::NextPractice &&
                approach(Screen::PracticeClear,false)==MenuCommand::None &&
                approach(Screen::GameOver,true)==MenuCommand::None,"Next practice button hit the wrong results");
        const auto hit=[&](Screen screen,MenuButton b,bool enabled){
            auto v=screen==Screen::Paused?pauseViewport(w,h):practiceLayout(w,h).view;
            return menuAt(screen,int(v.x+(b.x+b.width*.5f)*v.scale),int(v.y+(b.y+b.height*.5f)*v.scale),
                          w,h,true,false,0,false,false,enabled,enabled,false,false,false,{.practiceBars=3});
        };
        // Pick a different district, a boss and its last bar using
        // only buttons. A second click on the same name must be harmless.
        Game picked;
        picked.update(dt,open);
        const auto click=[&](MenuButton b) {
            const auto view=practiceLayout(w,h).view;
            const int n=picked.practicePlan.barCount(picked.practiceSector);
            const auto button=menuAt(picked.screen,int(view.x+(b.x+b.width*.5f)*view.scale),
                                     int(view.y+(b.y+b.height*.5f)*view.scale),w,h,true,true,0,false,false,
                                     picked.practicePlan.direct(),false,false,false,false,{.practiceBars=n,.practiceFirstBar=picked.practicePlan.firstBar});
            Input press;
            choosePracticeRow(press.menu,button,picked.practiceSector);
            if(button==MenuCommand::PracticeGuardian) press.menu.practiceStart=PracticeStart::Guardian;
            press.menu.practiceBar=practiceBarFor(button);
            press.start=button==MenuCommand::Launch;
            picked.update(dt,press);
            picked.update(dt,{});
        };
        click(practiceRow(ExtraSector));
        click(GuardianButton);
        const int last=bossFor(ExtraSector).phases;
        click(practiceLayout(w,h).view.compact?practiceKey(last,last):practiceLamp(last,last));
        click(practiceRow(ExtraSector));
        require(picked.screen==Screen::PracticeSelect && picked.practiceSector==ExtraSector &&
                picked.practicePlan==PracticePlan{PracticeStart::Guardian,last},"The practice ticket changed under the cursor");
        click(PracticeConfirmButton);
        require(picked.screen==Screen::PilotSelect,"The Extra practice lever did not go to the roster");
        picked.update(dt,back);
        click(practiceRow(2));
        require(picked.practicePlan.firstBar==1 && picked.practiceSector==2,"A new district inherited a pinned bar");
        click(PracticeConfirmButton);
        require(picked.screen==Screen::DifficultySelect,"The story practice lever skipped difficulty");
        require(hit(Screen::PracticeSelect,practiceRow(ExtraSector),true)==MenuCommand::PracticeExtra &&
                hit(Screen::PracticeSelect,InterceptButton,true)==MenuCommand::PracticeIntercept &&
                hit(Screen::PracticeSelect,barStepButton(3,true),true)==MenuCommand::NextBar &&
                hit(Screen::PracticeSelect,barStepButton(3,false),false)==MenuCommand::None &&
                hit(Screen::Paused,RestartPracticeButton,true)==MenuCommand::RestartPractice &&
                hit(Screen::Paused,RestartPracticeButton,false)==MenuCommand::None,"Practice controls lost pointer alignment");
    }
}

} // namespace neon::encounter_practice_tests
