#pragma once

#include "Game.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <istream>
#include <iomanip>
#include <limits>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace neon {

struct FlightRecord {
    std::array<int, allDifficulties.size()> bestScores{};
    int extraBest{};
    bool muted{};
    FlightSettings settings{};
    Pilot pilot{Pilot::Nagi};
    Difficulty difficulty{Difficulty::Normal};
    TechniqueJournal journal;
    EncounterLog encounters;

    bool operator==(const FlightRecord&) const = default;

    int bestFor(Difficulty level) const { return bestScores[difficultyIndex(level)]; }

    int displayedBest(const Game& game) const {
        const int best = game.extra ? extraBest : bestFor(game.difficulty);
        switch (game.screen) {
        case Screen::Playing:
        case Screen::Paused:
        case Screen::Dialogue:
        case Screen::SectorClear:
        case Screen::GameOver:
        case Screen::Victory: return std::max(best, game.recordScore());
        default: return best;
        }
    }

    void capture(const Game& game, bool silence, int music, int effects) {
        if(game.extra) extraBest=displayedBest(game);
        else bestScores[difficultyIndex(game.difficulty)]=displayedBest(game);
        if (game.drillIndex<0) {
            difficulty = game.campaignDifficulty();
            pilot = game.pilot;
        }
        journal=game.journal;
        encounters=game.encounters;
        muted = silence;
        settings = game.settings;
        settings.set(Setting::Music,music);
        settings.set(Setting::Effects,effects);
    }

    void restoreSelections(Game& game) const {
        game.pilot = pilot;
        game.difficulty = difficulty;
        game.journal = journal;
        game.encounters=encounters;
        game.settings = settings;
    }

    static FlightRecord read(std::istream& file) {
        FlightRecord result;
        const auto scoreValue = [](long long score) {
            return static_cast<int>(std::clamp(score, 0ll, static_cast<long long>(std::numeric_limits<int>::max())));
        };
        long long score{}, silence{}, music{}, effects{}, selection{};
        if (!(file >> score >> silence)) return result;
        result.bestScores[difficultyIndex(Difficulty::Normal)] = scoreValue(score);
        result.muted = silence == 1;
        if (!(file >> music >> effects)) return result;
        result.settings.set(Setting::Music,static_cast<int>(std::clamp(music, 0ll, 10ll)));
        result.settings.set(Setting::Effects,static_cast<int>(std::clamp(effects, 0ll, 10ll)));
        if (!(file >> selection)) return result;
        if (selection >= 0 && selection < static_cast<long long>(pilots.size()))
            result.pilot = static_cast<Pilot>(selection);

        std::string format;
        if (!(file >> format >> selection) || format != "difficulties-v1") return result;
        if (selection >= 0 && selection < static_cast<long long>(allDifficulties.size()))
            result.difficulty = allDifficulties[static_cast<std::size_t>(selection)];
        for (auto& best : result.bestScores) {
            if (!(file >> score)) break;
            best = std::max(best, scoreValue(score));
        }
        int count=0;
        // Development v6 rows appended a drawn route. Import the underlying
        // technique and let recordTechnique fold duplicates into one exercise.
        constexpr std::string_view prefix="techniques-v";
        if(!(file>>format>>count) || !format.starts_with(prefix) || count<0 || count>2048) return result;
        int version{};
        const char* end=format.data()+format.size();
        const auto parsed=std::from_chars(format.data()+prefix.size(),end,version);
        if(parsed.ec!=std::errc{} || parsed.ptr!=end || version<1 || version>15) return result;
        std::string line;
        std::getline(file,line);
        for(int i=0;i<count && std::getline(file,line);++i) {
            std::istringstream row(line);
            TechniqueTake t{};
            int kind{},rank{},pilot{};
            if(!(row>>kind>>rank>>pilot>>t.sector>>t.phase>>t.beats>>t.side>>t.volley>>t.power
                    >>t.focusX>>t.focusY>>t.playerX>>t.playerY>>t.bossY>>t.drift>>t.warning)) continue;
            t.legacy=true;
            t.fullField=t.crossfireEnabled=t.revisedSteps=t.distinctFigures=t.authoredActions=t.mobileCounter=t.fieldControl=false;
            t.liveAmmunition=t.phrasedBanks=t.relayReplies=t.ruledSeal=false;
            t.sealStroke=SealStroke::Paired;
            if(version>=2 && !(row>>t.legacy)) continue;
            if(version>=3 && !(row>>t.fullField)) continue;
            if(version>=4 && !(row>>t.crossfireEnabled)) continue;
            if(version>=5 && !(row>>t.revisedSteps)) continue;
            if(version>=7 && !(row>>t.distinctFigures)) continue;
            if(version>=8 && !(row>>t.authoredActions)) continue;
            if(version>=9 && !(row>>t.mobileCounter)) continue;
            if(version>=10 && !(row>>t.fieldControl)) continue;
            if(version>=11 && !(row>>t.liveAmmunition)) continue;
            if(version>=12 && !(row>>t.phrasedBanks)) continue;
            if(version>=13 && !(row>>t.relayReplies)) continue;
            if(version>=14 && !(row>>t.ruledSeal)) continue;
            if(version>=15) {
                int stroke{};
                if(!(row>>stroke)) continue;
                t.sealStroke=static_cast<SealStroke>(stroke);
            }
            t.kind=static_cast<BossSignature>(kind);
            t.difficulty=static_cast<Difficulty>(rank);
            t.pilot=static_cast<Pilot>(pilot);
            if(t.valid()) recordTechnique(result.journal,t);
        }
        if(file>>format>>score && format=="extra-best-v1") result.extraBest=scoreValue(score);
        while (std::getline(file,line)) {
            std::istringstream row(line);
            if(!(row>>format)) continue;
            if(format=="encounter-v1") {
                int district{},rank{},mid{},cleared{},decoded{},inFlight{};
                if(!(row>>district>>rank>>mid>>cleared>>decoded>>inFlight) ||
                   district<1 || district>ExtraSector || rank<0 || rank>=int(allDifficulties.size()) ||
                   (district==ExtraSector && Difficulty(rank)!=Difficulty::Ultimate) ||
                   (mid!=0 && mid!=1) || cleared<0 || decoded<0 || inFlight<0) continue;
                const auto& target=mid?midbossFor(district):bossFor(district);
                if(cleared>=(1<<target.phases) || (decoded&~cleared) || (inFlight&~decoded)) continue;
                auto& marks=result.encounters.districts[EncounterLog::index(district,allDifficulties[rank])][mid];
                marks.cleared|=cleared;
                marks.decoded|=decoded;
                marks.inFlight|=inFlight;
                continue;
            }
            if(format!="controls-v1") continue;
            auto candidate=result.settings;
            bool valid=true;
            for (const auto key : ControlKeys) {
                int value{};
                if (!(row>>value) || value<0 || value>FlightSettings::Limits[static_cast<int>(key)]) {
                    valid=false;
                    break;
                }
                candidate.set(key,value);
            }
            // Early controls-v1 records end after vibration.
            int reentry{};
            if(row>>reentry && reentry>=0 && reentry<=FlightSettings::Limits[int(Setting::Reentry)])
                candidate.set(Setting::Reentry,reentry);
            if (valid) result.settings=candidate;
        }
        return result;
    }

