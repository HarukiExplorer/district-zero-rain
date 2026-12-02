// The wards of the spire and the tideworks use two-beat actions.
// A device's position, release and extinction are shared by its drawing and collision.
namespace neon::signalWater {

inline bool active(const SignaturePlan& p) {
    using enum BossSignature;
    return p.authoredActions && p.distinctFigures &&
           (p.kind==ForkProngs || p.kind==Overtone || p.kind==Interference || p.kind==Bobline || p.kind==Mooring);
}

inline float hand(const SignaturePlan& p) {
    // Mirror consecutive casts in free space. Near a wall reserve room
    // for the entire two-beat route before telling the pilot which way to go.
    if(p.focus.x>=104.f && p.width-p.focus.x>=104.f) return float(p.side);
    return p.focus.x<p.width*.5f ? 1.f : -1.f;
}
inline float depth(const SignaturePlan& p) { return p.focus.y<p.height*.5f ? 1.f : -1.f; }
inline Vec2 between(Vec2 a,Vec2 b,float t) { return {std::lerp(a.x,b.x,t),std::lerp(a.y,b.y,t)}; }
inline Vec2 shifted(Vec2 a,Vec2 d,float t) { return {a.x+t*d.x,a.y+t*d.y}; }
inline Vec2 direction(Vec2 a,Vec2 b) {
    const float dist=std::max(.001f,std::hypot(b.x-a.x,b.y-a.y));
    return {(b.x-a.x)/dist,(b.y-a.y)/dist};
}
inline Vec2 stage(const SignaturePlan& p) {
    const float nearRow=p.focus.y<98.f ? std::min(p.focus.y,37.f) : std::max(p.focus.y,155.f);
    return {p.focus.x,nearRow};
}
inline Vec2 ringHub(const SignaturePlan& p) {
    const auto at=stage(p);
    return {at.x+hand(p)*19.f,at.y+depth(p)*62.f};
}
inline Vec2 ringGate(const SignaturePlan& p,int beat) {
    const auto hub=ringHub(p);
    const float angle=beat ? .92f : .23f, radius=beat ? 81.f : 60.f;
    return {hub.x+hand(p)*radius*std::sin(angle),hub.y-depth(p)*radius*std::cos(angle)};
}
inline Vec2 mark(const SignaturePlan& p,int beat) {
    if(p.kind==BossSignature::Overtone) return ringGate(p,beat);
    const auto at=stage(p);
    const float h=hand(p),v=depth(p);
    const float rise=p.focus.y<98.f ? -1.f : v;
    switch(p.kind) {
    case BossSignature::Interference:
        return {at.x+h*(beat?83.f:38.f),scoreGeometry::inset(at.y+(beat?23.f:0.f)*rise,p.height,11.f)};
    case BossSignature::Bobline:
        return {at.x+h*(beat?89.f:29.f),scoreGeometry::inset(at.y+(beat?20.f:0.f)*rise,p.height,11.f)};
    case BossSignature::Mooring: {
        const auto center=Vec2{scoreGeometry::inset(at.x+h*26.f,p.width,40.f),
                               scoreGeometry::inset(at.y,p.height,41.f)};
        return {center.x+h*(beat?59.f:0.f),center.y};
    }
    default: return {at.x+h*(beat?83.f:35.f),at.y};
    }
}
inline BarragePath finite(Vec2 start,Vec2 velocity,float lifetime,BulletKind ink,float delay=0.f) {
    return {.origin=start,.velocity=velocity,.curveTime=lifetime,.kind=ink,.hold=delay,.extinguishAtBend=true};
}
// A short witness pulse follows the transducer's old bearing. It gives each
// cast a consequence if the pilot ignores the opening and continues firing.
inline BarragePath soundPin(const SignaturePlan& p,int beat) {
    const auto target=beat?mark(p,0):p.focus;
    const float dy=depth(p)*53.f;
    return finite({target.x,target.y+dy},{0.f,-dy/.23f},.44f,BulletKind::Diamond);
}

inline int count(const SignaturePlan& p,int beat) {
    const int rank=int(p.difficulty);
    switch(p.kind) {
    case BossSignature::ForkProngs: return 2*(12+rank)+1;
    case BossSignature::Interference: return 2*(11+2*rank)+1;
    case BossSignature::Overtone: return 32+4*rank;
    case BossSignature::Bobline: return 7*5+(beat ? 0 : 2*5)+1;
    default: return 3*(9+rank)+1;
    }
}

inline BarragePath fork(const SignaturePlan& p,int beat,int ray) {
    const auto gap=mark(p,0);
    const float h=hand(p), v=depth(p);
    const bool muted=ray%2==1;
    const float tine=muted ? 24.f : -25.f;
    const int teeth=count(p,beat)/2;
    const float t=float(ray/2)/(teeth-1);
    // The live tine keeps vibrating along the same vertical stave; the other
    // runs out together and leaves an entire side of the fork passable.
    const float x=gap.x+h*(tine+2.3f*std::sin(t*scoreGeometry::tau*2.f));
    const float y=gap.y+v*(t-.5f)*119.f;
    if(beat) {
        // The damped tine resumes behind the pilot after crossing.
        return finite({x,y},{h*(muted?-29.f:-10.f),v*(muted?72.f:93.f)},.56f,
                      muted?BulletKind::Orb:BulletKind::Needle);
    }
    return finite({x,y},{0.f,v*(muted?15.f:34.f)},muted?.265f:.93f,
                  muted?BulletKind::Orb:BulletKind::Needle);
}

inline BarragePath harmonic(const SignaturePlan& p,int beat,int ray) {
    const auto hub=ringHub(p),gap=ringGate(p,beat);
    const auto old=beat?ringGate(p,0):p.focus;
    const float angle=std::atan2(gap.y-hub.y,gap.x-hub.x);
    const float radius=beat?81.f:60.f;
    const float start=std::max(radius+(beat?35.f:26.f),std::hypot(old.x-hub.x,old.y-hub.y)+10.f);
    const float notch=std::asin(21.f/radius);
    const float rayAngle=ray==0 ? std::atan2(old.y-hub.y,old.x-hub.x) :
        angle+notch+(scoreGeometry::tau-2.f*notch)*float(ray-1)/(count(p,beat)-2);
    const auto axis=scoreGeometry::radial(rayAngle);
    const float speed=(start-radius)/.22f*difficultyTuning(p.difficulty).bulletSpeed;
    return finite(shifted(hub,axis,start),{-speed*axis.x,-speed*axis.y},(start-29.f)/speed,
                  beat?BulletKind::Diamond:BulletKind::Orb);
}

inline Vec2 nullPoint(const SignaturePlan& p) { return between(mark(p,0),mark(p,1),.5f); }
inline BarragePath carrier(const SignaturePlan& p,int beat,int ray) {
    const auto gate=nullPoint(p);
    const auto axis=direction(mark(p,0),mark(p,1)); const Vec2 across{-axis.y,axis.x};
    const int perBank=count(p,beat)/2, tooth=ray/2;
    const float sign=ray%2?1.f:-1.f;
    const float row=tooth%2?1.f:-1.f;
    constexpr float contact=.235f;
    const float offset=tooth==0 ? 0.f : row*(19.f+(tooth-1)/2*12.f);
    const auto impact=shifted(gate,across,offset);
    const Vec2 from=tooth==0 ? shifted(shifted(impact,across,sign*34.f),axis,sign*6.f) :
        shifted(shifted(impact,axis,sign*(26.f+tooth*.9f)),across,-row*3.f);
    const auto start=beat ? shifted(from,axis,-hand(p)*4.f) : from;
    const Vec2 velocity{(impact.x-start.x)/contact,(impact.y-start.y)/contact};
    // Only the two equal and opposite phases at the null annihilate. All
    // neighbouring teeth continue on their original headings past it.
    return finite(start,velocity,tooth==0?contact:.76f+.08f*tooth/perBank,
                  sign>0.f?BulletKind::Needle:BulletKind::Diamond);
}

inline Vec2 buoyGate(const SignaturePlan& p) {
    const auto a=mark(p,0),b=mark(p,1);
    return {(a.x+b.x)*.5f,std::lerp(a.y,b.y,.5f)};
}
inline BarragePath floats(const SignaturePlan& p,int beat,int ray) {
    const auto opening=buoyGate(p);
    const bool rising=ray>=35;
    const int group=rising?(ray-35)/5-1:ray/5-3, bead=ray%5-2;
    const float v=depth(p),h=hand(p);
    const auto pos=Vec2{opening.x+h*(2.f-.54f*std::abs(bead)),opening.y+v*(35.f*group+bead*7.f)};
    const float sink=group==-1?.10f:.27f;
    const float rise=group==-1?.33f:1.03f;
    if(!beat && (group==-1 || group==0))
        return finite(pos,{0.f,0.f},rising?1.19f-rise:sink,BulletKind::Orb,rising?rise:0.f);
    return finite(pos,{0.f,0.f},beat?.63f:1.19f,bead?BulletKind::Needle:BulletKind::Orb);
}

// Two anchors stay fixed as a buoy drifts toward the shore. Edge 1 alone
// slackens; both anchor-to-buoy and anchor-to-anchor flanks remain solid.
inline Vec2 mooringVertex(const SignaturePlan& p,int vertex,float age) {
    const auto c=mark(p,0);
    const float h=hand(p),v=depth(p),t=std::clamp(age/1.22f,0.f,1.f);
    if(vertex==0) return {c.x-31.f*h,c.y};
    if(vertex==1) return {c.x+27.f*h,c.y-35.f*v};
    return {c.x+(27.f+7.f*t)*h,c.y+(35.f-22.f*t)*v};
}
inline BarragePath mooring(const SignaturePlan& p,int beat,int ray) {
    const int beads=count(p,beat)/3,edge=ray/beads;
    const float t=float(ray%beads)/beads;
    const float at=beat?1.22f:0.f;
    const Vec2 start=between(mooringVertex(p,edge,at),mooringVertex(p,(edge+1)%3,at),t);
    const Vec2 end=between(mooringVertex(p,edge,1.22f),mooringVertex(p,(edge+1)%3,1.22f),t);
    const bool slack=!beat && edge==1 && t>.17f && t<.87f;
    return finite(start,{(end.x-start.x)/1.22f,(end.y-start.y)/1.22f},
                  slack?.265f:beat?.68f:1.22f,edge==1?BulletKind::Diamond:BulletKind::Orb);
}
inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    if(p.kind!=BossSignature::Overtone && ray==count(p,beat)-1) return soundPin(p,beat);
    switch(p.kind) {
    case BossSignature::ForkProngs: return fork(p,beat,ray);
    case BossSignature::Overtone: return harmonic(p,beat,ray);
    case BossSignature::Interference: return carrier(p,beat,ray);
    case BossSignature::Bobline: return floats(p,beat,ray);
    default: return mooring(p,beat,ray);
    }
}
inline Vec2 anchor(const SignaturePlan& p,int beat) {
    switch(p.kind) {
    case BossSignature::Overtone: return ringHub(p);
    case BossSignature::Interference: return nullPoint(p);
    case BossSignature::Bobline: return buoyGate(p);
    case BossSignature::Mooring: return mooringVertex(p,2,beat?1.22f:0.f);
    default: return mark(p,0);
    }
}
inline float openingTime(const SignaturePlan& p) {
    switch(p.kind) {
    case BossSignature::Overtone: {
        const auto ray=p.path(0,1);
        const auto hub=ringHub(p);
        const float from=std::hypot(ray.origin.x-hub.x,ray.origin.y-hub.y);
        return (from-60.f)/std::hypot(ray.velocity.x,ray.velocity.y);
    }
    case BossSignature::Interference: return p.path(0,0).curveTime;
    case BossSignature::Bobline: return p.path(0,17).curveTime;
    case BossSignature::Mooring: return p.path(0,p.count(0)/3+p.count(0)/6).curveTime;
    default: return p.path(0,1).curveTime;
    }
}
} // namespace neon::signalWater
