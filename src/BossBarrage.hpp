#pragma once

#include "Difficulty.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace neon {

struct Vec2 {
    float x{}, y{};
    bool operator==(const Vec2&) const = default;
};
enum class BulletKind { Needle, Orb, Diamond };
enum class BossSignature { None, Crossing, WingDive, RelayEcho, Counterflow, Seal,
                           Interference, Backscatter, Spillway, Maelstrom, RoseWindow, Palimpsest,
                           Doppler, PhaseKey, Siphon, Breakwater, Quire, Pendulum, Oculus, Rubric, Coda,
                           ScissorDive, ValveWake, GateLatch, RouteSwitch, RavenSlip,
                           TicketPunch, Perforation, FareFold, Tightrope, Slackline, Counterweight,
                           ForkProngs, BeatNote, Overtone, Bobline, Sounding, Mooring, WaxDrip, Signet, WickFlame,
                           BlockToken, WakeShadow, RelayMute, FloodLock, CarbonCopy,
                           SightWire, ParallaxFix, TransitClock, SplitPrism, Catalogue,
                           Meridian, BinaryStar, Occultation, SolarWind, Libration,
                           Apsis, Precession, Syzygy, Saros, FirstLight };

constexpr bool isObservatoryArt(BossSignature kind) {
    return kind>=BossSignature::SightWire && kind<=BossSignature::FirstLight;
}

constexpr bool hasOrderedPreview(BossSignature kind) {
    using enum BossSignature;
    return kind==RouteSwitch || kind==RelayEcho || kind==Catalogue || kind==Saros;
}

// The last 19% is deliberately blank. The third exposure must have finished
// before the first live round, even on Ultimate or after an interrupted cast.
struct PreviewExposure {
    int beat{-1};
    float progress{};
};
inline PreviewExposure orderExposure(float charge) {
    constexpr float exposure=.27f;
    if (charge<0.f || charge>=3.f*exposure) return {};
    const float index=charge/exposure;
    const int beat=static_cast<int>(index);
    return {beat,index-beat};
}

constexpr bool isEncore(BossSignature kind) {
    return kind>=BossSignature::BlockToken && kind<=BossSignature::CarbonCopy;
}

constexpr bool isMidbossSignature(BossSignature kind) {
    return (kind>=BossSignature::TicketPunch && kind<=BossSignature::WickFlame) ||
           (kind>=BossSignature::SightWire && kind<=BossSignature::Catalogue);
}

// Acceleration ends at the bend. A warning can therefore sample the entire
// flight, including the straight descent after a Raven feather has turned.
struct BarragePath {
    Vec2 origin{}, velocity{}, acceleration{};
    float curveTime{};
    BulletKind kind{};
    float turnRate{}, hold{}, turnAspect{1.f};
    bool extinguishAtBend{};

    Vec2 velocityAt(float time) const {
        const float bend = std::min(std::max(0.f,time-hold),curveTime);
        // The stored velocity is the launch velocity, including while a glyph waits.
        if (turnRate == 0.f) return {velocity.x + acceleration.x*bend, velocity.y + acceleration.y*bend};
        const float a = bend*turnRate, c = std::cos(a), s = std::sin(a);
        return {velocity.x*c - velocity.y*turnAspect*s, velocity.x/turnAspect*s + velocity.y*c};
    }

    Vec2 pointAt(float time) const {
        const float flight = std::max(0.f,time-hold);
        const float age = extinguishAtBend ? std::min(flight,curveTime) : flight;
        const float bend = std::min(age,curveTime);
        if (turnRate != 0.f && bend > 0.f) {
            const float a = turnRate*bend;
            // 2 sin²(a/2) avoids cancellation in 1-cos(a) over short simulation ticks.
            const float sh = std::sin(a*.5f), sx = std::sin(a)/turnRate, sy = 2.f*sh*sh/turnRate;
            const auto exit = velocityAt(time);
            return {origin.x + velocity.x*sx - velocity.y*turnAspect*sy + exit.x*(age-bend),
                    origin.y + velocity.x/turnAspect*sy + velocity.y*sx + exit.y*(age-bend)};
        }
        const float weight = bend * (age - .5f * bend);
        return {origin.x + velocity.x * age + acceleration.x * weight,
                origin.y + velocity.y * age + acceleration.y * weight};
    }
};

enum class OuterFigure { Columns, Signal, Pinion, Carrier, Surge, Leaves };

