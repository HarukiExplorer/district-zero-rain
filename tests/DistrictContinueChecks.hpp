#pragma once

#include "FlightRecord.hpp"
#include "Menu.hpp"

#include <sstream>
#include <stdexcept>

namespace neon::districtContinueChecks {

inline void check() {
    constexpr float step=1.f/60.f;
    const Input retry{.menu={.continueDistrict=true}}, confirm{.start=true}, back{.menu={.back=true}};
    const Input suspend{.menu={.suspend=true}}, accept{.menu={.secondChoice=false}}, cancel{.menu={.secondChoice=true}};
    const auto expect=[](bool ok,const char* why) { if(!ok) throw std::runtime_error(why); };
    const auto lose=[&](Game& g) {
        while(g.arrival>0.f) g.update(step,{});
        g.player.lives=1;
        g.player.bombs=0;
        g.player.invulnerable=0.f;
        g.bullets.push_back({g.player.pos,{},BulletKind::Orb,3.f});
        g.update(step,{});
        expect(g.screen==Screen::GameOver && g.canReview(),"District defeat did not keep the last contact");
    };
    for(int width:{540,922,1280,2560}) {
        const auto v=practiceViewport(width,720);
        const auto b=districtRetryButton(v.compact);
        const int x=int(v.x+v.scale*(b.x+b.width*.5f));
        const int y=int(v.y+v.scale*(b.y+b.height*.5f));
        const auto hit=[&](Screen page,bool allowed) {
            return menuAt(page,x,y,width,720,false,true,0,false,false,false,false,true,false,false,
                          {.continueDistrict=allowed});
        };
        expect(hit(Screen::GameOver,true)==MenuCommand::ContinueDistrict &&
               hit(Screen::GameOver,false)==MenuCommand::None && hit(Screen::Victory,true)==MenuCommand::None,
               "District retry was outside its drawn action");
    }

    for(int stage=2;stage<=FinalSector;++stage) for(Pilot pilot:{Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
        Game g(7320+stage);
        g.pilot=pilot;
        g.difficulty=Difficulty::Hard;
        g.screen=Screen::SectorClear;
        g.sector=stage-1;
        g.player.power=3;
        g.player.lives=pilot==Pilot::Shion?5:1;
        g.player.bombs=pilot==Pilot::Kohaku?5:0;
        g.player.score=70000;
        g.player.grazes=24;
        g.elapsed=73.f;
        g.story.carriageVoice=stage>2;
        g.story.gateLink=stage>4;
        g.report.previousBest=0;
        g.report.complete(g.bests,g.difficulty,g.sector,70000);
        g.update(step,suspend);
        const auto other=g.slotForSave();
        expect(other && !other->report.restarts,"Could not prepare a separate campaign bookmark");
        g.finishIntermission(false);
        g.intermission.slot=other;
        g.update(step,confirm);
        // Obtain another plot flag and several points in the district that
        // fails. A retry must replay that decision and cannot farm the score.
        g.player.score+=12345;
        g.story.carriageVoice=g.story.gateLink=true;
        g.player.power=4;
        g.player.grazes=50;
        lose(g);
        expect(g.canContinueDistrict() && g.ranked() && g.recordScore()==82345,
               "First loss must be eligible for a high score");
        FlightRecord book;
        book.capture(g,false,9,9);
        g.update(step,retry);
        expect(g.intermission.visible() && !g.intermission.pending() && g.slotForSave()==other &&
               g.intermissionPreview().nextSector==stage,"Retry consumed the unrelated bookmark");
        g.update(step,cancel);
        expect(!g.intermission.visible() && g.canReview() && g.player.score==82345,"Cancel changed the lost flight");
        g.update(step,retry);
        g.update(step,back);
        expect(g.screen==Screen::GameOver && !g.intermission.visible(),"Escape did not cancel the district restart");

        for(int attempt=1;attempt<=2;++attempt) {
            g.update(step,retry);
            g.update(step,attempt==1?accept:confirm);
            expect(g.screen==Screen::Playing && !g.practice && !g.extra && !g.ranked() && !g.canReview() &&
                   g.report.restarts==attempt && g.arrival>0 && g.sector==stage && g.player.score==70000 &&
                   g.pilot==pilot && g.difficulty==Difficulty::Hard && g.player.power==3 && g.player.grazes==24 &&
                   g.player.lives==(pilot==Pilot::Shion?5:3) && g.player.bombs==(pilot==Pilot::Kohaku?6:3) &&
                   g.story.carriageVoice==(stage>2) && g.story.gateLink==(stage>4) &&
                   g.sectorScore()==0 && g.elapsed==73.f && g.slotForSave()==other,
                   "Restart duplicated stock, progress or a decision made after the checkpoint");
            expect(g.bests.bestFor(g.difficulty)==82345,"A continued result overwrote the original flight");
            g.player.score=900000;
            if(attempt==1) lose(g);
        }
        while(g.arrival>0.f) g.update(step,{});
        g.departure=step;
        g.update(step,{});
        book.capture(g,false,9,9);
        expect(g.screen==Screen::SectorClear && !g.recordScore() && g.report.districts[stage-1].points==830000 &&
               !g.bests.district(g.difficulty,stage) && !book.district(g.difficulty,stage) &&
               book.bestFor(g.difficulty)==82345,"Unranked stage contaminated the record book");

        if(stage<FinalSector) {
            g.update(step,suspend);
            expect(g.intermission.second && g.intermission.slot==other,"Overwrite must still default to cancel");
            g.update(step,accept);
            book.capture(g,false,9,9);
            std::stringstream out;
            book.write(out);
            expect(out.str().find("intermission-v3 ")!=std::string::npos,"Older builds could misread the continue flag");
            const auto saved=FlightRecord::read(out);
            expect(saved==book && saved.suspended && saved.suspended->report.restarts==2,
                   "Continued flight did not survive a save");
            Game resumed;
            saved.restoreSelections(resumed);
            resumed.update(step,confirm);
            resumed.update(step,accept);
            resumed.finishIntermission(true);
            expect(!resumed.ranked() && !resumed.recordScore() && resumed.sector==stage+1 &&
                   resumed.report.restarts==2 && !resumed.intermission.slot,"A cold resume laundered the score");
            lose(resumed);
            resumed.update(step,confirm);
            expect(resumed.ranked() && resumed.sector==1 && resumed.bests.bestFor(Difficulty::Hard)==82345,
                   "New campaign inherited a continue or credited the failed score");
        } else {
            g.update(step,confirm);
            expect(g.epilogue && g.screen==Screen::Dialogue,"A continue blocked the final radio scene");
            g.screen=Screen::Victory;
            g.update(step,back);
            expect(g.screen==Screen::Title && g.ranked() && !g.report.restarts && g.slotForSave()==other &&
                   g.bests.bestFor(Difficulty::Hard)==82345,"Returning from a continued ending changed a record");
        }
    }
    for(int route=0;route<3;++route) {
        Game g;
        if(route==2) g.startPractice(4);
        g.extra=route==1;
        g.screen=Screen::GameOver;
        g.update(step,retry);
        expect(!g.intermission.visible() && !g.canContinueDistrict(),"An ineligible result offered story continuation");
    }
}

} // namespace neon::districtContinueChecks
