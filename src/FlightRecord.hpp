#pragma once

#include "Game.hpp"
#include "Music.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <istream>
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <limits>
#include <bitset>
#include <cmath>
#include <locale>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>

namespace neon {

// An optional trailing line preserves older pilot records. A short or
// damaged line is ignored without losing scores, controls or techniques.
namespace flight_save {
inline std::uint32_t checkWord(std::string_view text) {
    std::uint32_t word=2166136261u;
    for(unsigned char c:text) word=(word^c)*16777619u;
    return word;
}

inline void write(std::ostream& file,const SuspendedFlight& stop) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out<<std::setprecision(std::numeric_limits<float>::max_digits10)
       <<stop.nextSector<<' '<<int(stop.pilot)<<' '<<int(stop.difficulty)<<' '
       <<stop.score<<' '<<stop.lives<<' '<<stop.bombs<<' '<<stop.power<<' '
       <<stop.grazes<<' '<<stop.bestChain<<' '<<stop.bestLink<<' '
       <<stop.powerInterval<<' '<<stop.bombInterval<<' '<<stop.signals<<' '
       <<stop.attempted<<' '<<stop.taken<<' '<<stop.newDecodes<<' '<<stop.decoded<<' '
       <<stop.elapsed<<' '<<stop.shield<<' '<<stop.routes;
    for(const auto& bag:stop.bags)
        out<<' '<<bag.next<<' '<<bag.cards[0]<<' '<<bag.cards[1]<<' '<<bag.cards[2];
    out<<' '<<stop.report.previousBest;
    for(const auto& d:stop.report.districts) out<<' '<<d.points<<' '<<d.previous;
    // Keep v2 saves for ranked runs. An older build must never read a
    // continued run as an eligible one after a downgrade.
    if(stop.report.restarts) out<<' '<<stop.report.restarts;
    const auto payload=out.str();
    file<<(stop.report.restarts?"intermission-v3 ":"intermission-v2 ")<<checkWord(payload)<<' '<<payload<<'\n';
}

inline std::optional<SuspendedFlight> read(std::istream& row,bool report,bool continued=false) {
    std::uint32_t checksum{};
    std::string payload;
    if(!(row>>checksum) || !std::getline(row>>std::ws,payload) || checkWord(payload)!=checksum) return {};
    SuspendedFlight s;
    int pilot{},level{};
    std::uint64_t generator{};
    std::istringstream in(payload);
    in.imbue(std::locale::classic());
    if(!(in>>s.nextSector>>pilot>>level>>s.score>>s.lives>>s.bombs>>s.power
           >>s.grazes>>s.bestChain>>s.bestLink>>s.powerInterval>>s.bombInterval>>s.signals
           >>s.attempted>>s.taken>>s.newDecodes>>s.decoded>>s.elapsed>>s.shield>>generator)) return {};
    if(s.nextSector<2 || s.nextSector>FinalSector || pilot<0 || pilot>=int(pilots.size()) ||
       level<0 || level>=int(allDifficulties.size()) || s.score<0 ||
       s.lives<1 || s.lives>MaxLives || s.bombs<0 || s.bombs>MaxBombs || s.power<1 || s.power>MaxPower ||
       s.grazes<0 || s.bestChain<0 || s.bestChain>s.grazes || s.bestLink<0 ||
       s.powerInterval<1 || s.powerInterval>4 || s.bombInterval<1 || s.bombInterval>8 ||
       s.signals<0 || s.signals>3 || ((s.signals&1) && s.nextSector<=2) || ((s.signals&2) && s.nextSector<=4) ||
       s.attempted<0 || s.attempted>64 || (s.attempted<64 && (s.decoded>>s.attempted)!=0) ||
       s.taken!=int(std::bitset<64>(s.decoded).count()) || s.newDecodes<0 || s.newDecodes>s.taken ||
       !std::isfinite(s.elapsed) || s.elapsed<0.f || s.elapsed>=float(std::numeric_limits<int>::max()) ||
       !std::isfinite(s.shield) || s.shield<0.f || s.shield>3.4f ||
       generator<std::minstd_rand::min() || generator>std::minstd_rand::max()) return {};
    s.pilot=static_cast<Pilot>(pilot);
    s.difficulty=allDifficulties[level];
    s.routes.seed(static_cast<std::minstd_rand::result_type>(generator));
    for(auto& bag:s.bags) {
        if(!(in>>bag.next>>bag.cards[0]>>bag.cards[1]>>bag.cards[2]) || bag.next>bag.cards.size()) return {};
        if(bag.next==3 && bag.cards==std::array{0,0,0}) continue;
        auto ordered=bag.cards;
        std::sort(ordered.begin(),ordered.end());
        if(ordered!=std::array{1,2,3}) return {};
    }
    if(report) {
        if(!(in>>s.report.previousBest) || s.report.previousBest < -1) return {};
        long long sum=0;
        for(int i=0;i<FinalSector;++i) {
            auto& d=s.report.districts[i];
            if(!(in>>d.points>>d.previous) || d.points<0 || d.previous<0 ||
               (i+1>=s.nextSector && (d.points || d.previous))) return {};
            sum+=d.points;
        }
        if(sum>s.score) return {};
    }
    if(continued && (!(in>>s.report.restarts) || s.report.restarts<1 || s.report.restarts>9999)) return {};
    if(!(in>>std::ws).eof()) return {};
    return s;
}
} // namespace flight_save