// The outer columns run alongside an encounter's own attack. The brief
// lateral stroke must finish on the same side of the advertised route.
struct EncounterCurtain {
    int sector{}, pulse{}, rows{}, columns{}, beforeGap{}, throughGap{};
    float width{}, safeLeft{}, safeRight{}, pace{};
    bool bends{};
    float lockX{-1.f};
    OuterFigure figure{OuterFigure::Columns};
    float height{640.f};
    enum class Gallery { None, Midboss, Boss };
    static constexpr float RankDelay=.086f;
    Gallery gallery{};
    BarragePath galleryPath(int col,int row) const;
    bool operator==(const EncounterCurtain&) const = default;

    int count() const { return rows * (beforeGap + columns - throughGap + int(lockX>=0.f)); }
    void refitWidth(float ratio) {
        width*=ratio; safeLeft*=ratio; safeRight*=ratio;
        if(lockX>=0.f) lockX*=ratio;
    }
    BarragePath path(int ray) const {
        const int active=beforeGap+columns-throughGap;
        const int stride=active+int(lockX>=0.f);
        const int row=ray/stride, lane=ray%stride;
        if(lane==active) {
            // The crossing shuts the old track; the buoy drops its sounding line.
            return {{lockX,-3.f-row*6.f},{0.f,(sector==1 ? 332.f : 294.f)*(1.f-.12f*row)},{},0.f,BulletKind::Diamond};
        }
        const int col=lane<beforeGap ? lane : lane+throughGap-beforeGap;
        if(gallery!=Gallery::None) return galleryPath(col,row);
        const float u=(col+.5f)/columns;
        if(figure!=OuterFigure::Columns) {
            const float x=width*u;
            const bool left=x<safeLeft;
            const float inner=left ? safeLeft : safeRight;
            const float rim=left ? 0.f : width;
            const float breadth=std::abs(rim-inner);
            const float bank=std::clamp(std::abs(x-rim)/std::max(1.f,breadth),0.f,1.f);
            const float inward=left ? 1.f : -1.f;
            float startY=4.f, exitX=x, fall=pace, bend=.68f, hold=0.f;
            BulletKind shape=BulletKind::Needle;
            switch(figure) {
            case OuterFigure::Signal:
                // The signals light in blocks of three. Each block launches as a unit.
                startY=6.f+11.f*(col%3); hold=.085f*((col/3+pulse)%4);
                fall*=1.48f; shape=row ? BulletKind::Needle : BulletKind::Diamond;
                break;
            case OuterFigure::Pinion:
                // The tip peels off the rotor first. Root and tip bank away together.
                startY=7.f+83.f*(1.f-bank); exitX-=inward*breadth*.55f*bank;
                fall*=1.18f+.55f*bank; hold=.23f*(1.f-bank); bend=.57f+.21f*bank;
                break;
            case OuterFigure::Carrier:
                // Two frequencies propagate from opposite ends of the glass.
                startY=14.f+24.f*(1.f+std::cos(bank*9.425f+pulse));
                fall*=1.45f+.35f*bank; shape=left ? BulletKind::Orb : BulletKind::Diamond;
                if(left==bool(pulse%2)) {startY=height-startY; fall=-fall;}
                break;
            case OuterFigure::Surge:
                // The tide rises from below; the next surge drains from overhead.
                startY=9.f+48.f*bank*bank; fall*=1.24f+.66f*bank;
                exitX-=inward*breadth*.39f*bank; shape=BulletKind::Orb;
                if(pulse%2==0) {startY=height-startY; fall=-fall;}
                break;
            case OuterFigure::Leaves:
                // A lifted page describes a V. Its ink sweeps out toward the margin.
                startY=16.f+62.f*std::abs(2.f*bank-1.f);
                exitX-=inward*breadth*.77f*bank; bend=.86f;
                fall*=1.24f+.55f*std::abs(2.f*bank-1.f); shape=BulletKind::Diamond;
                break;
            case OuterFigure::Columns: break;
            }
            // All five figures keep their horizontal motion between their launch tooth
            // and its own outside edge, even while an archived viewport is resized.
            const float vx=2.f*(exitX-x)/bend;
            return {{x,startY+(fall>0.f ? 5.f : -5.f)*row},{vx,fall*(1.f-.14f*row)},
                    {-vx/bend,0.f},vx==0.f ? 0.f : bend,shape,0.f,hold};
        }
        const float side=pulse%2 ? u : 1.f-u;
        float crest=0.f, drift=0.f;
        switch(sector) {
        case 1: crest=((col/3+pulse)%3)*.5f; break; // Stepped signal blocks.
        case 2: // Outside feathers flare on the leading wing.
            crest=std::abs(2.f*side-1.f); drift=(2.f*u-1.f)*(15.f+33.f*side); break;
        case 3: // Carrier waves leave alternating bands in opposite directions.
            crest=.5f+.5f*std::sin(12.56637f*u+pulse*1.2f); drift=27.f*(2.f*crest-1.f); break;
        case 4: // Each tide pushes broadside and eases into a straight fall.
            crest=side; drift=(pulse%2 ? -1.f : 1.f)*(22.f+17.f*side); break;
        default: // Paired leaves curl in opposite directions.
            crest=std::abs(std::sin(9.42478f*u+pulse*.37f)); drift=((row+col/4)%2 ? -1.f : 1.f)*23.f*crest; break;
        }
        const float speed=pace*(.86f+.41f*crest)*(1.f-.15f*row);
        const BulletKind kind=row==0 && (sector==2 || sector==5) ? BulletKind::Needle : BulletKind::Orb;
        const float x=width*u;
        if(!bends) return {{x,-3.f-row*6.f},{0.f,speed},{},0.f,kind};
        const float edge=std::min(5.f,x<safeLeft ? safeLeft*.5f : (width-safeRight)*.5f);
        const float dest=x<safeLeft ? std::clamp(x+drift,edge,safeLeft-edge)
                                   : std::clamp(x+drift,safeRight+edge,width-edge);
        const float bend=.94f+.19f*row;
        const float vx=2.f*(dest-x)/bend;
        return {{x,-3.f-row*6.f},{vx,speed},{-vx/bend,0.f},vx==0.f ? 0.f : bend,kind};
    }
};

