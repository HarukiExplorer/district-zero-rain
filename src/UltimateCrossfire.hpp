#pragma once

#include "BossBarrage.hpp"

namespace neon {

// Coordinates are composed on the original 480-unit glass, then projected onto
// the current field. A locked fan therefore stretches with its warning on resize.
struct CrossfireBank {
    Vec2 port;
    float speed, aperture, bend;
    BulletKind kind;
};

struct CrossfirePair { CrossfireBank lead, answer; };

inline constexpr std::array<CrossfirePair,12> crossfireVoices{{
    {{{40,159},220,.28f, 42,BulletKind::Diamond},{{436,200},282,.28f,-42,BulletKind::Needle}}, // Ticket jaws
    {{{70, 48},318,.82f,  0,BulletKind::Needle}, {{468,428},221,.85f,  0,BulletKind::Diamond}}, // Crossing rails
    {{{84, 30},237,.81f, 25,BulletKind::Orb},    {{453,226},307,.18f,-60,BulletKind::Needle}}, // Cable and weight
    {{{30,109},342,.13f, 88,BulletKind::Needle}, {{447,161},253,.42f,-86,BulletKind::Diamond}}, // Folded wings
    {{{44,276},252,.33f, 21,BulletKind::Diamond},{{399, 54},307,.55f,-21,BulletKind::Orb}}, // Tuning fork
    {{{18,391},283,.78f,  0,BulletKind::Orb},    {{365, 43},238,.30f, 53,BulletKind::Needle}}, // Echo and carrier
    {{{95, 29},304,.70f,  0,BulletKind::Needle}, {{462,370},224,.43f, 63,BulletKind::Orb}}, // Sounding and swell
    {{{14,404},256,.72f, 66,BulletKind::Orb},    {{418, 73},327,.25f,-74,BulletKind::Diamond}}, // Cross-current
    {{{93, 42},214,.14f, 68,BulletKind::Orb},    {{455,303},316,.85f,  0,BulletKind::Diamond}}, // Wax and stamp
    {{{13,449},291,.68f, 28,BulletKind::Diamond},{{284, 32},348,.48f,-36,BulletKind::Needle}}, // Horizontal and vertical nibs
    {{{54,113},306,.61f,48,BulletKind::Diamond},{{417,246},358,.68f,-33,BulletKind::Needle}},  // Twin sights
    {{{39,210},338,.74f,65,BulletKind::Orb},{{424,82},365,.58f,-56,BulletKind::Diamond}}       // Equatorial mounts
}};

struct UltimateCrossfire {
    int sector{}, phase{}, pulse{}, wing{};
    bool midboss{};
    BossSignature movement{};
    float width{}, height{640.f}, clearance{};
    Vec2 focus{}, gap{};
    // Some main attacks request a second step before the previous beat clears.
    // Retain the overlapping marks, not an empty strip across the whole screen.
    std::array<Vec2,4> marks{};
    int markCount{};
    bool operator==(const UltimateCrossfire&) const = default;

    int count() const { return 4*wing; }
    int guideRay(int bank) const { return bank*2*wing+wing; }
    void refitWidth(float ratio) {
        width*=ratio; focus.x*=ratio; gap.x*=ratio;
        for(int i=0;i<markCount;++i) marks[i].x*=ratio;
    }

