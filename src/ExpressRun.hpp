#pragma once

#include "BossBarrage.hpp"
#include "Difficulty.hpp"
#include "Pilots.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace neon {

// Track a past run by combat time. Deathbomb freezes, pauses and menus
// add no samples. Races compare like for like even after a restart.
struct ExpressTrace {
    struct Mark {
        int x{},y{},points{};
        bool operator==(const Mark&) const = default;
        bool visible() const { return x>0; }
    };
    // Quarter-unit positions on the 60 Hz game clock preserve even a
    // single-frame turn. Sample score differences at a readable 10 Hz.
    static constexpr int Frequency=60, Count=90*Frequency+1;
    static constexpr int Scale=4, Pitch=4096;
    std::vector<Mark> marks;
    bool operator==(const ExpressTrace&) const = default;
    bool complete() const { return marks.size()==Count; }

    void sample(double clock,Vec2 p,int score,bool hidden) {
        const int due=at(clock);
        const Mark mark{hidden?0:int(std::lround(p.x*Scale)),hidden?0:int(std::lround(p.y*Scale)),score};
        if(int(marks.size())<=due) marks.resize(due+1,mark);
        else if(due==int(marks.size())-1) marks.back()=mark; // Resolved on a split boundary.
    }
    int at(double clock) const { return std::clamp(int((clock+.000001)*Frequency),0,Count-1); }
    // Do not interpolate through a wreck or trace a false shortcut to respawn.
    bool position(double clock,Vec2& p) const {
        if(!complete() || clock<0.) return false;
        const int i=at(clock);
        const auto& a=marks[i];
        const auto& b=marks[std::min(i+1,Count-1)];
        if(!a.visible() || !b.visible()) return false;
        const float f=std::clamp(float(clock*Frequency-i),0.f,1.f);
        p={(a.x+(b.x-a.x)*f)/Scale,(a.y+(b.y-a.y)*f)/Scale};
        return true;
    }
    bool matches(const std::array<int,3>& splits) const {
        if(!complete() || marks.front().points!=0) return false;
        int last=0;
        for(const auto& m:marks) {
            if(m.x<0 || m.y<0 || m.x>480*Scale || m.y>640*Scale || (m.x==0)!=(m.y==0) || m.points<last) return false;
            last=m.points;
        }
        for(int i=0;i<3;++i) if(marks[(i+1)*30*Frequency].points!=splits[i]) return false;
        return true;
    }
};

// One run per pilot is the reference for all three splits. Mixing individually
// fastest sectors would show a rival the player never actually flew against.
struct ExpressScore {
    std::array<int,3> splits{};
    int collected{},gold{},misses{},grazes{};
    ExpressTrace line{};
    bool operator==(const ExpressScore&) const = default;
    int score() const { return splits.back(); }
    bool valid() const {
        return score()>0 && splits[0]>=0 && splits[0]<=splits[1] && splits[1]<=score() &&
               collected>=0 && collected<=15 && gold>=0 && gold<=collected &&
               misses>=0 && misses<=100 && grazes>=0 && grazes<=1000000;
    }
};

struct ExpressRecords {
    std::array<ExpressScore,pilots.size()> personal{};
    bool showGhost{};
    bool operator==(const ExpressRecords&) const = default;
    const ExpressScore& best(Pilot pilot) const { return personal[static_cast<unsigned>(pilot)]; }
    void credit(Pilot pilot,const ExpressScore& run) {
        auto& saved=personal[static_cast<unsigned>(pilot)];
        const bool recordTie=run.score()==saved.score() && !saved.line.complete() && run.line.complete();
        if(run.valid() && (run.score()>saved.score() || recordTie)) saved=run;
    }
};

