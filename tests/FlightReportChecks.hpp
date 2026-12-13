#pragma once

#include "FlightRecord.hpp"
#include <sstream>
#include <stdexcept>

namespace neon::flight_report_tests {
inline void check() {
    const auto expect=[](bool ok,const char* reason){if(!ok) throw std::runtime_error(reason);};
    constexpr float tick=1.f/60.f;
    constexpr Input go{.start=true};
    const auto complete=[](Game& g,int points) {
        g.player.score+=points;
        g.arrival=0.f;
        g.departure=.01f;
        g.update(tick,{});
    };
    FlightRecord stored;
    stored.difficulty=Difficulty::Hard;
    stored.credit(Difficulty::Hard,false,76000);
    stored.credit(Difficulty::Ultimate,true,90000);
    stored.district(Difficulty::Hard,1)=67500;
    stored.district(Difficulty::Hard,2)=90000;
    Game g(331);
    stored.restoreSelections(g);
    g.screen=Screen::GameOver;
    g.update(tick,go);
    expect(g.report.previousBest==76000,"Lost the best score before launch");
    complete(g,98100);
    expect(g.screen==Screen::SectorClear && g.report.districts[0]==DistrictResult{98100,67500},
           "Stage best was overwritten before comparison");
    stored.capture(g,false,8,6);
    expect(stored.bestFor(g.difficulty)==98100 && g.report.previousBest==76000 &&
           stored.district(g.difficulty,1)==98100 && !stored.district(Difficulty::Normal,1),
           "Saving a partial run replaced the starting record or another difficulty");
    g.update(tick,{.menu={.suspend=true}});
    stored.capture(g,false,8,6);
    std::stringstream data;
    stored.write(data);
    auto restored=FlightRecord::read(data);
    expect(restored==stored && restored.suspended && restored.suspended->report==g.report,
           "District splits failed to survive a save");
    g.finishIntermission(true);
    for(bool newRecord:{false,true}) {
        Game resumed(99);
        auto record=restored;
        if(newRecord)record.credit(Difficulty::Hard,false,190000);
        record.restoreSelections(resumed);
        resumed.update(tick,go);
        resumed.update(tick,{.menu={.secondChoice=false}});
        resumed.finishIntermission(true);
        expect(resumed.sector==2 && resumed.report.previousBest==(newRecord?190000:76000) &&
               resumed.report.districts[0]==DistrictResult{98100,67500},
               "Resuming used the saved flight as its own rival, or ignored a later high score");
        complete(resumed,80000);
        record.capture(resumed,false,8,6);
        expect(resumed.report.districts[1]==DistrictResult{80000,90000} &&
               record.district(Difficulty::Hard,2)==90000,"Lower stage score displaced a best");
        resumed.update(tick,go);
        resumed.player.score+=54000;
        resumed.screen=Screen::GameOver;
        record.capture(resumed,false,8,6);
        expect(record.bestFor(Difficulty::Hard)==232100 && !record.district(Difficulty::Hard,3),
               "An incomplete stage should count only towards the overall best");
        resumed.update(tick,{});
        resumed.update(tick,go);
        expect(resumed.report.previousBest==232100 && resumed.report.districts[0].points==0,
               "Immediate retry did not start a fresh comparison");
    }
    // Old suspend lines ended after the random generator and route bags.
    // Load one without assigning past points to a district we cannot know.
    std::istringstream lines(data.str());
    std::ostringstream legacy;
    for(std::string line;std::getline(lines,line);) {
        if(line.starts_with("intermission-v2 ")) {
            std::istringstream tokens(line);
            std::string token,payload;
            tokens>>token>>token;
            for(int i=0;i<20+4*ExtraSector;++i) {
                tokens>>token;
                if(i) payload+=' ';
                payload+=token;
            }
            legacy<<"intermission-v1 "<<flight_save::checkWord(payload)<<' '<<payload<<'\n';
        } else if(!line.starts_with("district-score-")) legacy<<line<<'\n';
    }
    legacy<<"district-score-v1 1 9 98\ndistrict-score-v1 42 1 18\ndistrict-score-v1 2 3 -10\n";
    std::istringstream old(legacy.str());
    const auto prior=FlightRecord::read(old);
    expect(prior.suspended && prior.suspended->score==98100 && prior.suspended->report==FlightReport{} &&
           prior.bestFor(Difficulty::Hard)==98100 && prior.districtScores==FlightBests{}.districtScores,
           "An old intermission was lost or fabricated a district record");
    for(int district:{1,ExtraSector}) {
        Game drill;
        stored.restoreSelections(drill);
        drill.startPractice(district);
        complete(drill,985000);
        auto after=stored;
        after.capture(drill,false,8,6);
        expect(static_cast<const FlightBests&>(stored)==static_cast<const FlightBests&>(after),
               "Practice created a campaign or Extra best");
    }
}
} // namespace neon::flight_report_tests