// Normal flights use the same gap and number of rounds as the original
// columns. A rank is a contour on each side of the gap, not a collection
// of individually aimed shots. Read q from the outside rail to the aisle.
inline BarragePath EncounterCurtain::galleryPath(int col,int row) const {
    constexpr float pi=3.14159265f;
    const float x=width*(col+.5f)/columns;
    const bool left=col<beforeGap;
    const float breadth=left ? safeLeft : width-safeRight;
    const float q=std::clamp((left ? x : width-x)/breadth,0.f,1.f);
    const float hand=(pulse%2==0)==left ? 1.f : -1.f;
    const bool small=gallery==Gallery::Midboss;
    const float reply=row%2 ? -1.f : 1.f;
    const float z=std::abs(2.f*q-1.f);
    const int index=left ? col : columns-1-col;
    const int span=left ? beforeGap : columns-throughGap;
    float front{}, skew{}, delay{}, gravity{};
    BulletKind shape=BulletKind::Orb;
    switch(sector) {
    case 1: {
        // The clipper bites two V notches; three straight arms on the
        // crossing keeper's signal drop in turn, then lift in reverse.
        const float stair=std::min(2.f,std::floor(q*3.f))-1.f;
        const float tooth=span>=11 ? std::abs(2.f*z-1.f) : z;
        front=small ? reply*(2.f*tooth-1.f) : hand*stair;
        delay=small ? .035f*(1.f-tooth) : .033f*(1.f-front);
        shape=small ? (row==1 ? BulletKind::Orb : BulletKind::Diamond) :
                      ((index+1)%3==0 ? BulletKind::Diamond : BulletKind::Needle);
        break;
    }
    case 2: {
        // A cable hangs between contacts. The wide wing has a lifted
        // wrist and a trailing tip. The following rank folds inwards.
        const float cable=(std::cosh(1.45f*z)-1.f)/(std::cosh(1.45f)-1.f);
        front=small ? 1.f-2.f*cable : std::sin(1.55f*pi*q-.48f);
        skew=small ? hand*.36f : -.49f*reply;
        delay=.063f*(small ? z : 1.f-q);
        shape=(row==1)==small ? BulletKind::Needle : BulletKind::Orb;
        break;
    }
    case 3: {
        // Standing waves trade peaks and troughs across the fork. The
        // transmitter advances its carrier one third of a cycle per rank.
        const float phase=2.f*pi/3.f*(pulse-row);
        front=small ? hand*reply*std::cos(2.f*pi*q) : std::cos(3.f*pi*q+phase);
        skew=small ? -.32f*reply : .39f*std::sin(phase+pi*.5f);
        delay=.036f*(1.f-front);
        shape=small ? (row==0 ? BulletKind::Needle : BulletKind::Orb) :
                      (row==1 ? BulletKind::Diamond : BulletKind::Orb);
        break;
    }
    case 4: {
        // Buoys describe a semicircle. A sluice rolls a crest from
        // one bank to the other, gaining head in the first second.
        const float travel=hand>0.f ? q : 1.f-q;
        front=small ? 2.f*std::sqrt(1.f-z*z)-1.f : -std::cos(pi*(travel+.34f*row));
        delay=.072f*travel;
        skew=hand*(small ? .27f : .48f);
        gravity=small ? .12f : .26f;
        shape=small ? (row==1 ? BulletKind::Diamond : BulletKind::Orb) :
                      (row==0 ? BulletKind::Needle : BulletKind::Orb);
        break;
    }
    default: {
        // A wax drop has a single sharp tip. The cathedral repeats a
        // pointed arch made of two circular arcs, one pane per 8 teeth.
        const int panes=std::clamp(span/8,1,3);
        const float flank=std::abs(2.f*std::remainder(q*panes-.5f,1.f));
        const float arc=.5f*(1.f+flank);
        front=small ? 2.f*(1.f-z)*(1.f-z)-1.f : 2.f*std::sqrt((1.f-arc*arc)/.75f)-1.f;
        skew=small ? .29f*hand : -.32f*reply;
        delay=.058f*(small ? z : flank);
        shape=(small ? row==1 : flank<.18f) ? BulletKind::Diamond : BulletKind::Orb;
        break;
    }
    }
    // q + k q(1-q) fixes both ends. Its derivative stays above .5,
    // so no two neighbours pile into one clamped point on the safe lip.
    constexpr float bend=.96f;
    const float travel=(left ? 1.f : -1.f)*std::min(270.f,breadth)*skew*q*(1.f-q);
    const float vx=bends ? 2.f*travel/bend : 0.f;
    const float vy=pace*(1.063f+.155f*front-.136f*row);
    const float rise=bends ? gravity*pace : 0.f;
    return {{x,8.f},{vx,vy-rise},{-vx/bend,rise/bend},(vx!=0.f || rise!=0.f) ? bend : 0.f,
            shape,0.f,delay+RankDelay*row};
}