    BarragePath path(int ray) const {
        const int bank=ray/(2*wing), lane=ray%(2*wing);
        const int rank=lane<wing ? wing-1-lane : lane-wing;
        const float edge=lane<wing ? -1.f : 1.f;
        const float aspect=width/480.f;
        const Vec2 target{gap.x/aspect,gap.y}, lock{focus.x/aspect,focus.y};
        const auto& pair=crossfireVoices[(sector-1)*2+int(!midboss)];
        auto voice=bank ? pair.answer : pair.lead;
        Vec2 port=voice.port;
        if((phase+pulse)%2) port.x=480.f-port.x;
        if(target.y<height*.43f) port.y=height-port.y;
        const bool lastBar=sector==5 && !midboss && phase==8 && movement==BossSignature::None;
        if(lastBar) {
            // From the last bar's two pen rests, the short horizontal stroke
            // meets the descending pen before the next shutter crosses the page.
            const float hand=lock.x<155.f ? 1.f : lock.x>325.f ? -1.f : (pulse/2%2 ? 1.f : -1.f);
            const float fromAbove=lock.y>height*.45f ? -1.f : 1.f;
            port={std::clamp(lock.x+hand*(bank?-68.f:166.f),8.f,472.f),
                  std::clamp(lock.y+fromAbove*(bank?166.f:44.f),8.f,height-8.f)};
            voice.speed=bank?389.f:354.f;
        }
        // Check the whole approach before lighting a transmitter. The last
        // relay mark may be far from the pilot who is still at the first.
        const auto nearRoute=[&](Vec2 transmitter) {
            float closest=std::hypot(transmitter.x-target.x,transmitter.y-target.y);
            for(int i=0;i<markCount;++i)
                closest=std::min(closest,std::hypot(transmitter.x-marks[i].x/aspect,transmitter.y-marks[i].y));
            return closest;
        };
        if(!lastBar && nearRoute(port)<205.f) {
            const Vec2 opposite{480.f-port.x,port.y};
            port=nearRoute(opposite)>=205.f ? opposite : Vec2{opposite.x,height-opposite.y};
        }
        const float run=std::max(1.f,std::hypot(target.x-port.x,target.y-port.y));
        const Vec2 forward{(target.x-port.x)/run,(target.y-port.y)/run};
        const Vec2 across{-forward.y,forward.x};
        const auto cross=[&](Vec2 p){return (p.x-target.x)*across.x+(p.y-target.y)*across.y;};
        float reach=0.f, depth=0.f;
        for(int i=0;i<markCount;++i) {
            const Vec2 mark{marks[i].x/aspect,marks[i].y};
            reach=std::max(reach,edge*cross(mark));
            depth=std::max(depth,std::abs((mark.x-target.x)*forward.x+(mark.y-target.y)*forward.y));
        }
        // A fan is narrower upstream. Reserve room for the entire marked step
        // when the echo wants the pilot to walk toward a broadcaster.
        // These banks are composed on 480 units. A ship's hit radius and the
        // three actual receiver pads keep their world size in narrow layouts.
        const float receiverClearance=movement==BossSignature::RelayMute ? clearance/std::min(1.f,aspect) : clearance;
        const float margin=receiverClearance+depth*.25f;
        const float pitch=(midboss?23.f:21.f)+(bank?3.f:0.f);
        const float offset=edge*(reach+margin+rank*pitch);

        float accent=0.f, delay=0.f;
        switch(sector) {
        case 1: // Ticket teeth alternate; the signal rifles fire in blocks of three.
            accent=midboss ? float(rank%2) : float(rank%3)*.5f;
            delay=(midboss?.11f:.16f)*accent;
            break;
        case 2: // The tip of each wing peels off after its root.
            accent=float(rank)/std::max(wing-1,1);
            delay=(midboss?.18f:.32f)*(bank ? 1.f-accent : accent);
            break;
        case 3: // The echo repeats on the other frequency in antiphase.
            accent=.5f+.5f*std::cos((rank+bank+pulse)*2.0943951f);
            delay=(midboss?.13f:.24f)*accent;
            break;
        case 4: // Sequential soundings give way to a broad, accelerating swell.
            accent=float((midboss ? rank : wing-1-rank)%4)/3.f;
            delay=(midboss?.10f:.23f)*accent;
            break;
        default: // Paired seals and a three-stroke nib.
            accent=float((rank+(bank?pulse:0))%(midboss?2:3))/(midboss?1.f:2.f);
            delay=(midboss?.17f:.21f)*accent;
        }
        const float step=9.f+19.f*accent;
        Vec2 start{port.x+across.x*offset*voice.aperture+forward.x*step,
                   port.y+across.y*offset*voice.aperture+forward.y*step};
        start.x=std::clamp(start.x,2.f,478.f);
        start.y=std::clamp(start.y,3.f,height-3.f);
        Vec2 dest{target.x+across.x*offset,target.y+across.y*offset};
        // The inside nib catches a pilot who keeps firing from the old lock.
        // Keep it on the outside of every promised signature mark.
        if(rank==0 && edge*cross(lock)>reach+margin+3.f) dest=lock;
        if(ray==guideRay(1)) {
            // A single trailing feather pins the square below the wing. The
            // echo uses this carrier on its opening call; returning receivers
            // still need the entire horizontal walk between their stations.
            const bool pin=movement==BossSignature::WingDive ||
                           (movement==BossSignature::RelayEcho && markCount && marks[0].x==marks[markCount-1].x);
            if(pin) {
                const float dy=lock.y>height*.5f ? -164.f : 164.f;
                return {{focus.x,focus.y+dy},{0.f,-dy/.58f},{},0.f,voice.kind};
            }
            if(sector==4 && !midboss && phase==1 && movement==BossSignature::None) {
                const float dx=(lock.x<240.f ? 1.f : -1.f)*151.f;
                return {{(lock.x+dx)*aspect,focus.y},{-dx*aspect/.44f,0.f},{},0.f,BulletKind::Diamond};
            }
        }
        const float length=std::max(1.f,std::hypot(dest.x-start.x,dest.y-start.y));
        const float speed=voice.speed*(1.f+.12f*accent+.012f*std::min(phase-1,7));
        const float time=length/speed;
        const float bend=std::min(.55f,time*.45f);
        const float drift=voice.bend*edge*(.45f+.55f*accent);
        const Vec2 acceleration{across.x*drift,across.y*drift};
        const float lead=bend*(1.f-.5f*bend/time);
        const Vec2 velocity{(dest.x-start.x)/time-acceleration.x*lead,
                            (dest.y-start.y)/time-acceleration.y*lead};
        return {{start.x*aspect,start.y},{velocity.x*aspect,velocity.y},
                {acceleration.x*aspect,acceleration.y},bend,voice.kind,0.f,delay+(bank?.17f:0.f)};
    }
};

inline UltimateCrossfire normalCrossfire(Difficulty difficulty,int sector,bool midboss,int phase,int volley,float width,Vec2 focus) {
    if(difficulty!=Difficulty::Ultimate || sector<1 || sector>6 || phase<1 || width<100.f) return {};
    UltimateCrossfire p;
    p.sector=sector; p.phase=phase; p.pulse=volley; p.midboss=midboss; p.width=width; p.focus=focus;
    p.clearance=std::max(22.f,16.f*480.f/width);
    p.wing=(midboss?5:6)+std::min(phase,6)/2+(sector==6 ? 2 : 0);
    // At the edge, change the handedness before asking for a lateral step.
    const float side=focus.x<55.f ? 1.f : focus.x>width-55.f ? -1.f : (volley%2 ? -1.f : 1.f);
    const float vertical=focus.y<65.f ? 1.f : focus.y>575.f ? -1.f : (volley/2%2 ? 1.f : -1.f);
    p.gap={std::clamp(focus.x+side*(midboss?24.f:31.f),11.f,width-11.f),
           std::clamp(focus.y+vertical*(sector==3 || sector==5 ? 24.f : 13.f),14.f,p.height-15.f)};
    return p;
}

inline UltimateCrossfire signatureCrossfire(const SignaturePlan& s,int sector,int beat) {
    // The observatory's tracking pins and four live optical banks have their
    // own guides. Overlaying a second improvised inner fan obstructs the sight.
    if(isObservatoryArt(s.kind)) return {};
    if(!s.crossfireEnabled || !s.fullField || s.legacyRecording || s.kind==BossSignature::None) return {};
    if(s.distinctFigures) {
        // Keep wingmen on the exposed approach and selected responses. The gate,
        // tuning fork, stamp and orbital figures can fill their own silhouettes.
        using enum BossSignature;
        switch(s.kind) {
        case Crossing: case WingDive: case Counterflow: case Coda: break;
        case Counterweight: case Overtone: case Sounding: case WickFlame:
        case GateLatch: case ScissorDive: case Siphon: case Pendulum:
        case BlockToken: case WakeShadow: case RelayMute: case FloodLock: case CarbonCopy:
            if(beat!=s.beats-1 && !isEncore(s.kind)) return {};
            break;
        default: return {};
        }
    }
    const bool midboss=isMidbossSignature(s.kind);
    auto p=normalCrossfire(s.difficulty,sector,midboss,s.phase,beat,s.width,s.focus);
    if(!p.count()) return {};
    p.height=s.height; p.movement=s.kind;
    const float inward=s.focus.x<s.width*.5f ? 1.f : -1.f;
    for(int i=0;i<s.beats && i<int(p.marks.size());++i) {
        Vec2 mark=s.refugePoint(i);
        if(s.kind==BossSignature::RelayEcho) {
            mark=s.echoTarget(i);
        } else if(s.kind==BossSignature::WingDive && !s.railAction()) {
            mark={s.focus.x+inward*31.f,s.focus.y};
        } else if(s.kind==BossSignature::Counterflow) mark={s.focus.x,s.gateY(i)};
        else if(s.kind==BossSignature::Seal) {
            const float angle=s.openAngle(2);
            mark={s.focus.x+32.f*std::cos(angle),s.focus.y+32.f*std::sin(angle)};
        }
        mark.x=std::clamp(mark.x,11.f,s.width-11.f);
        mark.y=std::clamp(mark.y,14.f,s.height-15.f);
        p.marks[p.markCount++]=mark;
    }
    if(p.markCount) p.gap=p.marks[std::clamp(beat,0,p.markCount-1)];
    return p;
}

} // namespace neon
