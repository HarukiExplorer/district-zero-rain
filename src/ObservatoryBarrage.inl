// Each measure marks an eyepiece position and names the instrument that fires
// across it. Coordinates are steps on the small sky chart locked to the pilot.
namespace neon::observatory {

enum class Instrument { Wire, Horizon, Parallax, Iris, Gear, Prism, Twin };
struct Measure { Instrument instrument; int column,row; };
struct Chart { int length; float period; std::array<Measure,5> measures; };
using enum Instrument;
inline constexpr std::array<Chart,15> charts{{
    {2,1.20f,{{{Wire,1,0},{Wire,2,0}}}},                                       // Sight wire
    {3,1.24f,{{{Parallax,1,0},{Parallax,2,1},{Parallax,1,2}}}},                 // Two-station fix
    {3,1.20f,{{{Horizon,0,1},{Wire,1,1},{Horizon,1,0}}}},                      // Transit clock
    {3,1.26f,{{{Prism,1,0},{Prism,2,1},{Twin,2,1}}}},                         // Split spectrum
    {4,1.24f,{{{Wire,1,0},{Parallax,2,1},{Iris,2,1},{Horizon,2,2}}}},           // Missing entry
    {3,1.21f,{{{Wire,1,0},{Horizon,1,1},{Parallax,2,1}}}},                      // Zero meridian
    {3,1.22f,{{{Twin,1,0},{Twin,2,0},{Twin,1,0}}}},                            // Eclipsing binary
    {3,1.24f,{{{Iris,1,0},{Iris,1,0},{Prism,2,1}}}},                          // Occultation
    {4,1.18f,{{{Prism,1,1},{Prism,2,1},{Wire,2,0},{Prism,1,1}}}},              // Solar wind
    {4,1.18f,{{{Gear,1,0},{Parallax,2,1},{Gear,1,0},{Parallax,0,1}}}},         // Libration
    {4,1.22f,{{{Wire,1,0},{Iris,2,1},{Horizon,2,2},{Iris,1,1}}}},               // Apsis
    {4,1.15f,{{{Gear,1,0},{Gear,1,1},{Gear,2,1},{Gear,2,0}}}},                  // Precession
    {4,1.18f,{{{Twin,1,0},{Parallax,2,0},{Twin,2,1},{Iris,1,1}}}},               // Syzygy
    {5,1.19f,{{{Iris,1,0},{Prism,2,1},{Horizon,2,2},{Iris,1,1},{Prism,0,0}}}}, // Saros
    {5,1.16f,{{{Wire,1,0},{Twin,2,0},{Gear,2,1},{Prism,1,2},{Iris,0,1}}}}        // First light
}};

inline const Chart& chart(const SignaturePlan& p) {
    return charts[static_cast<int>(p.kind)-static_cast<int>(BossSignature::SightWire)];
}
inline const Measure& measure(const SignaturePlan& p,int beat) {
    const auto& score=chart(p);
    return score.measures[std::clamp(beat,0,score.length-1)];
}

inline Vec2 mark(const SignaturePlan& p,int beat) {
    const Measure m=measure(p,beat);
    const float step=std::min(31.f,p.width*.113f);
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
        y=deck+(deck>p.height*.54f ? -1.f : 1.f)*m.row*26.f;
    }
    return {scoreGeometry::inset(x,p.width,11.f),scoreGeometry::inset(y,p.height,14.f)};
}

// Four banks of live rounds, then two pairs of narrow tracking pins. The pins
// cross the pilot's former mark on a tangent to the new one, so they can never
// sweep through the opening after release.
inline int bankSize(const SignaturePlan& p) {
    return 12+p.phase+(isMidbossSignature(p.kind) ? 0 : 3);
}
inline int count(const SignaturePlan& p) { return 4*bankSize(p)+4; }
inline Vec2 offset(Vec2 v,Vec2 axis,float amount) { return {v.x+axis.x*amount,v.y+axis.y*amount}; }
inline Vec2 normal(Vec2 d) { return {-d.y,d.x}; }
inline Vec2 scale(Vec2 d,float n) { return {d.x*n,d.y*n}; }
inline Vec2 unit(float a) { return {std::cos(a),std::sin(a)}; }

