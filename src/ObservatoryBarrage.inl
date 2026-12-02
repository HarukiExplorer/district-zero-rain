// The eyepiece is a real refuge on every exposure. Column and row specify
// where to move after each release. Reading direction is locked at the cast.
namespace neon::observatory {

enum class Instrument { Wire, Horizon, Parallax, Iris, Gear, Prism, Twin };
struct Measure { Instrument instrument; int column,row; };
struct Chart { int length; float period; int perBank; float step; std::array<Measure,5> measures; };
using enum Instrument;
inline constexpr std::array<Chart,15> charts{{
    {2,.98f,19,31.f,{{{Wire,1,0},{Wire,2,0}}}},                                  // Sight wire: two parallel passes
    {3,1.28f,18,34.f,{{{Parallax,1,0},{Parallax,2,1},{Parallax,1,2}}}},            // Walk the binocular baseline
    {3,1.12f,16,24.f,{{{Horizon,0,1},{Wire,1,1},{Horizon,1,0}}}},                  // Keep time through a right angle
    {3,1.24f,19,31.f,{{{Prism,1,0},{Prism,2,1},{Prism,2,1}}}},                     // Two refractions then hold
    {3,1.32f,22,32.f,{{{Wire,1,0},{Wire,2,1},{Wire,1,2}}}},                        // Recall three punched plates
    {3,1.20f,23,32.f,{{{Wire,1,0},{Horizon,1,1},{Wire,0,1}}}},                     // Corner around intersecting meridians
    {3,1.23f,23,31.f,{{{Twin,1,0},{Twin,2,0},{Twin,1,0}}}},                        // Remain between eclipsing stars
    {3,1.27f,26,29.f,{{{Iris,1,0},{Iris,1,0},{Iris,1,0}}}},                        // Lens closes, then its core flashes
    {4,1.15f,26,29.f,{{{Prism,0,1},{Prism,1,1},{Prism,2,1},{Prism,2,2}}}},        // Travel downwind through a front
    {4,1.18f,24,33.f,{{{Gear,1,0},{Gear,2,0},{Gear,1,0},{Gear,0,0}}}},             // Follow the balance across, then back
    {4,1.22f,25,28.f,{{{Iris,1,0},{Iris,1,1},{Iris,1,2},{Iris,1,1}}}},             // Ride the minor axis at two apsides
    {4,1.15f,27,29.f,{{{Gear,1,0},{Gear,1,1},{Gear,2,1},{Gear,2,0}}}},             // Turn around the rotating pole
    {4,1.20f,22,30.f,{{{Twin,1,0},{Twin,2,1},{Twin,2,1},{Twin,1,2}}}},             // Line up three stellar shadows
    {3,1.37f,26,33.f,{{{Iris,1,0},{Iris,2,1},{Iris,0,1}}}},                       // Remember three eclipse boundaries
    {5,1.17f,25,29.f,{{{Prism,1,0},{Prism,2,0},{Prism,2,1},{Prism,1,2},{Prism,0,1}}}} // Ten reflecting mirrors
}};
inline const Chart& chart(const SignaturePlan& p) {
    return charts[static_cast<int>(p.kind)-static_cast<int>(BossSignature::SightWire)];
}
inline const Measure& measure(const SignaturePlan& p,int beat) {
    const auto& score=chart(p);
    return score.measures[std::clamp(beat,0,score.length-1)];
}

inline int exposure(const SignaturePlan& p,int beat) {
    if(p.kind!=BossSignature::Catalogue && p.kind!=BossSignature::Saros) return beat;
    constexpr int order[][3]{{0,1,2},{1,2,0},{2,0,1}};
    const int draw=std::clamp(p.routeVariant,1,3)-1;
    const int plate=order[draw][std::clamp(beat,0,2)];
    return p.side<0 ? 2-plate : plate;
}
inline bool eclipseInside(const SignaturePlan& p,int beat) { return (beat%2==0)==(p.side>0); }
inline Vec2 eclipseCentre(const SignaturePlan& p) {
    const float inward=p.focus.x<p.width*.5f ? 1.f : p.focus.x>p.width*.5f ? -1.f : float(p.side);
    const float y=p.focus.y<98.f ? std::clamp(p.focus.y,14.f,43.f) : std::max(p.focus.y,156.f);
    return {scoreGeometry::inset(p.focus.x+inward*28.f,p.width,12.f),scoreGeometry::inset(y,p.height,14.f)};
}
inline Vec2 mark(const SignaturePlan& p,int beat) {
    if(p.kind==BossSignature::Occultation) {
        const auto center=eclipseCentre(p);
        if(eclipseInside(p,beat)) return center;
        // A reachable example on the free side. The entire exterior is safe.
        const float inward=center.x<p.width*.5f ? 1.f : -1.f;
        return {center.x+inward*(p.mobileCounter?63.f:53.f),center.y};
    }
    Measure m=measure(p,exposure(p,beat));
    if(p.kind==BossSignature::BinaryStar && p.liveAmmunition) m.row=beat;
    const float scale=p.mobileCounter ? (p.orderedPreviewCount()?1.15f:1.35f) : 1.f;
    const float step=std::min(chart(p).step*scale,p.width*.113f*scale);
    const bool abeam=p.focus.y>43.f && p.focus.y<156.f;
    const float shoulder=p.focus.x<p.width*.5f ? -1.f : 1.f;
    const float sideClearance=std::min(p.focus.x,p.width-p.focus.x);
    const float hand=abeam && sideClearance>2.f*step+12.f ? shoulder :
                     p.focus.x<p.width*.5f ? 1.f : p.focus.x>p.width*.5f ? -1.f : float(p.side);
    const float x=p.focus.x+hand*step*(abeam && beat==0 ? 0 : m.column);
    float y;
    if(p.focus.y<98.f) {
        const float top=std::clamp(p.focus.y,14.f,43.f);
        y=std::lerp(top,top<29.f ? 43.f : 14.f,m.row*.5f);
    } else {
        const float deck=std::max(p.focus.y,156.f);
        y=deck+(deck>p.height*.54f ? -1.f : 1.f)*m.row*26.f*scale;
    }
    return {scoreGeometry::inset(x,p.width,11.f),scoreGeometry::inset(y,p.height,14.f)};
}

inline int bankSize(const SignaturePlan& p) { return chart(p).perBank; }
inline constexpr int binaryPulses=4,binaryRays=32;
inline int count(const SignaturePlan& p) {
    if(p.kind==BossSignature::BinaryStar && p.liveAmmunition) return 2*binaryPulses*binaryRays;
    return 4*bankSize(p)+(p.kind==BossSignature::Occultation?0:4);
}
inline Vec2 offset(Vec2 v,Vec2 axis,float amount) { return {v.x+axis.x*amount,v.y+axis.y*amount}; }
inline Vec2 normal(Vec2 d) { return {-d.y,d.x}; }
inline Vec2 scale(Vec2 d,float n) { return {d.x*n,d.y*n}; }
inline Vec2 unit(float angle) { return {std::cos(angle),std::sin(angle)}; }

// Two visible stars orbit a common focus in the opposite half of the sky.
// Release times, render positions and launch points share the orbit clock.
inline Vec2 binaryPosition(const SignaturePlan& p,int star,float seconds) {
    const float a=p.side*(.73f*seconds+.36f)+star*scoreGeometry::pi;
    const float altitude=p.focus.y>=p.height*.5f ? .24f : .77f;
    return {p.width*(.5f+.34f*std::cos(a)),p.height*(altitude+.098f*std::sin(a))};
}
inline float binaryRelease(int star,int pulse) {
    constexpr std::array<float,binaryPulses> accents{0.f,.29f,.56f,.88f};
    return accents[pulse]+star*.11f;
}
inline Vec2 binaryShadow(const SignaturePlan& p,float at) {
    Vec2 old=mark(p,0);
    for(int beat=1;beat<p.beats;++beat) {
        const float start=p.delay(beat-1)+.575f;
        if(at<=start) break;
        const auto next=mark(p,beat);
        const float length=std::hypot(next.x-old.x,next.y-old.y);
        const float travel=std::clamp((at-start)*135.f/std::max(1.f,length),0.f,1.f);
        old={std::lerp(old.x,next.x,travel),std::lerp(old.y,next.y,travel)};
        if(travel<1.f) break;
    }
    return old;
}
inline BarragePath binaryRound(const SignaturePlan& p,int beat,int ray) {
    const int pulse=ray/(2*binaryRays),star=ray/binaryRays%2,slot=ray%binaryRays;
    const float local=binaryRelease(star,pulse),time=p.delay(beat)+local;
    const auto origin=binaryPosition(p,star,time);
    // The cool star casts scalloped rings. The amber star casts quicker
    // split fans into the opening of the preceding ring as the stars pass.
    const float u=float(slot/2)/(binaryRays/2-1),side=slot%2 ? 1.f : -1.f;
    const float scallop=std::cos(scoreGeometry::tau*(3.f*u+pulse*.13f));
    const float pace=star ? 385.f+43.f*scallop : 262.f+35.f*scallop;
    auto safe=binaryShadow(p,time);
    for(int i=0;i<2;++i) {
        const float flight=std::hypot(safe.x-origin.x,safe.y-origin.y)/pace;
        safe=binaryShadow(p,time+flight);
    }
    const float dx=safe.x-origin.x,dy=safe.y-origin.y,range=std::hypot(dx,dy);
    const float gap=std::asin(std::clamp(33.f/std::max(1.f,range),0.f,.88f));
    const float sweep=star ? 1.28f+.16f*pulse : scoreGeometry::pi-.025f;
    const float angle=std::atan2(dy,dx)+side*std::lerp(gap,sweep,u);
    return {.origin=origin,.velocity=scale(unit(angle),pace),
            .kind=star ? BulletKind::Diamond : BulletKind::Orb,.hold=local};
}

// A short pair of pins crosses the previous eyepiece position at right angles
// to the transfer. They close a vacated position without entering its successor.
inline BarragePath trackingPin(const SignaturePlan& p,int beat,int ray) {
    const Vec2 gap=mark(p,beat);
    auto pin=beat ? mark(p,beat-1) : p.focus;
    float distance=std::hypot(pin.x-gap.x,pin.y-gap.y);
    if(distance<15.f) {
        pin=offset(gap,{gap.x<p.width*.5f ? 1.f : -1.f,0.f},33.f);
        distance=33.f;
    }
    const Vec2 tangent{(gap.y-pin.y)/distance,(pin.x-gap.x)/distance};
    const Vec2 velocity=scale(tangent,(ray%2 ? 1.f : -1.f)*(590.f+18.f*p.phase));
    return {offset(pin,velocity,-(.068f+.032f*(ray/2))),velocity,{},0.f,BulletKind::Needle};
}

// An actual missing angular sector points from the star to the shadow. Every
// direction is evaluated from that same source in the preview and simulation.
inline BarragePath starFan(Vec2 gap,float bearing,float distance,float aperture,float fraction,float speed,BulletKind ink) {
    const Vec2 source=offset(gap,unit(bearing),distance);
    const Vec2 direction=unit(bearing+scoreGeometry::pi+aperture+
                              (scoreGeometry::tau-2.f*aperture)*fraction);
    return {source,scale(direction,speed),{},0.f,ink};
}
inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    using enum BossSignature;
    using scoreGeometry::pi;
    using scoreGeometry::tau;
    if(p.kind==BinaryStar && p.liveAmmunition) return binaryRound(p,beat,ray);
    const int size=bankSize(p),bank=ray/size,i=ray%size;
    if(bank==4) return trackingPin(p,beat,i);
    const Vec2 gap=mark(p,beat);
    const int pair=bank/2;
    const float side=bank%2 ? 1.f : -1.f;
    const float hand=float(p.side);
    const float t=float(i)/(size-1);
    const float speed=550.f+11.f*p.phase;
    const auto ink=pair ? BulletKind::Diamond : BulletKind::Orb;
    const auto stripe=[&](float bearing,float cross,float lead,float velocity,BulletKind sprite) -> BarragePath {
        const auto along=unit(bearing);
        return {offset(offset(gap,normal(along),cross),along,-lead),scale(along,velocity),{},0.f,sprite};
    };

