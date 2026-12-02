// The radio mast that stays dark and the two valves of the flood chamber.
namespace neon::spireTideEncore {

inline int beats(const SignaturePlan&) { return 2; }

inline float delay(const SignaturePlan& p,int beat) {
    const float period=p.kind==BossSignature::RelayMute ? 1.52f : 1.72f;
    return beat*period*difficultyTuning(p.difficulty).warningTime;
}

// Move a receiver above or below the nose before asking the pilot to cross it.
inline float receiverY(const SignaturePlan& p) {
    return p.focus.y<98.f ? std::min(p.focus.y,44.f) : std::max(p.focus.y,153.f);
}

inline float mastSpacing(const SignaturePlan& p) { return std::min(49.f,p.width*.17f); }

inline int lockedMast(const SignaturePlan& p) {
    const float pitch=mastSpacing(p);
    if(p.focus.x<11.f+pitch) return 0;
    if(p.focus.x>p.width-11.f-pitch) return 2;
    return 1;
}

inline int silentMast(const SignaturePlan& p,int beat) {
    const int lock=lockedMast(p);
    const bool preferRight=p.focus.y>44.f && p.focus.y<153.f ? p.focus.x>p.width*.5f : p.side>0;
    const int first=lock==1 ? (preferRight?2:0) : 1;
    if(p.routeVariant==2) {
        // A latched carrier leaves the same mast silent on the reply. When
        // abeam of the hull keep the entry on the exposed side of its wing.
        const bool abeam=p.focus.y>44.f && p.focus.y<153.f;
        return abeam ? first : 3-lock-first;
    }
    if(p.routeVariant==3 && beat>0) return lock;
    return beat==0 ? first : 3-lock-first;
}

inline Vec2 mast(const SignaturePlan& p,int beat,int id) {
    const float y=receiverY(p);
    float direction=y<p.height*.5f ? 1.f : -1.f;
    if(beat && y-direction*103.f>5.f && y-direction*103.f<p.height-5.f) direction=-direction;
    return {p.focus.x+(id-lockedMast(p))*mastSpacing(p),y+direction*103.f};
}

inline float chamberStep(const SignaturePlan& p) { return std::min(54.f,p.width*.18f); }

inline float outletSign(const SignaturePlan& p) {
    const float room=2.f*chamberStep(p)+11.f;
    if(p.focus.x<room) return 1.f;
    if(p.focus.x>p.width-room) return -1.f;
    if(p.focus.y>44.f && p.focus.y<153.f) return p.focus.x<p.width*.5f ? -1.f : 1.f;
    return float(p.side);
}

inline Vec2 chamber(const SignaturePlan& p) {
    return {p.focus.x+outletSign(p)*chamberStep(p),receiverY(p)};
}

inline Vec2 outlet(const SignaturePlan& p) {
    const auto centre=chamber(p);
    const float step=chamberStep(p), forward=outletSign(p);
    if(p.routeVariant==2) return {centre.x-forward*step,centre.y};
    if(p.routeVariant==3) {
        // At the top of the field there is only one short deck above the
        // guardian. A raked vent keeps the mouth on that deck and deep enough
        // for the ship to clear the radial fan.
        if(centre.y<=44.f)
            return {centre.x+forward*step*.34f,centre.y<29.f ? 44.f : 14.f};
        const float rise=centre.y>p.height*.55f ? -step : step;
        return {centre.x,centre.y+rise};
    }
    return {centre.x+forward*step,centre.y};
}

inline float outletAngle(const SignaturePlan& p) {
    if(p.routeVariant!=3)
        return (p.routeVariant==2 ? -outletSign(p) : outletSign(p))>0.f ? 0.f : scoreGeometry::pi;
    const auto from=chamber(p),to=outlet(p);
    return std::atan2(to.y-from.y,to.x-from.x);
}

inline float outletHalfAngle(const SignaturePlan& p) {
    return .50f*difficultyTuning(p.difficulty).gateWidth;
}

inline Vec2 mark(const SignaturePlan& p,int beat) {
    if(p.kind==BossSignature::RelayMute)
        return {mast(p,beat,silentMast(p,beat)).x,receiverY(p)};
    return beat==0 ? chamber(p) : outlet(p);
}

inline Vec2 anchor(const SignaturePlan& p,int beat) {
    return p.kind==BossSignature::RelayMute ? mast(p,beat,silentMast(p,beat)) : chamber(p);
}

inline int count(const SignaturePlan& p,int beat) {
    const int rank=int(p.difficulty);
    if(p.kind==BossSignature::RelayMute) return 2*(9+2*rank);
    return (beat==0 ? 40 : 32)+6*rank;
}

inline BarragePath carrier(const SignaturePlan& p,int beat,int ray) {
    const int perBank=count(p,beat)/2, bank=ray/perBank;
    const int id=bank+int(bank>=silentMast(p,beat));
    const auto source=mast(p,beat,id);
    const float t=2.f*(ray%perBank)/(perBank-1)-1.f;
    const float travel=(.094f+.024f*std::abs(t)+.018f*bank)/std::sqrt(difficultyTuning(p.difficulty).bulletSpeed);
    const float vx=2.f*t*mastSpacing(p)*.34f/travel;
    // The two bell-shaped carrier lobes flatten into parallel rails as they
    // reach the receiving line. The omitted mast contributes no projectiles.
    return {source,{vx,(receiverY(p)-source.y)/travel},{-vx/travel,0.f},travel,
            bank==0 ? BulletKind::Orb : BulletKind::Needle};
}

inline BarragePath flood(const SignaturePlan& p,int beat,int ray) {
    const auto centre=chamber(p);
    const float pace=difficultyTuning(p.difficulty).bulletSpeed;
    const int total=count(p,beat);
    if(beat==0) {
        const float locked=std::atan2(p.focus.y-centre.y,p.focus.x-centre.x);
        const auto radial=scoreGeometry::radial(locked+scoreGeometry::tau*ray/total);
        const float radius=94.f, minRadius=26.f*difficultyTuning(p.difficulty).gateWidth;
        const float turn=.25f/std::sqrt(pace);
        const float inward=-2.f*(radius-minRadius)/turn, rebound=-inward/turn;
        return {{centre.x+radial.x*radius,centre.y+radial.y*radius},
                {radial.x*inward,radial.y*inward},{radial.x*rebound,radial.y*rebound},2.f*turn,
                ray%4==0 ? BulletKind::Diamond : BulletKind::Orb};
    }
    const float gap=outletHalfAngle(p);
    const auto radial=scoreGeometry::radial(outletAngle(p)+gap+(scoreGeometry::tau-2.f*gap)*ray/(total-1));
    const float speed=(258.f+21.f*(ray%3))*pace;
    return {{centre.x+1.5f*radial.x,centre.y+1.5f*radial.y},{radial.x*speed,radial.y*speed},{},0.f,
            ray%3==0 ? BulletKind::Diamond : BulletKind::Needle};
}

inline float shellRadius(const SignaturePlan& p,float time) {
    const auto water=flood(p,0,0).pointAt(time);
    const auto centre=chamber(p);
    return std::hypot(water.x-centre.x,water.y-centre.y);
}

inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    return p.kind==BossSignature::RelayMute ? carrier(p,beat,ray) : flood(p,beat,ray);
}

} // namespace neon::spireTideEncore
