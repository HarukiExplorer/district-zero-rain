namespace neon::rail {

inline float roomSide(const SignaturePlan& p) {
    return p.focus.x<p.width*.5f ? 1.f : p.focus.x>p.width*.5f ? -1.f : float(p.side);
}

inline float clearDeck(float y) {
    if(y<98.f) return std::min(y,43.f);
    return std::max(y,155.f);
}

inline float ropeRow(const SignaturePlan& p,float distance) {
    // Keep a crossing above the locomotive on the upper deck. Lower cables
    // run toward the roomier half of the street.
    if(p.focus.y<98.f) return p.focus.y<30.f ? 45.f : 14.f;
    const float inward=p.focus.y<p.height*.5f ? 1.f : -1.f;
    return scoreGeometry::inset(std::max(p.focus.y+inward*distance,155.f),p.height,14.f);
}

inline BarragePath segment(Vec2 from,Vec2 to,float seconds,BulletKind ink) {
    return {.origin=from,.velocity={(to.x-from.x)/seconds,(to.y-from.y)/seconds},
            .curveTime=seconds,.kind=ink,.extinguishAtBend=true};
}

inline Vec2 wingSource(const SignaturePlan& p) {
    return {p.width*.5f-p.side*std::min(p.width*.23f,87.f),86.f};
}

inline Vec2 diveDirection(const SignaturePlan& p) {
    const auto port=wingSource(p);
    const float dx=p.focus.x-port.x,dy=p.focus.y-port.y;
    const float length=std::hypot(dx,dy);
    return length>.01f ? Vec2{dx/length,dy/length} : Vec2{0.f,1.f};
}

inline Vec2 wingEscape(const SignaturePlan& p) {
    const auto flight=diveDirection(p);
    const Vec2 normal{flight.y,-flight.x};
    Vec2 best=p.focus;
    float bestScore=-1.e6f;
    // Along the top edge the normal may point offscreen. A sidestep on the
    // upper service deck can still cross the firing line at a shallow angle.
    for(Vec2 direction:{normal,Vec2{-normal.x,-normal.y},Vec2{1,0},Vec2{-1,0},Vec2{0,1},Vec2{0,-1}}) {
        const float qx=scoreGeometry::inset(p.focus.x+direction.x*64.f,p.width,11.f);
        const float qy=p.focus.y+direction.y*64.f;
        const bool outer=std::min(std::abs(qx-p.width*.5f),std::abs(p.focus.x-p.width*.5f))>p.width*.12f+53.f;
        Vec2 q{qx,scoreGeometry::inset(outer ? qy : clearDeck(qy),p.height,14.f)};
        const float gap=std::abs((q.x-p.focus.x)*normal.x+(q.y-p.focus.y)*normal.y);
        const float score=std::min(gap,45.f)-.012f*std::abs(q.x-p.width*.5f)-.009f*std::hypot(q.x-p.focus.x,q.y-p.focus.y);
        if(score>bestScore) {bestScore=score;best=q;}
    }
    return best;
}

inline Vec2 ropePost(const SignaturePlan& p) {
    return {p.focus.x+roomSide(p)*std::min(101.f,p.width*.28f),p.readPoint(0).y};
}

} // namespace neon::rail