    switch(p.kind) {
    case SightWire: {
        // Vertical combs read like the wires in a surveying eyepiece.
        const float x=side*(19.f+i*14.f+pair*4.f);
        return stripe(pi*.5f,x,87.f+pair*67.f+4.f*(i%3),speed, pair ? BulletKind::Needle : BulletKind::Orb);
    }
    case ParallaxFix: {
        const float bearing=-pi*.5f+side*(.72f+.11f*beat);
        return starFan(gap,bearing,130.f+pair*5.f,.16f,t,speed*(pair?.83f:1.f),ink);
    }
    case TransitClock: {
        // A crossbar passes through three clock positions. Each half-hand is
        // already laid out along its tangent at release like a physical ruler.
        const float angle=beat*pi*.25f*hand;
        return stripe(angle,side*(21.f+12.f*pair),102.f-i*9.f,speed*(pair ? -1.f:1.f),
                      i%4==0 ? BulletKind::Diamond : BulletKind::Needle);
    }
    case SplitPrism: {
        // All rays in a fan enter one face together. Lateral acceleration
        // then opens a triangular spectrum on the OUTSIDE of that face.
        const auto axis=unit(pi*.5f+hand*(beat-1)*.43f);
        const Vec2 away=scale(normal(axis),side);
        const auto source=offset(offset(gap,away,24.f+pair*16.f),axis,-108.f);
        return {source,offset(scale(axis,speed*(.75f+.38f*t)),away,17.f+34.f*t),
                scale(away,190.f+2750.f*t),.32f,ink};
    }
    case Catalogue: {
        const int card=exposure(p,beat);
        const float angle=pi*.5f+hand*(card-1)*pi*.25f;
        // The stagger forms three parallel ruled cards with matching punched slots.
        const float track=side*(22.f+i*12.5f+pair*6.f);
        return stripe(angle,track,77.f+pair*44.f+(i/4%2)*18.f,speed,i%4==0 ? BulletKind::Diamond : BulletKind::Needle);
    }
    case Meridian: {
        // One longitude and one latitude meet at the unprinted intersection.
        const float angle=(pair+beat%2)*pi*.5f;
        return stripe(angle,side*(22.f+i*14.f),91.f+9.f*(i%3),speed,pair?BulletKind::Needle:BulletKind::Diamond);
    }
    case BinaryStar: {
        const float bearing=hand*(beat*.47f+.18f)+pair*pi;
        return starFan(gap,bearing,96.f+22.f*pair,.25f,(bank%2+t)*.5f,speed*(pair?.88f:1.f),ink);
    }
    case Occultation: {
        // The same lens alternates between an annulus and a filled disc.
        // Charge is absorbed at the shutter edge; no stray tangent escapes
        // into the region that the pilot was told to enter.
        const bool inside=eclipseInside(p,beat);
        const auto center=eclipseCentre(p);
        const float a=tau*(i+.25f*bank)/size;
        const Vec2 axis=unit(a);
        const float from=inside ? 80.f+bank*9.f : 1.f+bank*6.f;
        const float to=inside ? 18.f+bank*4.f : 25.f+bank*3.f;
        constexpr float exposureTime=.32f;
        return {.origin=offset(center,axis,from),.velocity=scale(axis,(to-from)/exposureTime),
                .curveTime=exposureTime,.kind=ink,.extinguishAtBend=true};
    }
    case SolarWind: {
        const auto axis=unit(pi*.5f+hand*(.60f+beat*.14f));
        const Vec2 away=scale(normal(axis),side);
        const float distance=20.f+11.f*i+pair*5.f;
        // Convex pulses in the same downwind direction; the eye travels with the front.
        const float crest=82.f+38.f*std::sin(i*.28f+beat*.75f)+pair*38.f;
        return {offset(offset(gap,away,distance),axis,-crest),scale(axis,speed*(.79f+.33f*t)),
                scale(away,240.f+210.f*t),.34f,BulletKind::Needle};
    }
    case Libration: {
        // Parallel weighted arms swing across the fighter, stop, and retrace
        // the same rails. The velocity truly reverses on both sides.
        const auto axis=unit(pi*.16f*hand*(beat%2?1.f:-1.f));
        const float cross=side*(20.f+i*10.f);
        const float direction=pair?1.f:-1.f;
        const auto velocity=scale(axis,direction*(410.f+100.f*t));
        return {offset(offset(gap,normal(axis),cross),axis,-direction*(62.f+18.f*std::sin(pi*t))),
                velocity,scale(velocity,-1.f/.15f),.30f,ink};
    }
    case Apsis:
    case Precession: {
        const bool orbit=p.kind==Apsis;
        // Elliptical shells alternate their near and far apsides. Precession
        // instead forms three toothed vanes and peels them off in tangents.
        const float a=orbit ? tau*(i+.33f*bank)/size :
            (i%3)*tau/3.f+(.42f*(i/3)/(size/3))+bank*.19f+beat*.50f;
        const Vec2 axis=unit(a);
        const float radius=orbit ? 25.f+12.f*bank : 23.f+5.5f*(i/3)+17.f*pair;
        const float aspect=orbit ? (beat%2 ? .58f : 1.85f) : 1.f;
        const float safeRadius=radius/std::min(1.f,aspect);
        const float spin=hand*(orbit ? (beat%2?-1.f:1.f) : side)*(orbit?5.8f:8.2f);
        const float bend=orbit ? .22f : .19f;
        const Vec2 source{gap.x+safeRadius*aspect*axis.x,gap.y+safeRadius*axis.y};
        return {source,{-spin*safeRadius*aspect*axis.y,spin*safeRadius*axis.x},{},bend,ink,spin,0.f,aspect};
    }
    case Syzygy: {
        const float bearing=hand*(-.50f+.34f*beat);
        // Three stars are separately visible along the sightline. The nearer
        // pair on one side subtend wider angles than the far star opposite.
        const int star=bank<2 ? 0 : bank-1;
        const float distance=star==0?137.f:star==1?65.f:141.f;
        return starFan(gap,bearing+(star==0 ? pi:0.f),distance,std::asin(19.f/distance),
                       star==0?(bank+t)*.5f:t,speed*(.82f+.11f*star),ink);
    }
    case Saros: {
        const int eclipse=exposure(p,beat);
        // A full eclipse, then a crescent at each limb. Never fill the missing
        // moon with stray bullets from another bank.
        const float span=eclipse==1?tau:pi*1.21f;
        const float angle=(eclipse-1)*pi*.5f*hand+(t-.5f)*span+bank*.075f;
        const float radius=24.f+bank*14.f;
        const auto radial=unit(angle);
        const float spin=hand*(eclipse==0?-1.f:1.f)*5.4f;
        return {offset(gap,radial,radius),scale(normal(radial),spin*radius),{},.22f,ink,spin};
    }
    case FirstLight: {
        // Ten separate mirrors, each projecting one broken fan from its
        // spot on the sunrise arc. Adjacent mirrors trade altitude by beat.
        const int mirror=ray%10, slot=ray/10, slots=(4*size-1-mirror)/10+1;
        const float bearing=-pi*.5f+(mirror-4.5f)*.29f*hand+std::sin(beat*.74f)*.26f;
        const float distance=98.f+16.f*((mirror+beat)%3);
        return starFan(gap,bearing,distance,.22f,float(slot)/(slots-1),speed,
                       mirror%2?BulletKind::Diamond:BulletKind::Needle);
    }
    default: return {};
    }
}
} // namespace neon::observatory