inline EncounterCurtain encounterCurtain(Difficulty rank,int sector,int pulse,float width,
                                        float safeLeft,float safeRight,bool technique) {
    struct Settings { int columns, rows, period; float clearance, pace; };
    constexpr std::array<Settings,5> ranks{{
        {0,0,1,0.f,0.f}, {12,1,3,66.f,156.f}, {18,1,1,54.f,164.f},
        {25,2,1,42.f,177.f}, {34,3,1,31.f,190.f}
    }};
    const auto s=sector==6 ? Settings{39,3,1,32.f,217.f} : ranks[difficultyIndex(rank)];
    if(s.rows==0) return {};
    EncounterCurtain c;
    c.sector=sector; c.pulse=pulse; c.width=width; c.pace=s.pace;
    c.bends=rank>=Difficulty::Hard;
    c.rows=pulse%s.period==s.period-1 ? s.rows : 0;
    // Fixed angular density on common layouts, with an upper bound on ultrawide.
    c.columns=std::clamp(int(std::lround(width*s.columns/480.f)),s.columns/2,s.columns*2);
    const float margin=s.clearance+(technique ? 8.f : 0.f);
    c.safeLeft=std::clamp(safeLeft-margin,0.f,width);
    c.safeRight=std::clamp(safeRight+margin,0.f,width);
    c.beforeGap=std::clamp(int(std::ceil(c.safeLeft/width*c.columns-.5f)),0,c.columns);
    c.throughGap=std::clamp(int(std::floor(c.safeRight/width*c.columns+.5f)),0,c.columns);
    return c;
}

enum class SealStroke { Paired, Reading, Down, Up };

struct SignaturePlan {
    BossSignature kind{};
    int beats{}, phase{}, side{1};
    float width{}, height{};
    Vec2 focus{};
    Difficulty difficulty{Difficulty::Normal};
    bool reprise{};
    bool legacyRecording{}; // Recorded trajectories predate the inner vortex's faster release.
    bool fullField{true};   // Kept with the recording so older drills retain their original sky.
    bool crossfireEnabled{true};
    bool revisedSteps{true}; // New flights use the revised sequence of openings.
    int routeVariant{}; // Chosen at the warning and held for every beat. Zero is the undrawn score.
    bool distinctFigures{true};
    bool authoredActions{true}; // A recorded exercise keeps the geometry and cue timing it was learned with.
    bool mobileCounter{true};
    bool fieldControl{true};
    bool liveAmmunition{true};
    bool phrasedBanks{true};
    bool signatureBanks{true}; // Flight records may predate individual side-bank contours.
    bool relayReplies{true};
    bool ruledSeal{true};
    float sealSightY{-1.f}; // Actual writing target; the ceremonial stamp retains its place on the plate.
    SealStroke sealStroke{SealStroke::Reading};