inline BarragePath trackingPin(const SignaturePlan& p,int beat,int ray) {
    const Vec2 gap=mark(p,beat);
    auto pin=beat ? mark(p,beat-1) : p.focus;
    float distance=std::hypot(pin.x-gap.x,pin.y-gap.y);
    if(distance<15.f) {
        pin=offset(gap,{gap.x<p.width*.5f ? 1.f : -1.f,0.f},33.f);
        distance=33.f;
    }
    const Vec2 tangent{(gap.y-pin.y)/distance,(pin.x-gap.x)/distance};
    const float speed=(ray%2 ? 1.f : -1.f)*(590.f+18.f*p.phase);
    const Vec2 v=scale(tangent,speed);
    return {offset(pin,v,-(.068f+.032f*(ray/2))),v,{},0.f,BulletKind::Needle};
}

inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    const int size=bankSize(p),bank=ray/size,i=ray%size;
    if(bank==4) return trackingPin(p,beat,i);
    const auto gap=mark(p,beat);
    const auto tool=measure(p,beat).instrument;
    const int pair=bank/2;
    const float side=bank%2 ? 1.f : -1.f;
    const float handed=(p.side>0 ? 1.f : -1.f)*(beat%2 ? -1.f : 1.f);
    const float speed=570.f+12.f*p.phase+pair*27.f;
    const auto ink=pair ? BulletKind::Diamond : BulletKind::Orb;
    if(tool==Iris || tool==Gear) {
        // An iris reverses before its blades meet. Gear teeth orbit the blank
        // hub, detach together, then follow their tangent out of the chart.
        const float a=scoreGeometry::tau*(i+.5f*(bank%2))/size+bank*.37f+beat*.40f;
        const Vec2 axis=unit(a);
        if(tool==Gear) {
            const float radius=23.f+bank*16.f+3.f*std::cos(5.f*a);
            const float turn=handed*side*speed/radius;
            return {offset(gap,axis,radius),scale(normal(axis),turn*radius),{},.17f,ink,turn};
        }
        const float minimum=19.f+3.5f*bank+2.4f*std::cos(4.f*a);
        const float turn=.135f+.009f*bank;
        const float initial=75.f+bank*9.f;
        const float v=-2.f*(initial-minimum)/turn;
        return {offset(gap,axis,initial),scale(axis,v),scale(axis,-v/turn),turn*2.f,ink};
    }
    if(tool==Twin) {
        // Two stars eclipse one another. Each has a real missing sector facing
        // the shared refuge; the stellar wind from the opposite star remains.
        const float bearing=handed*(.31f+beat*.43f)+pair*scoreGeometry::pi;
        const auto centre=offset(gap,unit(bearing),79.f+6.f*pair);
        const float inside=bearing+scoreGeometry::pi;
        const float arc=.31f+(scoreGeometry::pi-.31f)*i/(size-1);
        const auto direction=unit(inside+side*arc);
        return {centre,scale(direction,speed*.89f),{},0.f,ink};
    }
    float bearing=scoreGeometry::pi*.5f;
    if(tool==Horizon) bearing=0.f;
    if(tool==Parallax) bearing+=handed*(pair ? -.64f : .64f);
    if(tool==Prism) bearing+=handed*(pair ? -.87f : .27f);
    const auto along=unit(bearing), across=normal(along);
    const float track=side*(18.f+std::min(p.width*.050f,16.f)*i+pair*5.f);
    Vec2 destination=offset(gap,across,track);
    const Vec2 v=scale(along,speed*(pair ? -1.f : 1.f));
    const float pass=.10f+(i%3)*.010f;
    if(tool==Prism) {
        // Rays graze the edge of the prism, changing direction without cutting
        // across the clear channel at their closest point.
        const Vec2 accel=scale(across,side*(770.f+19.f*i));
        const auto origin=offset(offset(destination,v,-pass),accel,.5f*pass*pass);
        return {origin,offset(v,accel,-pass),accel,.35f,ink};
    }
    return {offset(destination,v,-pass),v,{},0.f,ink};
}
} // namespace neon::observatory