struct FlightRecord : FlightBests {
    bool muted{};
    FlightSettings settings{};
    Pilot pilot{Pilot::Nagi};
    Difficulty difficulty{Difficulty::Normal};
    TechniqueJournal journal, observatoryJournal;
    EncounterLog encounters;
    music::Collection records;
    std::optional<SuspendedFlight> suspended;

    bool operator==(const FlightRecord&) const = default;

    int displayedBest(const Game& game) const {
        return std::max(bestFor(game.difficulty,game.extra),game.recordScore());
    }

    void capture(const Game& game, bool silence, int music, int effects) {
        game.bankFlight(*this);
        // A save may be a pause, district landing, defeat or a later exit
        // from the title. Only an active, ranked flight owns live points.
        for(std::size_t r=0;r<careers.size();++r)
            for(std::size_t p=0;p<pilots.size();++p) careers[r][p].include(game.bests.careers[r][p]);
        if(game.ranked() && !game.extra) {
            for(int i=1;i<=FinalSector;++i) {
                auto& best=district(game.difficulty,i);
                best=std::max(best,game.report.districts[i-1].points);
            }
        }
        if (game.drillIndex<0) {
            difficulty = game.campaignDifficulty();
            pilot = game.pilot;
        }
        express.showGhost=game.bests.express.showGhost;
        if(game.express.finished==3) express.credit(game.pilot,game.express.result);
        journal=game.journal;
        observatoryJournal=game.observatoryJournal;
        encounters=game.encounters;
        records.mask|=game.listening.records.mask;
        records.sequence=game.listening.records.sequence;
        suspended=game.slotForSave();
        muted = silence;
        settings = game.settings;
        settings.set(Setting::Music,music);
        settings.set(Setting::Effects,effects);
    }