namespace neon {

inline Vec2 SignaturePlan::railMark(int beat) const {
    const float sign=rail::roomSide(*this),deck=rail::clearDeck(focus.y);
    switch(kind) {
    case BossSignature::TicketPunch:
        return beat ? focus : Vec2{focus.x+sign*39.f,deck};
    case BossSignature::FareFold:
        return {focus.x+sign*(beat ? 70.f : 24.f),deck};
    case BossSignature::Tightrope:
        return {focus.x+(beat ? sign*48.f : 0.f),rail::ropeRow(*this,43.f)};
    case BossSignature::Slackline: {
        if(focus.y<98.f) return {focus.x,beat ? (focus.y<30.f ? 14.f : 45.f) : rail::ropeRow(*this,38.f)};
        return {focus.x,rail::ropeRow(*this,beat ? 71.f : 29.f)};
    }
    default: return rail::wingEscape(*this);
    }
}

inline Vec2 SignaturePlan::railSource(int) const {
    switch(kind) {
    case BossSignature::WingDive: return rail::wingSource(*this);
    case BossSignature::TicketPunch: return focus;
    case BossSignature::Slackline: return rail::ropePost(*this);
    default: return {std::midpoint(railMark(0).x,railMark(1).x),railMark(0).y};
    }
}

inline int SignaturePlan::railCount() const {
    if(kind==BossSignature::WingDive) return 9+2*int(difficulty);
    return 24+4*int(difficulty);
}

inline BarragePath SignaturePlan::railPath(int beat,int ray) const {
    const auto first=railMark(0),last=railMark(1);
    const float across=rail::roomSide(*this);
    const int total=railCount();
    const float scale=difficultyTuning(difficulty).bulletSpeed;
    if(kind==BossSignature::WingDive) {
        const auto wing=rail::wingSource(*this);
        const float dx=focus.x-wing.x,dy=focus.y-wing.y;
        const float length=std::hypot(dx,dy);
        const auto flight=rail::diveDirection(*this);
        const float feather=2.f*ray/(total-1)-1.f;
        const float bow=feather*17.f;
        const Vec2 nib{wing.x-bow*flight.y,wing.y+bow*flight.x};
        const float contact=std::max(.38f,std::min(.80f,length/(490.f*scale)));
        const float speed=std::max(230.f,length/contact);
        return {nib,{flight.x*speed,flight.y*speed},{},0.f,ray%3 ? BulletKind::Needle : BulletKind::Diamond};
    }
    if(kind==BossSignature::TicketPunch) {
        if(!beat) {
            const float jaw=ray%2 ? 1.f : -1.f;
            const float tooth=(2.f*(ray/2)/(total/2-1)-1.f)*17.f;
            const Vec2 tip{focus.x+tooth,focus.y+jaw*.17f*std::abs(tooth)};
            return rail::segment({tip.x+jaw*.23f*tooth,tip.y+jaw*(56.f+.40f*std::abs(tooth))},
                                 tip,.135f/scale,BulletKind::Diamond);
        }
        // A pair of perforated rows follows the jaws. The nearest teeth sit
        // outside the stamped hole, including on the lower and upper rims.
        const int bank=ray%2 ? 1 : -1,row=(ray/2)%2;
        const float pitch=10.f+(int(Difficulty::Ultimate)-int(difficulty))*.70f;
        const float x=focus.x+bank*(17.f+pitch*(ray/4));
        const float drift=focus.y>=height*.5f ? 1.f : -1.f;
        const float y=focus.y-drift*(108.f+17.f*row);
        return {{x,y},{0.f,drift*318.f*scale},{},0.f,row ? BulletKind::Orb : BulletKind::Needle};
    }
    if(kind==BossSignature::Slackline) {
        const auto post=rail::ropePost(*this);
        const int group=ray%3, i=ray/3;
        const float u=float(i)/std::max(1,(total-1)/3);
        const float ridge=std::lerp(first.y,last.y,.51f);
        const float direction=last.y>first.y ? 1.f : -1.f;
        const float displacement=(group==0 ? 0.f : (group==1 ? 1.f : -1.f)*(2.f+3.f*std::sin(u*scoreGeometry::pi)));
        const bool trace=group==0;
        const float y=trace ? focus.y : ridge+displacement;
        const float depth=4.f+u*10.f;
        const Vec2 at{focus.x-across*depth,y};
        const Vec2 pin{post.x,trace ? y : ridge+displacement*.4f};
        const float interval=delay(1);
        if(!beat) return rail::segment(at,pin,interval,trace ? BulletKind::Needle : BulletKind::Orb);
        // The reflected crest passes the first waiting height. Both banks
        // share their last outgoing point with their first returning point.
        const float backTime=interval*.82f;
        const float crossing=trace ? first.y : ridge+displacement-direction*5.f;
        const float vx=(at.x-pin.x)/backTime;
        const float toPilot=(focus.x-pin.x)/vx;
        return {pin,{vx,(crossing-pin.y)/toPilot},{},0.f,trace ? BulletKind::Diamond : BulletKind::Orb};
    }
    const auto seam=railSource(beat);
    const int rib=ray/2;
    const float edge=ray%2 ? 1.f : -1.f;
    const bool wire=kind==BossSignature::Tightrope;
    if(rib<2) {
        // Bolts clear the previous deck after the leaf folds (or after a
        // knot has moved off the junction). A pilot camping there is struck.
        const Vec2 past=beat ? first : (rib==0 ? focus : last);
        return rail::segment({past.x,past.y+edge*(19.f+rib*4.f)},past,.075f/scale,BulletKind::Diamond);
    }
    const float notch=5.5f+(rib-2)*(wire ? 10.f : 7.f);
    const float opening=wire ? 70.f : 95.f;
    const float span=wire ? .44f : .61f;
    const float pleat=wire ? .0f : (rib%2==0 ? 2.5f : -2.5f);
    const Vec2 shut{seam.x+pleat,seam.y+edge*notch};
    const Vec2 open{shut.x+(wire ? 0.f : across*8.f),shut.y+edge*opening};
    if(!beat)
        return rail::segment(shut,open,span,wire ? BulletKind::Diamond : BulletKind::Needle);
    return rail::segment(open,shut,span,wire ? BulletKind::Orb : BulletKind::Diamond);
}

} // namespace neon