struct ExpressRun {
    static constexpr float Sector=30.f, Duration=3*Sector, Interval=6.f, Entry=.7f, Travel=4.8f;
    static constexpr float Radius=26.f;
    static constexpr int CleanBonus=6000, ChainLimit=4;
    enum class Step { Off, Select, Flying, Arrived };
    Step step{};
    Difficulty previousRank{};
    ExpressScore record{}, result{};
    std::array<int,15> stamps{}; // 0 pending, -1 missed, 1-3 by pickup band
    std::array<int,3> hits{};
    int chain{},bestChain{},finished{},ticketPoints{},lastFare{},lastIndex{-1};
    float receipt{},lapFlash{},recovery{};
    Vec2 stampedAt{};
    double clock{};
    bool selected() const { return step==Step::Select; }
    bool flying() const { return step==Step::Flying; }
    bool entered() const { return flying() || step==Step::Arrived; }
    int index() const { return std::clamp(int(clock/Interval),0,14); }
    int lap() const { return index()/5; }
    float remaining() const { return std::max(0.f,Duration-float(clock)); }
    float age() const { return float(clock-Interval*index()); }
    float progress() const { return std::clamp((age()-Entry)/Travel,0.f,1.f); }
    bool visible() const { return flying() && !stamps[index()] && age()<Entry+Travel; }
    bool available() const { return visible() && age()>=Entry && recovery<=0.f; }
    bool newRecord() const { return finished==3 && result.score()>record.score(); }
    // Use the same tenth of a second on both runs. Otherwise an identical
    // route would flash a lead after every single kill or ticket.
    int pace() const {
        const auto size=std::min(result.line.marks.size(),record.line.marks.size());
        if(!size) return 0;
        constexpr auto period=ExpressTrace::Frequency/10;
        const auto i=(size-1)/period*period;
        return result.line.marks[i].points-record.line.marks[i].points;
    }
    int nextChain() const { return std::min(chain+1,ChainLimit); }
    int tier() const { return band(progress()); }
    static int band(float progress) { return progress<.33f?3:progress<.66f?2:1; }
    static int price(int tier,int multiplier) { return (tier==3?1200:tier==2?700:350)*multiplier; }

    // A promise to the player. The quote expires at the same band edge
    // as the actual fare. A hit can lock out the rest of a ticket's trip.
    struct Offer {
        enum State { Waiting, Recovering, Open, Complete } state;
        int points;
        float seconds;
    };
    Offer offer() const {
        if(available()) return {Offer::Open,price(tier(),nextChain()),Entry+Travel-age()};
        if(visible() && age()+recovery<Entry+Travel)
            return {recovery>0.f?Offer::Recovering:Offer::Waiting,0,std::max(Entry-age(),recovery)};
        if(!flying() || index()+1>=int(stamps.size())) return {Offer::Complete,ticketPoints,0.f};
        return {Offer::Waiting,0,std::max(Interval+Entry-age(),recovery)};
    }

    // Deliberate, mirrored routes. One metro line per lap: a straight
    // descent, a crossing and an S bend. The uncollected ticket follows
    // the same curve used by the preview and the multiplier boundaries.
    Vec2 path(float u,float width) const {
        constexpr std::array lanes{.50f,.24f,.76f,.32f,.68f, .23f,.77f,.36f,.64f,.23f, .64f,.36f,.64f,.36f,.5f};
        const float home=lanes[index()];
        constexpr float pi=3.14159265359f;
        float x=home;
        if(lap()==1) x=std::lerp(home,1.f-home,.5f-.5f*std::cos(pi*u));
        // Cross the centre in the gold band and separate on the way out.
        // Four consecutive late seals used to run straight over the respawn.
        if(lap()==2) x=home+(home>.5f?-1.f:1.f)*.18f*std::sin(2.f*pi*u);
        return {x*width,130.f+474.f*u};
    }
    // The story hands this track to a radio camera. Here the pilot keeps
    // accelerating through the same turnout. Match the speed at the joint
    // with a Hermite tangent, then integrate a smooth gain at each split.
    static double travelBeyondApproach(double seconds,double junction,double approach) {
        constexpr double cruise=91.;
        const double t=seconds-junction;
        if(t<0.) {
            const double u=std::clamp(1.+t/approach,0.,1.);
            return cruise*approach*u*u*(u-1.);
        }
        const auto gain=[seconds](double start,double rise,double speed) {
            const double age=std::max(0.,seconds-start);
            const double u=std::min(1.,age/rise);
            return speed*(rise*u*u*u*(1.-.5*u)+std::max(0.,age-rise));
        };
        return cruise*t+gain(Sector-1.8,3.6,28.)+gain(2.*Sector-1.8,3.6,33.)
            +gain(Duration-8.,7.,45.);
    }
    void hit() {
        ++result.misses;
        ++hits[std::min(2,finished)];
        chain=0;
        recovery=1.45f;
    }
    int collect() {
        const int grade=tier();
        stamps[index()]=grade;
        ++result.collected;
        if(grade==3) ++result.gold;
        chain=nextChain();
        bestChain=std::max(bestChain,chain);
        lastIndex=index();
        lastFare=price(grade,chain);
        ticketPoints+=lastFare;
        receipt=.86f;
        return lastFare;
    }
};

} // namespace neon