    bool operator==(const SignaturePlan&) const = default;

    bool hasActionVariant() const {
        using enum BossSignature;
        switch(kind) {
        case WingDive: return phase==1;
        case TicketPunch: case FareFold: case Tightrope: case Slackline:
        case ForkProngs: case Overtone: case Interference: case Bobline: case Mooring:
        case WaxDrip: case WickFlame: return true;
        default: return false;
        }
    }

    int orderedPreviewCount() const { return distinctFigures && beats>=3 && hasOrderedPreview(kind) ? 3 : 0; }
    bool trackingRailAim() const {
        return authoredActions && (kind==BossSignature::TicketPunch || (kind==BossSignature::WingDive && phase==1));
    }
    static constexpr float RailAimLock=.40f;
    bool railAction() const {
        using enum BossSignature;
        return trackingRailAim() || (authoredActions && (kind==FareFold || kind==Tightrope || kind==Slackline));
    }
    Vec2 railMark(int beat) const;
    Vec2 railSource(int beat) const;
    int railCount() const;
    BarragePath railPath(int beat,int ray) const;

    void setReprise(int volley) {
        reprise = phase==1 && volley>0 && (kind==BossSignature::RelayEcho ||
                    kind==BossSignature::Counterflow || kind==BossSignature::Seal);
    }
    bool advancedResponse() const { return phase>1 || reprise; }

