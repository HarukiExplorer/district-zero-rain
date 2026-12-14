#pragma once

#include "FlightLayout.hpp"
#include "Menu.hpp"
#include "Music.hpp"

#include <cmath>
#include <stdexcept>

namespace neon::test_flight_checks {
inline void check() {
    const auto expect=[](bool ok,const char* reason) { if(!ok) throw std::runtime_error(reason); };
    constexpr float dt=1.f/60.f;
    constexpr Input confirm{.start=true},trial{.menu={.training=true}},back{.menu={.back=true}};
    for(auto [w,h]:{std::pair{1280,720},std::pair{540,720},std::pair{899,720},std::pair{900,720},std::pair{1920,810}}) {
        const auto view=titleViewport(w,h);
        const HangarLayout hangar(w/view.scale);
        const auto button=hangar.test();
        const int x=std::lround(view.x+(button.x+button.width*.5f)*view.scale);
        const int y=std::lround(view.y+(button.y+button.height*.5f)*view.scale);
        expect(menuAt(Screen::PilotSelect,x,y,w,h)==MenuCommand::OpenTestFlight &&
               hangar.back().x+hangar.back().width+14<=button.x &&
               button.x+button.width+14<=hangar.launch().x,
               "Flight test button overlaps another command");
    }
    for(Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) for(bool automatic:{false,true}) {
        Game g(417);
        g.pilot=pilot;
        g.settings.set(Setting::AutoShot,automatic);
        g.update(dt,confirm); g.update(dt,{}); g.update(dt,confirm);
        expect(g.screen==Screen::PilotSelect,"Did not reach the pilot deck");
        g.update(dt,trial);
        expect(g.screen==Screen::Playing && g.practice && g.training.testing() &&
               !g.canRestartPractice() && launchCanopyProgress(g)==1.f &&
               music::selectedTrack(g)==music::CelticDanmaku,"Flight test changed tracks or opened the story");
        const Input slow{.fire=!automatic,.focus=true}, normal{.fire=!automatic};
        int number=0,last=-1;
        for(int f=1;f<=285;++f) {
            g.update(dt,slow);
            if(g.testFlight.released==number) continue;
            expect(++number==g.testFlight.released && (last<0?f==132:f-last==15),
                   "Range did not release three pairs to the pulse of its lamps");
            expect(g.bullets.size()==2*number,"Range released an unexpected shot");
            for(int n=0;n<2;++n) {
                const auto& round=g.bullets[g.bullets.size()-2+n];
                expect(round.pos.x==g.testFlight.outlet(g.fieldWidth,n?1:-1) &&
                       round.velocity.x==0.f && std::abs(round.pos.y-round.velocity.y*dt)<.001f,
                       "Unmarked round in the firing range");
            }
            last=f;
        }
        expect(number==3 && g.player.grazes==6 && g.player.wingsReady &&
               g.testFlight.volleys==0 && g.testFlight.destroyed>0 && g.pickups.empty(),
               "The central lane did not teach three grazes and a held shot");
        g.update(dt,normal);
        expect(g.testFlight.volleys==1 && !g.player.wingsReady,"Range did not fire a real wing volley");
        g.update(dt,{.bomb=true});
        expect(g.testFlight.ready() && g.testFlight.salute>0 && !g.bombsInFlight.empty() &&
               g.bombsInFlight.front().pilot==pilot && g.player.bombs==0,
               "Wrong pilot bomb, missing feedback or instant reload");
        for(int i=0;i<185;++i)g.update(dt,{});
        expect(g.player.bombs==1 && g.testFlight.bombs==1 && g.testFlight.centre(g.fieldWidth)>g.player.pos.x &&
               g.player.score==0 && g.recordScore()==0 && g.journal.empty() && !g.canReview(),
               "Test range lost the next lane or leaked into the record");
        g.update(dt,back);
        expect(g.screen==Screen::PilotSelect && !g.training.active() && !g.practice &&
               g.player.grazes==0 && g.pilot==pilot && g.settings.get(Setting::AutoShot)==int(automatic),
               "Test flight altered the story selection");
        g.update(dt,confirm);
        expect(g.screen==Screen::Prologue,"Returning from the range skipped the prologue");
    }
    for(int mode=0;mode<4;++mode) {
        Game g(19);
        g.pilot=Pilot::Shion;
        g.difficulty=Difficulty::Hard;
        if(!mode) g.update(dt,trial);
        else if(mode==1) g.update(dt,{.menu={.openExtra=true}});
        else {
            g.update(dt,{.menu={.openPractice=true}});
            g.update(dt,{.menu={.practiceStage=mode==2?ExtraSector:3,.practiceStart=PracticeStart::Guardian,
                                .practiceBarStep=1}});
            if(mode==3)g.update(dt,confirm);
        }
        expect(g.screen==Screen::PilotSelect,"Wrong deck before testing");
        const auto selection=g.practicePlan;
        const auto district=g.practiceSector;
        const auto level=g.difficulty;
        const auto extra=g.extra;
        const auto practice=g.practice;
        const auto training=g.training.lesson;
        g.update(dt,trial);
        for(int i=0;i<120;++i)g.update(dt,{});
        g.player.pos.x=g.testFlight.outlet(g.fieldWidth,-1);
        for(int i=0;i<158;++i)g.update(dt,{});
        expect(g.player.lives==Player{}.lives && g.player.invulnerable>0 && !g.canReview() &&
               g.training.testing(),"A missed graze spent a life or entered replay");
        g.update(dt,{.pause=true});
        expect(g.screen==Screen::Paused,"Test flight did not pause");
        g.update(dt,back);
        expect(g.screen==Screen::PilotSelect && g.extra==extra && g.practice==practice &&
               g.practiceSector==district && g.practicePlan==selection && g.pilot==Pilot::Shion &&
               g.training.lesson==training && g.difficulty==level && g.campaignDifficulty()==Difficulty::Hard,
               "Range did not restore the pilot, course, difficulty and selected bar");
        g.update(dt,confirm);
        if(!mode)expect(g.training.lesson==Lesson::Receiver,"Flight school no longer starts");
        else if(mode==1)expect(g.screen==Screen::Prologue && g.extra,"Extra story no longer starts");
        else expect(g.bossPhase==selection.firstBar && g.sector==district && g.practice,
                    "Practice started on a different bar");
    }
}
} // namespace neon::test_flight_checks
