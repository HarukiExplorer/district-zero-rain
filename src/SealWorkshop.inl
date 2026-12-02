namespace neon::sealWorkshop {
using scoreGeometry::inset;

inline bool used(const SignaturePlan& p) {
    return p.authoredActions && (p.kind==BossSignature::WaxDrip || p.kind==BossSignature::WickFlame);
}

inline float hand(const SignaturePlan& p) {
    return p.focus.x<p.width*.5f ? 1.f : p.focus.x>p.width*.5f ? -1.f : float(p.side);
}
inline Vec2 at(const SignaturePlan& p,float x,float y) {
    return {inset(p.focus.x+hand(p)*x,p.width,8.f),
            inset(p.focus.y+(p.focus.y<p.height*.5f ? y : -y),p.height,8.f)};
}
inline Vec2 refuge(const SignaturePlan& p,int beat) {
    if(p.kind==BossSignature::WaxDrip) return at(p,beat ? 84.f : 42.f,0.f);
    return at(p,45.f,beat ? 49.f : 0.f);
}
inline Vec2 basin(const SignaturePlan& p,int beat) { return beat ? refuge(p,0) : p.focus; }
// The far wick branches outward. Its live head must stay clear of the
// pilot crossing the first, already spent branch on the second beat.
inline Vec2 branch(const SignaturePlan& p,int beat) { return at(p,beat ? 109.f : 0.f,beat ? 65.f : 15.f); }
inline Vec2 fork(const SignaturePlan& p) { return at(p,77.f,30.f); }
inline Vec2 source(const SignaturePlan& p,int beat) {
    return p.kind==BossSignature::WaxDrip ? basin(p,beat) : branch(p,beat);
}
inline constexpr float FuseTime=.34f, BrimTime=.31f;
inline BarragePath traverse(Vec2 from,Vec2 to,float duration,BulletKind kind,float hold=0.f) {
    return {.origin=from,.velocity={(to.x-from.x)/duration,(to.y-from.y)/duration},
            .curveTime=duration,.kind=kind,.hold=hold,.extinguishAtBend=true};
}
inline int count(const SignaturePlan& p) { return 20+int(p.difficulty)*3; }
inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    const int n=count(p);
    if(p.kind==BossSignature::WaxDrip) {
        const auto bowl=basin(p,beat);
        const float down=bowl.y<35.f ? -1.f : 1.f;
        if(ray<6) {
            const float spread=(ray-2)*2.f;
            const Vec2 rim{bowl.x+spread,bowl.y};
            const Vec2 nozzle{rim.x,down>0.f ? std::max(3.f,rim.y-73.f) : rim.y+65.f};
            return traverse(nozzle,rim,.16f,BulletKind::Orb,ray*.03f);
        }
        const float t=float(ray-6)/(n-7);
        const float pace=104.f+74.f*t;
        // The first drop spills when the sixth hits the brim. Later beads
        // of hot wax overtake it along the same outward lip.
        return {.origin={bowl.x-hand(p)*3.f,bowl.y},.velocity={-hand(p)*pace,down*(12.f-34.f*t)},
                .acceleration={0.f,down*(64.f+95.f*t)},.curveTime=.67f,
                .kind=ray%3 ? BulletKind::Orb : BulletKind::Diamond,.hold=BrimTime+.028f*(ray-6)};
    }
    const auto joint=fork(p), tip=branch(p,beat);
    if(ray<3) return traverse(joint,tip,FuseTime,BulletKind::Diamond,.025f*ray);
    const auto old=beat ? refuge(p,0) : p.focus;
    const float t=float(ray-3)/(n-4);
    const float angle=std::atan2(old.y-tip.y,old.x-tip.x)+(ray==3 ? 0.f : (t-.5f)*.52f);
    const float pace=181.f+57.f*t;
    return {.origin=tip,.velocity={pace*std::cos(angle),pace*std::sin(angle)},.kind=BulletKind::Needle,
            .hold=FuseTime+.029f*((ray-3)%3)};
}
} // namespace neon::sealWorkshop