    void restoreSelections(Game& game) const {
        game.bests=*this;
        game.pilot = pilot;
        game.difficulty = difficulty;
        game.journal = journal;
        game.observatoryJournal = observatoryJournal;
        game.encounters=encounters;
        game.listening.records=records;
        if(records.count()==1) {
            // Pre-room profiles can prove a route or a fight, never which
            // ending was heard. Do not infer an ending from total score.
            auto& known=game.listening.records;
            const auto heard=[&](int district,bool mid) {
                if(district<1 || district>ExtraSector) return;
                known.add(mid ? (district==ExtraSector?music::BossRelay:music::StageTracks[district-1])
                              : music::BossTracks[district-1]);
            };
            for(int d=1;d<=ExtraSector;++d) for(auto level:allDifficulties) {
                if(d<=FinalSector && districtScores[difficultyIndex(level)][d-1]>0) {
                    known.add(music::StageTracks[d-1]);
                    known.add(music::BossTracks[d-1]);
                }
                for(bool mid:{true,false}) if(encounters.marks(d,level,mid).cleared) heard(d,mid);
            }
            for(const auto* volume:{&journal,&observatoryJournal})
                for(const auto& take:*volume) heard(take.sector,take.midboss());
            if(extraBest>0) known.add(music::Observatory);
            for(const auto& score:express.personal) if(score.valid()) known.add(music::Viaduct);
        }
        game.intermission.slot=suspended;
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
            t.signatureBanks=false;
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
                std::string field;
                while(row>>field) {
                    if(field=="contour-v1") t.signatureBanks=true;
                    if(field=="clean") {
                        int run{};
                        if(row>>run && run>0 && run<=TechniqueTake::CleanGoal) t.perfectRun=run;
                        else row.clear(); // Keep later optional fields when a mark is corrupt.
                    }
                }
            }
            t.kind=static_cast<BossSignature>(kind);
            t.difficulty=static_cast<Difficulty>(rank);
            t.pilot=static_cast<Pilot>(pilot);
            if(t.valid()) recordTechnique(isObservatoryArt(t.kind)?result.observatoryJournal:result.journal,t);
        }
        if(file>>format>>score && format=="extra-best-v1") result.extraBest=scoreValue(score);
        while (std::getline(file,line)) {
            std::istringstream row(line);
            if(!(row>>format)) continue;
            if(format=="pilot-score-v1") {
                int r{},p{};
                PilotRecord mark;
                if(row>>r>>p>>mark.score>>mark.cleared>>mark.seals && r>=0 && r<int(result.careers.size()) &&
                   p>=0 && p<int(pilots.size()) && mark.valid(r==int(allDifficulties.size())) &&
                   (row>>std::ws).eof())
                    result.careers[r][p].include(mark);
                continue;
            }
            if(format=="express-line-v1") {
                int who{};
                if(!(row>>who) || who<0 || who>=int(pilots.size())) continue;
                auto& best=result.express.personal[who];
                if(!best.valid()) continue;
                ExpressTrace tape;
                tape.marks.reserve(ExpressTrace::Count);
                int points{};
                for(int i=0;i<ExpressTrace::Count;++i) {
                    int xy{};
                    if(!(row>>xy)) break;
                    if(xy<0) {
                        xy=-1-xy;
                        if(!(row>>points)) break;
                    }
                    tape.marks.push_back({xy/ExpressTrace::Pitch,xy%ExpressTrace::Pitch,points});
                }
                if(tape.matches(best.splits)) best.line=std::move(tape);
                continue;
            }
            if(format=="listening-v1") {
                long long bits{},sequence{};
                if(row>>bits>>sequence && !(row>>format) && bits>0 && bits<=music::Collection::All &&
                   (bits&1) && (sequence==0 || sequence==1))
                    result.records={static_cast<std::uint32_t>(bits),sequence==1};
                continue;
            }
            if(format=="express-ghost-v1") {
                int enabled{};
                if(row>>enabled) result.express.showGhost=enabled==1;
                continue;
            }
            if(format=="express-v1") {
                int who{};
                ExpressScore scorecard;
                auto& splits=scorecard.splits;
                if(row>>who>>splits[0]>>splits[1]>>splits[2]>>scorecard.collected>>scorecard.gold>>
                   scorecard.misses>>scorecard.grazes && who>=0 && who<int(pilots.size()))
                    result.express.credit(static_cast<Pilot>(who),scorecard);
                continue;
            }
            if(format=="district-score-v1") {
                int level{},sector{},points{};
                if(row>>level>>sector>>points && level>=0 && level<int(allDifficulties.size()) &&
                   sector>=1 && sector<=FinalSector && points>0) {
                    auto& best=result.district(allDifficulties[level],sector);
                    best=std::max(best,points);
                }
                continue;
            }
            if(format=="intermission-v1" || format=="intermission-v2" || format=="intermission-v3") {
                if(auto s=flight_save::read(row,format!="intermission-v1",format=="intermission-v3"))
                    result.suspended=std::move(s);
                continue;
            }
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
            if(format=="language-v1") {
                std::string tag;
                if((row>>tag) && !(row>>format)) {
                    if(tag=="en") result.settings.language=Language::English;
                    if(tag=="ja") result.settings.language=Language::Japanese;
                }
                continue;
            }
            if(format=="bindings-v1") {
                FlightControls candidate;
                bool complete=true;
                for(int& code:candidate.codes) if(!(row>>code)) {complete=false;break;}
                if(complete && candidate.valid() && !(row>>format)) result.settings.controls=candidate;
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

    bool store(const std::filesystem::path& directory,bool verifySlot=false) const {
        if(directory.empty()) return false;
        const auto temporary=directory/"record.tmp";
        {
            std::ofstream file(temporary,std::ios::trunc);
            if(!file) return false;
            write(file);
            file.close();
            if(!file) return false;
        }
        if(verifySlot) {
            std::ifstream check(temporary);
            if(!check || read(check)!=*this || check.bad()) return false;
        }
        std::error_code error;
        std::filesystem::rename(temporary,directory/"record.txt",error);
        return !error;
    }

    void write(std::ostream& file) const {
        // Older builds still see their Normal record, pilot and volume settings on the first line.
        file << bestFor(Difficulty::Normal) << ' ' << static_cast<int>(muted) << ' ' << settings.music() << ' '
             << settings.effects() << ' ' << static_cast<int>(pilot) << '\n';
        file << "difficulties-v1 " << difficultyIndex(difficulty);
        for (const int score : bestScores) file << ' ' << score;
        file << '\n';
        // The row layout is unchanged. Earlier readers skip the unfamiliar
        // observatory IDs and still find all scores and options after them.
        file << "techniques-v15 " << journal.size()+observatoryJournal.size() << '\n'
             << std::setprecision(std::numeric_limits<float>::max_digits10);
        for(const auto* volume:{&journal,&observatoryJournal}) for(const auto& t:*volume) {
            file<<int(t.kind)<<' '<<int(t.difficulty)<<' '<<int(t.pilot)<<' '<<t.sector<<' '<<t.phase<<' '
                <<t.beats<<' '<<t.side<<' '<<t.volley<<' '<<t.power<<' '<<t.focusX<<' '<<t.focusY<<' '
                <<t.playerX<<' '<<t.playerY<<' '<<t.bossY<<' '<<t.drift<<' '<<t.warning<<' '<<int(t.legacy)<<' '
                <<int(t.fullField)<<' '<<int(t.crossfireEnabled)<<' '<<int(t.revisedSteps)<<' '<<int(t.distinctFigures)<<' '
                <<int(t.authoredActions)<<' '<<int(t.mobileCounter)<<' '<<int(t.fieldControl)<<' '<<int(t.liveAmmunition)<<' '
                <<int(t.phrasedBanks)<<' '<<int(t.relayReplies)<<' '<<int(t.ruledSeal)<<' '<<int(t.sealStroke);
            if(t.perfectRun>0) file<<" clean "<<t.perfectRun;
            // A trailing annotation keeps the row readable by prior v15 builds.
            if(t.signatureBanks) file<<" contour-v1";
            file<<'\n';
        }
        file<<"extra-best-v1 "<<extraBest<<'\n';
        if(suspended) flight_save::write(file,*suspended);
        for(std::size_t r=0;r<careers.size();++r) for(std::size_t p=0;p<pilots.size();++p) {
            const auto& best=careers[r][p];
            if(best.score>0) file<<"pilot-score-v1 "<<r<<' '<<p<<' '<<best.score<<' '<<best.cleared<<' '<<best.seals<<'\n';
        }
        for(auto rank:allDifficulties) for(int i=0;i<FinalSector;++i) {
            const int pts=districtScores[difficultyIndex(rank)][i];
            if(pts>0) file<<"district-score-v1 "<<difficultyIndex(rank)<<' '<<i+1<<' '<<pts<<'\n';
        }
        for(int i=0;i<int(pilots.size());++i) {
            const auto& run=express.personal[i];
            if(!run.valid()) continue;
            file<<"express-v1 "<<i;
            for(int points:run.splits) file<<' '<<points;
            file<<' '<<run.collected<<' '<<run.gold<<' '<<run.misses<<' '<<run.grazes<<'\n';
            if(run.line.matches(run.splits)) {
                file<<"express-line-v1 "<<i;
                // The sign flags a score change. Position zero marks a
                // recovery gap, so it too may carry newly awarded points.
                int previous=0;
                for(const auto& m:run.line.marks) {
                    const int xy=m.x*ExpressTrace::Pitch+m.y;
                    if(previous==m.points) file<<' '<<xy;
                    else file<<' '<<(-1-xy)<<' '<<m.points;
                    previous=m.points;
                }
                file<<'\n';
            }
        }
        if(express.showGhost) file<<"express-ghost-v1 1\n";
        if(records.count()>1 || records.sequence) file<<"listening-v1 "<<records.mask<<' '<<int(records.sequence)<<'\n';
        file<<"controls-v1";
        for (const auto key : ControlKeys) file<<' '<<settings.get(key);
        file<<' '<<settings.get(Setting::Reentry)<<'\n';
        if(settings.language==Language::English) file<<"language-v1 en\n";
        file<<"bindings-v1";
        for(const int code:settings.controls.codes) file<<' '<<code;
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