    // The original scores were orchestrated for three bars. Reprising one on
    // a later bar must preserve its timing and its physical openings.
    int scoreLevel() const { return std::clamp(phase,1,3); }
    bool rulesMargin() const { return kind==BossSignature::Seal && phase==1 && ruledSeal && !legacyRecording; }
    Vec2 sealSight() const { return {focus.x,rulesMargin() && sealSightY>=0.f ? sealSightY : focus.y}; }
    int ribbonCount() const { return 5*(5+int(difficulty)+2*scoreLevel()); }
    static constexpr float SealLock=.55f, SealMuzzleY=58.f;
    void lockSealStroke(float pilotY,float velocityY,float untilStrike) {
        const float intercept=pilotY+velocityY*untilStrike;
        sealStroke=intercept<SealMuzzleY ? SealStroke::Up : SealStroke::Down;
    }
    int marginTips() const { return sealStroke==SealStroke::Paired ? 2 : 1; }
    int marginDrops(int beat) const { return rulesMargin() && beat==1 ? marginTips()*(1+(int(difficulty)+1)/2) : 0; }
    int authoredBeats() const;
    Vec2 pumpOffset() const;
    static float pumpStroke(float age) {
        const float t=std::clamp(age/.44f,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }
    bool overheadChannel() const {
        // Above the nose, a broadside opening could lead through the hull.
        return revisedSteps && (kind==BossSignature::PhaseKey || kind==BossSignature::Breakwater) &&
               focus.y < 98.f && std::abs(focus.x-width*.5f) < width*.36f;
    }
    float recoveryAfterLastBeat() const;
    Vec2 readPoint(int beat) const;
    Vec2 refugePoint(int beat) const;
    // A wing, a local echo or a breaking wave still crosses the last opening just after
    // release. Preview the next gap immediately, but keep the active mark on
    // the previous gap until the tail clears the ship, even on Easy.
    static constexpr float OpeningReleaseHold = .20f;
    int markedOpeningBeat(int beat,float progress) const {
        if(beat<=0 || !revisedSteps) return beat;
        if(isObservatoryArt(kind))
            return progress*(delay(beat)-delay(beat-1))<.45f ? beat-1 : beat;
        float hold=0.f;
        switch(kind) {
        case BossSignature::TicketPunch: hold=railAction() ? .23f : 0.f; break;
        case BossSignature::Slackline: hold=railAction() ? .25f : 0.f; break;
        case BossSignature::ForkProngs: case BossSignature::Interference:
        case BossSignature::Bobline: case BossSignature::Mooring: case BossSignature::Overtone:
            if(authoredActions && distinctFigures) hold=kind==BossSignature::Overtone?.43f:.31f;
            break;
        case BossSignature::WaxDrip: hold=authoredActions ? .31f : 0.f; break;
        case BossSignature::WickFlame: hold=authoredActions ? .34f : 0.f; break;
        case BossSignature::Oculus: hold=distinctFigures ? .47f : 0.f; break;
        case BossSignature::Maelstrom:
            if(distinctFigures && beat==1) return 0; // Stand upstream until the pressure arrives.
            return beat;
        case BossSignature::BlockToken: hold=.40f; break;
        case BossSignature::FloodLock: hold=.72f; break;
        case BossSignature::Doppler: case BossSignature::RavenSlip:
            if(beat==2) hold=OpeningReleaseHold;
            break;
        case BossSignature::Breakwater: case BossSignature::WakeShadow:
        case BossSignature::CarbonCopy: case BossSignature::RelayMute:
            hold=OpeningReleaseHold;
            break;
        default: return beat;
        }
        return progress*(delay(beat)-delay(beat-1))<hold ? beat-1 : beat;
    }
    EncounterCurtain fieldCurtain(int sector,int beat) const;
    float scoreDelay(int beat) const;
    Vec2 scoreAnchor(int beat) const;
    int scoreCount(int beat) const;
    BarragePath scorePath(int beat, int ray) const;

    float delay(int beat) const {
        if (kind >= BossSignature::Interference) return scoreDelay(beat);
        switch (kind) {
        case BossSignature::Crossing: return beat * .53f;
        case BossSignature::WingDive: return beat * .68f;
        case BossSignature::RelayEcho:
            if(distinctFigures) return beat*.85f*difficultyTuning(difficulty).warningTime;
            return !advancedResponse() ? beat * .43f : beat == 1 ? .28f : beat * .46f;
        case BossSignature::Counterflow: return beat * (advancedResponse() ? .73f : .56f);
        case BossSignature::Seal: return beat < 2 ? beat * .39f : .94f + (beat - 2) * .49f;
        default: return 0.f;
        }
    }
    // Later beats start their sweep at the preceding release. Rendering and firing
    // read this same score clock, including the small fixed-tick roundoff at its end.
    float beatProgress(int beat,float age) const {
        const float end=delay(beat);
        if(age+.00001f>=end) return 1.f;
        const float start=delay(beat-1);
        return std::clamp((age-start)/(end-start),0.f,1.f);
    }
    float trainHalfWidth() const { return std::min(width * .09f, 23.f + 2.f * int(difficulty)); }
    float gateHalfHeight() const { return 48.f * difficultyTuning(difficulty).gateWidth; }
    float gateY(int beat) const {
        const float shift = !advancedResponse() || beat == 0 ? 0.f : 55.f * side;
        const float gap = gateHalfHeight();
        return std::clamp(focus.y + shift, gap + 6.f, height - gap - 6.f);
    }
    Vec2 anchor(int beat) const {
        if(railAction()) return railSource(beat);
        if (kind >= BossSignature::Interference) return scoreAnchor(beat);
        const float bank = (beat == 0 ? 1.f : -1.f) * side;
        switch (kind) {
        case BossSignature::Crossing: {
            const float margin = std::min(width * .45f, trainHalfWidth() + 5.f);
            return {std::clamp(focus.x + beat * side * std::min(91.f, width * .2f), margin, width-margin), 5.f};
        }
        case BossSignature::WingDive: return {width * (.5f - .43f * bank), 96.f + beat * 18.f};
        case BossSignature::RelayEcho: {
            const float y=beat==1 ? 110.f : 166.f;
            return {width * (.5f + (beat-1) * side * .28f), distinctFigures && focus.y<height*.5f ? height-y : y};
        }
        case BossSignature::Counterflow: return {bank > 0.f ? 5.f : width-5.f, gateY(beat)};
        case BossSignature::Seal:
            if (beat >= 2) return focus;
            return {std::clamp(focus.x - bank * std::min(width * .37f, 190.f), width*.05f, width*.95f),
                    std::max(43.f, focus.y - 260.f + beat * 25.f)};
        default: return {};
        }
    }
    Vec2 echoTarget(int beat) const {
        if(kind==BossSignature::RelayEcho && distinctFigures) {
            const float inward=focus.x<width*.5f ? 1.f : -1.f;
            const float step=std::min(54.f,width*.105f);
            return {std::clamp(focus.x+inward*step*(.80f+beat),11.f,width-11.f),focus.y};
        }
        if (!advancedResponse()) {
            if(kind==BossSignature::RelayEcho && difficulty==Difficulty::Ultimate && fullField && crossfireEnabled && !legacyRecording) {
                const float sign=focus.x<width*.5f ? 1.f : -1.f;
                return {focus.x+sign*std::min(32.f,width*.095f),focus.y};
            }
            return focus;
        }
        // The returning signal steps towards the open half of the street in two
        // walkable hops. Don't keep aiming at the pilot once the call is shown.
        const float inward = focus.x < width*.5f ? 1.f : -1.f;
        const float walk = std::min(57.f, width*.115f);
        return {focus.x + beat*walk*inward, focus.y};
    }
    bool relayTrio() const {
        return kind==BossSignature::RelayEcho && phase==1 && distinctFigures && relayReplies && !legacyRecording;
    }
    int relayVoices() const { return 2*(2+int(difficulty)); }
    int relayChords() const { return 2+(difficulty>=Difficulty::Hard)+(difficulty==Difficulty::Ultimate); }
    float relayAnswerSpacing() const { return .38f-.018f*int(difficulty); }
    Vec2 relayStation(int beat) const;
    BarragePath relayReply(int beat,int ray) const;
    float openAngle(int beat) const {
        if (kind == BossSignature::Seal) {
            // The stamp always breaks towards open air, including while a pilot
            // is hugging the bottom or a side wall. Its two impressions overlap.
            const float inward = focus.x < width*.5f ? .34f : -.34f;
            return std::atan2(focus.y > height*.55f ? -1.f : 1.f,inward) + (beat == 2 ? -.16f : .16f)*side;
        }
        const auto center = anchor(beat), target = echoTarget(beat);
        return std::atan2(target.y - center.y, target.x - center.x);
    }
    float openHalfAngle(int beat) const {
        const float scale = difficultyTuning(difficulty).gateWidth;
        if (kind == BossSignature::Seal) return .60f*scale;
        const auto p = echoTarget(beat), a = anchor(beat);
        const float distance = std::hypot(a.x-p.x, a.y-p.y);
        // Give a nearby receiver physical clearance from both gap edges.
        const float nearGap = std::asin(std::min(.97f, 18.f/std::max(1.f,distance)));
        return std::max(nearGap, !advancedResponse() ? .42f*scale : std::atan2(45.f*scale,std::max(1.f,distance)));
    }
    float waterPitch() const { return 21.f / difficultyTuning(difficulty).rayCount; }
    int upperRows(int beat) const { return 1 + int((gateY(beat) - gateHalfHeight() - 6.f) / waterPitch()); }
    int count(int beat) const {
        if(railAction()) return railCount();
        if (kind >= BossSignature::Interference) return scoreCount(beat);
        const int rank = int(difficulty);
        switch (kind) {
        case BossSignature::Crossing: return 3 * (4 + rank);
        case BossSignature::WingDive: return 9 + 2*rank;
        case BossSignature::RelayEcho: return 19 + 4*rank + 2*(scoreLevel()-1) + int(distinctFigures)
                                           + (relayTrio() ? relayVoices()*relayChords() : 0);
        case BossSignature::Counterflow:
            return upperRows(beat) + 1 + int((height - 6.f - gateY(beat) - gateHalfHeight()) / waterPitch());
        case BossSignature::Seal: return beat < 2 ? ribbonCount()+marginDrops(beat) : 20 + 4*rank + (beat-2)*5;
        default: return 0;
        }
    }
    BarragePath path(int beat, int ray) const {
        if(railAction()) return railPath(beat,ray);
        if (kind >= BossSignature::Interference) return scorePath(beat,ray);
        constexpr float tau = 6.2831853f;
        const auto center = anchor(beat);
        const int total = count(beat);
        const float speed = difficultyTuning(difficulty).bulletSpeed;
        if (kind == BossSignature::Crossing) {
            const float lane = 2.f * (ray % (total/3)) / (total/3 - 1) - 1.f;
            return {{center.x + lane*trainHalfWidth(), center.y - 10.f*(ray/(total/3))},
                    {0.f, (440.f + beat*65.f)*speed}, {}, 0.f, beat == 0 ? BulletKind::Diamond : BulletKind::Needle};
        }
        if (kind == BossSignature::WingDive) {
            const float lane = 2.f * ray/(total-1) - 1.f;
            const float bank = center.x < width*.5f ? 1.f : -1.f;
            const float bend = .68f/speed;
            const float endX = width * (.5f + .09f*bank + .16f*lane);
            const Vec2 exit{(lane*78.f - bank*33.f)*speed, (332.f + 18.f*(1.f-std::abs(lane)))*speed};
            const Vec2 start{2.f*(endX-center.x)/bend - exit.x, (57.f + 20.f*std::abs(lane))*speed};
            return {center, start, {(exit.x-start.x)/bend, (exit.y-start.y)/bend}, bend,
                    beat ? BulletKind::Needle : BulletKind::Diamond};
        }
        if (kind == BossSignature::RelayEcho || (kind == BossSignature::Seal && beat >= 2)) {
            const bool stations=kind==BossSignature::RelayEcho && distinctFigures;
            const int replies=relayTrio() ? relayVoices()*relayChords() : 0;
            const int ringCount=total-int(stations)-replies;
            if(stations && ray==total-1) {
                // Each call strikes the previous receiver after its ring releases.
                // Players really have to leave each lit pad, even if they start on a wall.
                const auto former=beat ? echoTarget(beat-1) : focus;
                const float dir=former.y<height*.5f ? -1.f : 1.f;
                const float run=std::min(131.f,dir>0.f ? former.y-4.f : height-former.y-4.f);
                const Vec2 pin=relayTrio() ? relayStation(beat) : Vec2{former.x,former.y-dir*run};
                return {pin,{(former.x-pin.x)*speed/.54f,(former.y-pin.y)*speed/.54f},{},0.f,BulletKind::Needle};
            }
            if(replies && ray>=ringCount) return relayReply(beat,ray-ringCount);
            const float gap = openHalfAngle(beat);
            const float angle = openAngle(beat) + gap + ray*(tau-2.f*gap)/(ringCount-1);
            float pace = kind == BossSignature::Seal ? 183.f + 34.f*(beat-2) : 168.f + 18.f*beat;
            if (stations) {
                const auto pad=echoTarget(beat);
                pace=std::max(1.f,std::hypot(pad.x-center.x,pad.y-center.y)-17.f)/.54f;
            } else if (kind == BossSignature::RelayEcho && advancedResponse()) {
                const auto target = echoTarget(beat);
                // Return to the listening point on the announced rhythm even if
                // one transmitter is much further away on a wide playfield.
                pace = std::clamp((std::hypot(target.x-center.x,target.y-center.y)-17.f)/1.75f, 110.f, 850.f);
            }
            pace *= speed;
            const Vec2 radial{std::cos(angle),std::sin(angle)};
            return {{center.x + 17.f*radial.x, center.y + 17.f*radial.y}, {radial.x*pace, radial.y*pace}, {}, 0.f,
                    beat % 2 ? BulletKind::Diamond : BulletKind::Orb};
        }
        if (kind == BossSignature::Counterflow) {
            const int upper = upperRows(beat);
            const float y = ray < upper ? gateY(beat)-gateHalfHeight()-ray*waterPitch() :
                                          gateY(beat)+gateHalfHeight()+(ray-upper)*waterPitch();
            const float pace = std::clamp(width*.96f, 425.f, 1120.f)*speed;
            return {{center.x, y}, {center.x < width*.5f ? pace : -pace, 0.f}, {}, 0.f,
                    beat ? BulletKind::Diamond : BulletKind::Orb};
        }
        // Two parallel ribbons cross the point fixed during the warning. Later
        // phases stamp a broken ring on that same point after the second stroke.
        const auto sight=sealSight();
        if(ray>=ribbonCount() && marginDrops(beat)) {
            // The pen follows one half of the marked column. A v14 recording
            // still prints both sides, with its original paired pulse timing.
            const int tip=ray-ribbonCount();
            const bool up=sealStroke==SealStroke::Up || (sealStroke==SealStroke::Paired && tip%2);
            return {{sight.x,SealMuzzleY},{0.f,(up ? -365.f : 445.f)*speed},{},0.f,BulletKind::Needle,
                    0.f,.105f*(tip/marginTips())};
        }
        const float dx = sight.x-center.x, dy = sight.y-center.y;
        const float length = std::max(1.f, std::hypot(dx,dy));
        const Vec2 unit{dx/length,dy/length};
        const int columns = ribbonCount()/5;
        const int layer = ray/columns;
        const float offset = (2.f*(ray%columns)/(columns-1) - 1.f) * (13.f + 3.5f*layer);
        const float tail = 7.f*layer;
        // Hot nib, wet stroke, then a slow trail of ink along the same line.
        // The trace remains visible under the next volley without sealing a new lane.
        constexpr float inkSpeed[]{1.f, .84f, .67f, .47f, .30f};
        const float pace = (beat == 0 ? 505.f : 415.f)*speed*inkSpeed[layer];
        return {{center.x - unit.y*offset-unit.x*tail,center.y+unit.x*offset-unit.y*tail},
                {unit.x*pace,unit.y*pace}, {}, 0.f, layer >= 3 ? BulletKind::Orb : beat ? BulletKind::Diamond : BulletKind::Needle};
    }
    void refitWidth(float ratio) {
        width *= ratio;
        focus.x *= ratio;
    }
};

} // namespace neon

#include "RelayEchoReplies.inl"
#include "LateBossBarrage.inl"