    void write(std::ostream& file) const {
        // Older builds still see their Normal record, pilot and volume settings on the first line.
        file << bestFor(Difficulty::Normal) << ' ' << static_cast<int>(muted) << ' ' << settings.music() << ' '
             << settings.effects() << ' ' << static_cast<int>(pilot) << '\n';
        file << "difficulties-v1 " << difficultyIndex(difficulty);
        for (const int score : bestScores) file << ' ' << score;
        file << '\n';
        file << "techniques-v15 " << journal.size() << '\n' << std::setprecision(std::numeric_limits<float>::max_digits10);
        for(const auto& t:journal)
            file<<int(t.kind)<<' '<<int(t.difficulty)<<' '<<int(t.pilot)<<' '<<t.sector<<' '<<t.phase<<' '
                <<t.beats<<' '<<t.side<<' '<<t.volley<<' '<<t.power<<' '<<t.focusX<<' '<<t.focusY<<' '
                <<t.playerX<<' '<<t.playerY<<' '<<t.bossY<<' '<<t.drift<<' '<<t.warning<<' '<<int(t.legacy)<<' '
                <<int(t.fullField)<<' '<<int(t.crossfireEnabled)<<' '<<int(t.revisedSteps)<<' '<<int(t.distinctFigures)<<' '
                <<int(t.authoredActions)<<' '<<int(t.mobileCounter)<<' '<<int(t.fieldControl)<<' '<<int(t.liveAmmunition)<<' '
                <<int(t.phrasedBanks)<<' '<<int(t.relayReplies)<<' '<<int(t.ruledSeal)<<' '<<int(t.sealStroke)<<'\n';
        file<<"extra-best-v1 "<<extraBest<<'\n';
        file<<"controls-v1";
        for (const auto key : ControlKeys) file<<' '<<settings.get(key);
        file<<' '<<settings.get(Setting::Reentry);
        file<<'\n';
        for(int district=1;district<=ExtraSector;++district) for(const auto rank:allDifficulties) {
            if(district==ExtraSector && rank!=Difficulty::Ultimate) continue;
            for(bool mid : {false,true}) {
                const auto& marks=encounters.marks(district,rank,mid);
                if(marks.cleared) file<<"encounter-v1 "<<district<<' '<<int(rank)<<' '<<int(mid)<<' '
                    <<marks.cleared<<' '<<marks.decoded<<' '<<marks.inFlight<<'\n';
            }
        }
    }

private:
    static constexpr std::array ControlKeys{Setting::AutoShot, Setting::Core, Setting::Shade,
                                             Setting::Glow, Setting::Shake, Setting::Rumble};
};

} // namespace neon
