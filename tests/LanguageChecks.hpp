#pragma once

#include "FlightRecord.hpp"
#include "Menu.hpp"
#include "MessageRows.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace neon::language_tests {

inline void require(bool ok,const char* what) {
    if(!ok) throw std::runtime_error(what);
}

inline void check() {
    using enum Language;
    const auto rows=[](Language language,std::string_view words,int width) {
        std::vector<std::string> lines;
        messageRows(words,language,float(width),[](std::string_view){return 1.f;},
                    [&](auto start,auto end){lines.emplace_back(words.substr(start,end-start));});
        return lines;
    };
    using Lines=std::vector<std::string>;
    require(rows(English,"A last train",7)==Lines{"A last","train"} &&
            rows(English,"Rain  above\nthe roof",5)==Lines{"Rain","above","the","roof"} &&
            rows(English,"七両目",1)==Lines{"七","両","目"} &&
            rows(Japanese,"堤防駅。雨の朝",3)==Lines{"堤防駅。","雨の朝"},
            "A message broke a word, a UTF-8 character or Japanese punctuation");
    for(const int width:{432,540,921,922,1280,2048}) {
        const auto v=practiceViewport(width,720);
        for(bool setting:{true,false}) {
            const auto b=setting?setupLanguageButton(v.compact):LanguageButton;
            const int x=int(v.x+(b.x+b.width*.5f)*v.scale),y=int(v.y+(b.y+b.height*.5f)*v.scale);
            const auto click=setting ? settingsAt(x,y,width,720).target : menuAt(Screen::Title,x,y,width,720);
            require(click==MenuCommand::ChangeLanguage,"Language choice moved off its hit target");
        }
    }
    constexpr float dt=1.f/60.f;
    Input flip{};
    flip.menu.changeLanguage=true;
    Game game;
    require(game.settings.language==Japanese,"Old installations should still open in Japanese");
    game.update(dt,flip);
    require(game.screen==Screen::Title && game.settings.language==English,
            "The language shortcut also entered the campaign");
    game.update(dt,Input{.menu={.options=true}});
    const auto row=game.options.row;
    game.update(dt,flip);
    require(game.options.open && row==game.options.row && game.settings.language==Japanese,
            "Switching language lost the current settings row");
    game.update(dt,flip);
    FlightRecord record;
    record.capture(game,true,4,7);
    record.extraBest=12560;
    std::stringstream stream;
    record.write(stream);
    stream<<"language-v1 jp\nlanguage-v1 ja extra\n";
    const auto loaded=FlightRecord::read(stream);
    require(loaded==record,"Language persistence or validation changed a flight record");
    Game restored;
    loaded.restoreSelections(restored);
    require(restored.settings.language==English,"The next session forgot the selected language");
    restored.startPractice(1);
    restored.update(dt,flip);
    require(restored.settings.language==English,"Changing language interfered with flight controls");
    std::istringstream legacy("2750 0 9 6 0\ncontrols-v1 0 0 2 2 0 0\n");
    const auto old=FlightRecord::read(legacy);
    require(old.settings.language==Japanese && old.bestFor(Difficulty::Normal)==2750 &&
            old.settings.effects()==6,"A pilot record from before language support was reset");
}

} // namespace neon::language_tests
