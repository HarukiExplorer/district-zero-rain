#pragma once

#include "CampaignDialogue.hpp"
#include "FlightRecord.hpp"
#include "Menu.hpp"
#include "TechniqueNames.hpp"
#include "MessageRows.hpp"

#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace neon::language_tests {

inline void require(bool ok,const char* what) {
    if(!ok) throw std::runtime_error(what);
}

inline void storyChecks() {
    using enum Language;
    const auto translated=[](std::string_view s) {
        return !s.empty() && s.find_first_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")!=s.npos;
    };
    const auto compare=[&](const DialogueLine& original,const DialogueLine& en) {
        require(original.speaker==en.speaker && original.soundsFloodSiren==en.soundsFloodSiren &&
                translated(en.text) && translated(speakerName(en.speaker,English)) && original.text!=en.text,
                "Radio lost a speaker, line or siren in translation");
        const int n=characterCount(en.text);
        const float duration=revealSeconds(en.text,English);
        require(duration>0 && revealedCharacters(en.text,0,English)==0 &&
                revealedCharacters(en.text,duration-.001f,English)==n-1 &&
                revealedCharacters(en.text,duration,English)==n,
                "English reveal disagrees with the first confirm press");
    };
    for(StoryState story : {StoryState{},StoryState{true,false},StoryState{false,true},StoryState{true,true}}) {
        for(auto pilot : {Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
            for(int scene=ExtraPrologueScene;scene<=ExtraEpilogueScene;++scene) {
                if(!scene) continue;
                const auto lines=dialogueFor(scene,story);
                require(!lines.empty(),"No lines for a story scene");
                for(int i=0;i<int(lines.size());++i) {
                    compare(pilotDialogueLine(scene,story,pilot,i),pilotDialogueLine(scene,story,pilot,i,English));
                }
            }
            for(int sector=1;sector<=ExtraSector;++sector) for(bool escort:{false,true}) {
                const int bars=(escort?midbossFor(sector):bossFor(sector)).phases;
                int count=0;
                for(int bar=0;bar<=bars+1;++bar) {
                    const auto ja=watchCall(sector,escort,bar,story,pilot,Japanese);
                    const auto en=watchCall(sector,escort,bar,story,pilot,English);
                    require(bool(ja)==bool(en),"Missing translated response between bars");
                    if(!ja) continue;
                    ++count;
                    require(bar>1 && bar<=bars,"Call before launch or after the airframe left");
                    require(!escort || midbossSpeakerSector(ja->speaker)==sector,"Wrong interception channel");
                    if(!escort && sector==1 && bar==bars)
                        require(speakerName(ja->speaker)==pilotInfo(pilot).name,"Wrong pilot signals the siding");
                    compare(*ja,*en);
                }
                require(count==(escort?1:sector==FinalSector?0:2),"Radio overlapped the final approach or lost a call");
            }
            for(int i=0;i<int(std::size(dialogue::bossLines));++i)
                compare(bossLineFor(i,story,pilot),bossLineFor(i,story,pilot,English));
        }
        for(const auto& ending : {endingFor(story,English),observatoryDawn})
            require(translated(ending.title) && translated(ending.first) && translated(ending.second),
                    "Incomplete ending");
    }
    for(const auto& report : dialogue::reports) {
        compare(report.afterMidboss,report.afterMidboss.in(English));
        for(const auto& reply : report.afterBoss)
            require(translated(reply.in(English).name) && translated(reply.in(English).text),
                    "Incomplete radio exchange in the flight report");
    }
    for(const auto lang : {Japanese,English}) {
        Game game;
        game.settings.language=lang;
        game.screen=Screen::Prologue;
        Input read{};
        read.advance=true;
        const auto message=pilotDialogueLine(game.scene(),{},game.pilot,0,lang).text;
        game.update(.016f,read);
        require(!game.dialogueLine && game.dialogueAge==revealSeconds(message,lang),
                "First press skipped the prologue");
        game.update(.016f,{});
        game.update(.016f,read);
        require(game.dialogueLine==1 && !game.dialogueAge,"Second press failed to turn the page");
    }
}

inline void aircraftChecks() {
    using enum Language;
    for(auto pilot : {Pilot::Nagi,Pilot::Kohaku,Pilot::Shion}) {
        const auto& ja=pilotInfo(pilot);
        const auto& en=pilotInfo(pilot,English);
        require(en.callsign==ja.callsign && en.accent==ja.accent && en.name!=ja.name &&
                !en.normalFire.empty() && !en.focusedFire.empty() && !en.bombAction.empty() &&
                !en.bombName.empty() && !en.weapon.empty(),"Pilot card lost its loadout");
    }
    for(unsigned id=1;id<signatureEntries.size();++id) {
        const auto kind=static_cast<BossSignature>(id);
        for(const int count : {1,2}) {
            auto name=techniqueName(kind,count,English);
            require(!name.empty() && name!=techniqueName(kind,count),"Missing English technique name");
        }
    }
    int total=0;
    for(int sector=1;sector<=ExtraSector;++sector) {
        for(bool midboss : {true,false}) {
            const auto& hull=midboss ? midbossFor(sector) : bossFor(sector);
            require(!hull.pilot(English).empty() && !hull.hull(English).empty(),
                    "Encounter gauge is missing a pilot or ship");
            for(int bar=1;bar<=hull.phases;++bar) {
                const auto name=phaseTitle(sector,bar,midboss,English);
                require(!name.empty() && name!=phaseTitle(sector,bar,midboss),
                        "Missing title in a phase announcement");
                ++total;
            }
        }
    }
    require(total==53,"Check language coverage for new phases");
}

inline void check() {
    storyChecks();
    aircraftChecks();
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
    require(rows(Japanese,"駅で「雨」",3)==Lines{"駅で","「雨」"} &&
            rows(Japanese,"白線……雨",3)==Lines{"白線","……雨"} &&
            rows(Japanese,"今、待って",3)==Lines{"今、","待って"} &&
            rows(Japanese,"誰だ。」夜",2)==Lines{"誰","だ。」","夜"} &&
            rows(Japanese,"急いで。　朝だ",3)==Lines{"急いで。","朝だ"},
            "Japanese emphasis marks or a pair of stops broke across rows");
    require(rows(Japanese,"伊織さんの娘が言った。「乗る人は、まだだよ」って。",22)==
                Lines{"伊織さんの娘が言った。","「乗る人は、まだだよ」って。"} &&
            rows(English,"See the light? I know the route.",26)==Lines{"See the light?","I know the route."} &&
            rows(English,"A. No more today.",9)==Lines{"A. No","more","today."} &&
            rows(English,"Touch those arms and I’ll stop you.",31)==Lines{"Touch those arms","and I’ll stop you."} &&
            rows(Japanese,"夜行列車の窓を開けてほしい",12)==Lines{"夜行列車の窓を","開けてほしい"} &&
            rows(Japanese,"扉を閉じた。明日も雨だ。\n……来る？",10)==Lines{"扉を閉じた。","明日も雨だ。","……来る？"},
            "A short last reply was split from its sentence or crossed the author's line break");
    constexpr auto beat=revealSeconds("待って……");
    require(revealedCharacters("待って……今！",beat+.15f,Japanese)==5 &&
            revealedCharacters("待って……今！",beat+.24f,Japanese)==6 &&
            revealedCharacters("No. Go!",revealSeconds("No.",English)+.1f,English)==3 &&
            revealSeconds("待って……今！")>revealSeconds("待ってすぐ今！")+.15f,
            "Loss of a reading beat or a pause on an already-complete line");
    for(const int width:{432,540,921,922,1280,2048}) {
        for(bool setting:{true,false}) {
            const auto v=setting?settingsViewport(width,720):titleViewport(width,720);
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
