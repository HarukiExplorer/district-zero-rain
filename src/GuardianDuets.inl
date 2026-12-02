// Paired launchers in the railway and tideworks. Included after the score geometry helpers.
namespace neon::scoreGeometry {

inline BarragePath scissorDive(const SignaturePlan& p,int beat,int ray) {
    const int feathers=p.count(beat)/2;
    const int bank=ray%2 ? 1 : -1;
    const float span=float(ray/2)/(feathers-1);
    const float notch=p.readPoint(beat).x;
    const float room=bank>0 ? p.width-notch : notch;
    const float opposite=p.width-room;
    const float former=p.distinctFigures && beat ? p.readPoint(0).x : p.focus.x;
    float offset=std::abs(notch-former)+(span-.5f)*62.f;
    if(p.distinctFigures && !beat) {
        // The first upstage pair shows the open side of the scissors. Leave
        // the whole walk to the tip open until the trailing pair cuts behind.
        offset+=std::max(0.f,bank*(p.readPoint(1).x-notch));
    }
    offset=std::clamp(offset,22.f,std::max(22.f,room-3.f));
    const float landing=notch+bank*offset;
    // The first pair exchanges wings overhead. The second pair opens from the
    // centre; both folds straighten into diving feathers beside the same notch.
    const float launch=beat==0 ? notch-bank*std::min(opposite-3.f,66.f+p.width*.15f+54.f*span)
                               : notch+bank*std::min(room-3.f,9.f+21.f*span);
    const float direction=p.focus.y>=p.height*.5f ? 1.f : -1.f;
    const float rim=13.f+24.f*span;
    const float y=direction>0.f ? rim : p.height-rim;
    const float bend=(.65f+.16f*span)/speedScale(p);
    const float vx=2.f*(landing-launch)/bend;
    return {{launch,y},{vx,.52f*(p.focus.y-y)/bend},{-vx/bend,0.f},bend,
            (bank>0) != (beat!=0) ? BulletKind::Diamond : BulletKind::Needle};
}

inline BarragePath valveWake(const SignaturePlan& p,int beat,int ray) {
    const int drops=p.count(beat)/2;
    const int jet=ray%2 ? 1 : -1;
    const float span=float(ray/2)/(drops-1);
    const float slot=p.readPoint(beat).y;
    const float room=jet>0 ? p.height-slot : slot;
    const float distance=std::clamp(std::abs(slot-p.focus.y)+(span-.5f)*62.f,22.f,std::max(22.f,room-3.f));
    const float curl=std::min(std::max(0.f,room-distance-2.f),80.f*std::abs(2.f*span-1.f));
    const float bend=(.54f+.18f*span)/speedScale(p);
    const float depth=5.f+(beat ? 28.f : 17.f)*span;
    const float edge=p.side>0 ? depth : p.width-depth;
    const float pace=std::clamp(p.width*(.66f+.16f*span+.10f*beat),240.f,1040.f)*speedScale(p);
    // Two pressure lips curl into a horizontal slot. When the valve snaps shut,
    // the return lips unfold outward from that same slot, not around a rotating hub.
    const float start=slot+jet*(distance+(beat ? 0.f : curl));
    const float vy=(beat ? 1.f : -1.f)*jet*2.f*curl/bend;
    return {{edge,start},{p.side*pace,vy},{0.f,-vy/bend},bend,
            (jet>0) != (beat!=0) ? BulletKind::Orb : BulletKind::Diamond};
}

} // namespace neon::scoreGeometry
