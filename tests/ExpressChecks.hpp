#pragma once

#include "FlightRecord.hpp"
#include "Menu.hpp"
#include "Music.hpp"

#include <sstream>
#include <stdexcept>

namespace neon::expressChecks {

inline void check() {
    constexpr float step=1.f/60.f;
    const auto expect=[](bool condition,const char* message) {
        if(!condition) throw std::runtime_error(message);
    };
    Input down,right,confirm,pause,back,express,restart,test;
    down.menu.direction=right.menu.horizontal=1;
    confirm.start=pause.pause=back.menu.back=express.menu.openExpress=true;
    restart.menu.restartPractice=test.menu.training=true;
    for(int width:{540,922,1280,2560}) {
        const auto click=[&](Screen page,MenuButton b) {
            const auto v=page==Screen::Title?titleViewport(width,720):practiceViewport(width,720);
            return menuAt(page,int(v.x+(b.x+b.width*.5f)*v.scale),int(v.y+(b.y+b.height*.5f)*v.scale),
                          width,720,true,false,0,false,false,false,true,true,false,false,{.express=true});
        };
        expect(click(Screen::Title,ExpressButton)==MenuCommand::OpenExpress &&
               click(Screen::PracticeClear,HitPracticeButton)==MenuCommand::OpenExpress &&
               click(Screen::PracticeClear,RetryButton)==MenuCommand::Launch &&
               click(Screen::PracticeClear,ResultReviewButton)==MenuCommand::OpenReview,
               "Express buttons disagree with the responsive menu");
    }

    const auto travel=[](double t) { return ExpressRun::travelBeyondApproach(t,14.,7.); };
    expect(travel(7.)==0. && travel(14.)==0. &&
           std::abs((travel(14.001)+travel(13.999))/.001)<.1,
           "Express track jumped where the radio camera would normally take over");
    double previous=0.;
    for(int frame=14*60;frame<91*60;++frame) {
        const double v=(travel((frame+1)/60.)-travel(frame/60.))*60.;
        expect(v>=90. && v<198. && v>=previous-.0001,"Express sealed the track or reversed at a split");
        previous=v;
    }

    Game g(991);
    g.difficulty=Difficulty::Savage;
    g.update(step,down);
    g.update(step,right);
    g.update(step,confirm);
    expect(g.screen==Screen::PilotSelect && g.express.selected(),"Express should not ask for a rank");
    g.update(step,down);
    g.update(step,test);
    expect(g.training.testing(),"Express should permit a test flight");
    g.update(step,back);
    expect(g.screen==Screen::PilotSelect && g.express.selected() && g.pilot==Pilot::Kohaku,
           "Test flight lost its return ticket");
    g.update(step,confirm);
    expect(g.express.flying() && g.practice && !g.extra && g.player.power==3 && g.difficulty==Difficulty::Hard &&
           g.campaignDifficulty()==Difficulty::Savage && music::selectedTrack(g)==music::Viaduct,
           "Express changed the campaign rank or started with the wrong equipment");
    for(int i=0;i<310;++i) g.update(step,{});
    g.update(step,pause);
    const auto beforePause=g.express.clock;
    for(int i=0;i<35;++i) g.update(step,{});
    expect(g.screen==Screen::Paused && g.express.clock==beforePause && g.canRestart() && !g.canRetryContact(),
           "Paused Express ran its clock or offered a rewind");
    g.update(step,restart);
    expect(g.express.clock==0 && g.express.flying() && g.player.score==0 &&
           g.campaignDifficulty()==Difficulty::Savage && !g.bests.express.best(g.pilot).score(),
           "Aborted Express leaked a split or lost the pilot preference");

    int active=0,missed=0,splits=0;
    for(int i=0;i<6600 && g.screen==Screen::Playing;++i) {
        const double now=g.express.clock;
        g.update(step,{});
        if(g.express.clock>now) ++active;
        expect(g.player.lives==3 && !g.midbossPhase && !g.bossPhase && !g.recordScore(),
               "Express applied story progress, extends or decremented lives");
        for(const auto& e:g.events) {
            if(e.kind==EventKind::PlayerHit) ++missed;
            if(e.kind==EventKind::ExpressSplit) {
                ++splits;
                expect(e.value==splits && active==1800*splits &&
                       g.express.result.splits[splits-1]==g.player.score,
                       "Express timing drifted or a split omitted points");
            }
        }
    }
    expect(g.screen==Screen::PracticeClear && active==5400 && splits==3 && missed>0 &&
           g.express.result.misses==missed && g.express.result.collected<3 && g.canReview() &&
           std::all_of(g.express.stamps.begin(),g.express.stamps.end(),[](int value){return value==-1 || value==1;}),
           "Express must play all 90 seconds even without input");
    const auto first=g.express.result;
    g.update(step,confirm);
    expect(g.screen==Screen::Playing && g.express.record==first && g.pilot==Pilot::Kohaku,
           "Quick retry switched pilots or dropped its reference run");

    // Isolate the fare table from steering and damage. The path sampled for
    // drawing must place all fifteen tickets in reach on the same simulation tick.
    int stamped=0;
    for(int i=0;i<5600 && g.screen==Screen::Playing;++i) {
        if(g.express.flying()) {
            g.player.invulnerable=100.f;
            g.player.pos=g.express.path(g.express.progress(),g.fieldWidth);
        }
        g.update(step,{});
        for(const auto& e:g.events) if(e.kind==EventKind::TicketStamped) {
            ++stamped;
            expect(e.value==3 && g.express.lastFare==1200*std::min(stamped,4),"Wrong gold fare");
        }
    }
    const auto best=g.express.result;
    expect(stamped==15 && best.gold==15 && !best.misses && best.score()>=82800 &&
           g.express.ticketPoints==64800 && g.express.newRecord() && g.bests.express.best(g.pilot)==best,
           "Clean Express lost a stamp, multiplier, bonus or best score");

    FlightRecord save;
    save.capture(g,false,8,9);
    std::stringstream file;
    save.write(file);
    file<<"express-v1 1 4000 100 999999 1 1 2 0\n"
        <<"express-v1 0 300 600 700 0 1 0 0\n"
        <<"express-v1 -1 300 600 700 2 2 1 1\n";
    auto copy=FlightRecord::read(file);
    copy.express.credit(Pilot::Kohaku,{{70000,70100,72000},2,2,0,0});
    expect(copy==save && copy.express.best(Pilot::Kohaku)==best && !copy.express.best(Pilot::Nagi).score() &&
           !copy.bestFor(Difficulty::Hard) && !copy.extraBest && copy.difficulty==Difficulty::Savage,
           "Express mixed sectors from different attempts or corrupted campaign scores");
    // A saved run carries one position per simulation tick.
    // Neither re-entry nor the rescue timer may move the comparison.
    expect(best.line.matches(best.splits) && best.line.marks.size()==5401,
           "Express omitted the last mark or recorded before its clean bonus");
    Input toggle;
    toggle.menu.toggleGhost=true;
    {
        Game paired;
        copy.restoreSelections(paired);
        paired.update(step,express);
        expect(paired.canCompareLine() && !paired.bests.express.showGhost,
               "Ghost should be available but opt-in after a new record");
        paired.update(step,toggle);
        paired.update(step,test);
        paired.update(step,back);
        paired.update(step,confirm);
        expect(paired.express.record.line==best.line && paired.bests.express.showGhost,
               "Test flight dropped a saved line");
        // Repeat the authored route for one sector. Beats and clean bonus
        // must match even in the frames between the 10 Hz samples.
        for(int i=0;i<1810;++i) {
            paired.player.invulnerable=100.f;
            paired.player.pos=paired.express.path(paired.express.progress(),paired.fieldWidth);
            paired.update(step,{});
            expect(!paired.express.pace(),"Equal routes drifted on a score tick");
            Vec2 point{};
            const auto& run=paired.express;
            expect(run.record.line.position(run.clock,point) &&
                   std::hypot(point.x-paired.player.pos.x,point.y-paired.player.pos.y)<.20f,
                   "Ghost cut a turn instead of following its original path");
        }
        paired.update(step,pause);
        const auto written=paired.express.result.line.marks.size();
        paired.update(step,toggle);
        expect(!paired.bests.express.showGhost && paired.screen==Screen::Paused &&
               paired.express.result.line.marks.size()==written,"Changing the ghost broke the pause");
        paired.update(step,toggle);
        FlightRecord later;
        later.capture(paired,false,10,10);
        expect(later.express.showGhost,"Preference missing from saved profile");
    }
    {
        auto damaged=best.line;
        damaged.marks[2700].x=0;
        Vec2 point{};
        expect(!damaged.matches(best.splits),"Out-of-bounds Express flight accepted");
        damaged.marks[2700].y=0;
        expect(damaged.matches(best.splits) &&
               !damaged.position(44.995,point) && !damaged.position(45.005,point) &&
               damaged.position(45.15,point),"A ghost flew through its own respawn");
        std::stringstream bad;
        copy.write(bad);
        bad<<"express-line-v1 1 0 0 1 2\nexpress-ghost-v1 1\n";
        const auto recovered=FlightRecord::read(bad);
        expect(recovered.express.showGhost && recovered.express.best(Pilot::Kohaku)==best,
               "A truncated flight erased progress or prevented loading the next preference");
    }
    g.update(step,express);
    expect(g.screen==Screen::PilotSelect && g.express.selected() && g.difficulty==Difficulty::Savage,
           "Change pilot went back to the campaign");
    g.update(step,back);
    expect(g.screen==Screen::Title && g.titleAction==TitleAction::Express && !g.express.selected(),
           "Express return left the wrong title selection");
    g.update(step,express);
    g.update(step,confirm);
    g.update(step,pause);
    g.update(step,back);
    expect(g.screen==Screen::Title && g.difficulty==Difficulty::Savage && !g.practice && !g.express.entered(),
           "Exit from an Express pause entered stage practice");

    // The last contact belongs to the closing leg. Delay the award until
    // the player has taken or declined the same rescue as any other hit.
    for(bool rescue:{false,true}) {
        Game race;
        race.update(step,express);
        race.update(step,confirm);
        race.express.clock=90.-step;
        race.express.finished=2;
        race.player.invulnerable=0.f;
        race.bullets.push_back({race.player.pos,{},BulletKind::Orb,3.f});
        race.update(step,{});
        expect(race.player.deathbombTime>0.f && race.express.finished==2,"Express scored before last contact");
        race.update(step,Input{.bomb=rescue});
        for(int i=0;i<20 && race.express.finished==2;++i) race.update(step,{});
        expect(race.express.finished==3 && race.express.hits[2]==int(!rescue) &&
               (race.express.result.score()>=ExpressRun::CleanBonus)==rescue,
               "Last-frame damage was credited to the wrong sector");
    }

    // The first ticket teaches collection even if the pilot waits at spawn.
    // No other ticket should come free for parking there, even with no hits.
    ExpressRun idle;
    idle.step=ExpressRun::Step::Flying;
    for(int i=1;i<15;++i) {
        idle.clock=i*ExpressRun::Interval;
        for(int j=0;j<=300;++j) {
            const auto ticket=idle.path(j/300.f,FieldWidth);
            expect(std::hypot(ticket.x-FieldWidth*.5f,ticket.y-550.f)>ExpressRun::Radius,
                   "Late tickets still stamp themselves on the respawn point");
        }
    }

    // A late pickup is worth less but keeps the streak. Damage deliberately
    // costs a short lockout, never an invisible successful stamp.
    ExpressRun line;
    line.step=ExpressRun::Step::Flying;
    using Offer=ExpressRun::Offer;
    expect(line.offer().state==Offer::Waiting && line.offer().seconds==ExpressRun::Entry,
           "Express counter offered a ticket before its arrival");
    // Sample all three fare bands on every leg. Confirm the quote by
    // actually collecting, including the last ticket and the combo cap.
    auto meter=line;
    for(int i=0;i<15;++i) {
        const auto base=double(ExpressRun::Interval)*i;
        for(int j=0;j<=300;++j) {
            meter.clock=base+ExpressRun::Entry+j/60.;
            const auto quote=meter.offer();
            if(meter.available()) {
                auto paid=meter;
                expect(quote.state==Offer::Open && quote.points==paid.collect() && quote.seconds>0.f,
                       "Live fare differed from the ticket award");
            } else expect(quote.state!=Offer::Open,"Missed ticket still quoted");
        }
        meter.clock=base+1.5;
        meter.collect();
        const auto stamped=meter.offer();
        if(i<14) expect(stamped.state==Offer::Waiting && std::abs(stamped.seconds-5.2f)<.0001f,
                        "Countdown drifted across a split");
        else expect(stamped.state==Offer::Complete && stamped.points==meter.ticketPoints,
                    "Counter promised a sixteenth ticket");
    }
    line.clock=2.8;
    expect(line.available() && line.collect()==700 && !line.available(),"Cyan fare repeated");
    line.clock=10.95;
    expect(line.collect()==700,"White fare broke the chain");
    line.clock=14.2;
    line.hit();
    expect(!line.available() && !line.chain && line.hits[0]==1,"Damage left ticket collection enabled");
    expect(line.offer().state==Offer::Recovering && line.offer().seconds==line.recovery,
           "A hit still showed an available fare");
    line.clock=16.7;
    expect(line.offer().state==Offer::Waiting && std::abs(line.offer().seconds-2.f)<.0001f,
           "A late hit promised a fare that expires before recovery");
}

} // namespace neon::expressChecks
