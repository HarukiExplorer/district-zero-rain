// Short, two-beat challenges from the wardens, plus the outer districts' closing moves.
namespace neon::districtSignal {
using scoreGeometry::distanceToEdge;
using scoreGeometry::inset;
using scoreGeometry::pi;
using scoreGeometry::radial;
using scoreGeometry::readingSide;
using scoreGeometry::speedScale;
using scoreGeometry::Staff;

inline float spacing(BossSignature kind) {
    using enum BossSignature;
    switch(kind) {
    case GateLatch: case Slackline: case Signet: return .73f;
    case RouteSwitch: case RavenSlip: case Counterweight: return .67f;
    case FareFold: case Overtone: case Mooring: return .64f;
    case Tightrope: case Perforation: case Sounding: return .47f;
    default: return .56f;
    }
}

inline Vec2 refuge(const SignaturePlan& p,int beat) {
    if(sealWorkshop::used(p)) return sealWorkshop::refuge(p,beat);
    using enum BossSignature;
    float x=0.f,y=0.f;
    switch(p.kind) {
    case GateLatch:
        // The upper two sidings stay above the signalman's patrol. Alternating
        // the row here keeps the next token exchange clear of the locomotive.
        if(p.focus.y<98.f) {
            const float first=p.focus.y<31.f ? 48.f : 14.f;
            return {p.focus.x,p.distinctFigures && beat ? (first==48.f ? 14.f : 48.f) : first};
        }
        if(p.distinctFigures && beat) return p.focus;
        y=56.f;
        break;
    case RouteSwitch:
        if(p.revisedSteps && p.focus.y<148.f) {
            // The top track runs over the roof of the signal box. Alternate
            // between its two clearances instead of stepping into the hull at y=98.
            float firstY=149.f, secondY=197.f;
            if(p.focus.y<=98.f) {
                firstY=p.focus.y<31.f ? 14.f : 48.f;
                secondY=p.focus.y<31.f ? 48.f : 14.f;
            }
            const float outward=p.focus.x<p.width*.5f ? -1.f : 1.f;
            const bool room=outward<0 ? p.focus.x>=65.f : p.focus.x<=p.width-65.f;
            const float switchSide=p.focus.y>48.f && room ? outward : readingSide(p);
            return {inset(p.focus.x+(beat<2 ? 54.f*switchSide : 0.f),p.width,11.f),beat==0 ? firstY : secondY};
        }
        x=p.revisedSteps ? (beat<2 ? 54.f : 0.f) : 54.f+3.f*beat;
        y=p.revisedSteps && beat>0 ? 48.f : 0.f;
        break;
    case RavenSlip:
        if(p.revisedSteps && p.focus.y>48.f && p.focus.y<148.f) {
            // At cockpit level peel above or below the hull before following
            // its wake. Use the outer shoulder when it has room for the wing.
            const float outward=p.focus.x<p.width*.5f ? -1.f : 1.f;
            const float shoulder=outward<0.f ? p.focus.x-11.f : p.width-11.f-p.focus.x;
            const float drift=shoulder>=26.f ? outward*std::min(63.f,shoulder)
                                             : -outward*std::min(63.f,.16f*p.width);
            return {inset(p.focus.x+(beat==2 ? 0.f : drift),p.width,11.f),p.focus.y<=98.f ? 14.f : 185.f};
        }
        x=p.revisedSteps && beat==2 ? 0.f : 63.f;
        break;
    case TicketPunch: x=38.f; y=24.f; break;
    case Perforation:
        x=p.distinctFigures ? 44.f : 42.f+5.f*beat;
        if(p.distinctFigures && beat) y=48.f;
        break;
    case FareFold: x=49.f; break;
    case Tightrope: x=44.f; break;
    case Slackline: y=48.f; break;
    case Counterweight: x=56.f; if(p.distinctFigures && beat) y=49.f; break;
    case ForkProngs: x=43.f; break;
    case BeatNote: y=p.distinctFigures ? (beat ? 94.f : 44.f) : 44.f+4.f*beat; break;
    case Overtone: x=50.f; break;
    case Bobline: x=41.f; break;
    case Sounding: x=p.distinctFigures && beat ? 0.f : 46.f+4.f*beat; break;
    case Mooring: y=55.f; break;
    case WaxDrip: x=47.f; break;
    case Signet: x=39.f; y=30.f; if(p.distinctFigures && beat) {x*=2.f; y*=2.f;} break;
    case WickFlame: x=52.f; break;
    default: return p.focus;
    }
    const float vertical=p.focus.y>p.height*.5f ? -1.f : 1.f;
    return {inset(p.focus.x+x*readingSide(p),p.width,11.f),inset(p.focus.y+y*vertical,p.height,14.f)};
}

inline float forward(const SignaturePlan& p) { return p.focus.y>=p.height*.5f ? 1.f : -1.f; }

// Both signal boxes carry these same two block signs. The little runner on
// the mast makes contact with one sign at release; only its track goes live.
inline Vec2 blockContact(const SignaturePlan& p,int beat) {
    return {p.side>0 ? 10.f : p.width-10.f,beat ? refuge(p,0).y : p.focus.y};
}

inline Vec2 blockRunner(const SignaturePlan& p,int beat,float progress) {
    const auto contact=blockContact(p,beat);
    const float previous=blockContact(p,1-beat).y;
    return {contact.x,std::lerp(previous,contact.y,std::clamp(progress,0.f,1.f))};
}

inline bool verticalStaff(const SignaturePlan& p,int beat) {
    using enum BossSignature;
    return p.kind!=Slackline && p.kind!=BeatNote && !(p.distinctFigures && p.kind==Perforation && beat==1);
}

inline Vec2 source(const SignaturePlan& p,int beat) {
    if(sealWorkshop::used(p)) return sealWorkshop::source(p,beat);
    using enum BossSignature;
    const auto gap=refuge(p,beat);
    const float floor=forward(p)>0.f ? p.height-5.f : 5.f;
    const float roof=p.height-floor;
    const float edge=(beat ? -p.side : p.side)>0 ? 5.f : p.width-5.f;
    if(p.revisedSteps && (p.kind==RouteSwitch || p.kind==RavenSlip))
        return p.path(beat,p.count(beat)/2).origin;
    switch(p.kind) {
    case GateLatch: return p.distinctFigures ? blockContact(p,beat) : Vec2{edge,gap.y};
    case BeatNote: return {edge,gap.y};
    case Slackline: {
        const float wind=p.focus.x<p.width*.30f ? -1.f : p.focus.x>p.width*.70f ? 1.f : (beat ? -p.side : p.side);
        return {inset(p.focus.x-wind*std::min(p.width*.35f,159.f),p.width,4.f),gap.y};
    }
    case RouteSwitch: case Mooring: {
        auto dir=p.kind==RouteSwitch ? radial(forward(p)*pi*.5f-.29f-.13f*beat) : radial(-.28f-.11f*beat);
        if (p.kind==Mooring && beat) dir.x=-dir.x;
        const float back=std::max(0.f,distanceToEdge(p,p.focus,{-dir.x,-dir.y})-4.f);
        return {p.focus.x-dir.x*back,p.focus.y-dir.y*back};
    }
    case RavenSlip: return {p.focus.x,roof};
    case FareFold: return {gap.x,inset(p.focus.y+(beat ? 1.f : -1.f)*forward(p)*108.f,p.height,4.f)};
    case Perforation: if(!verticalStaff(p,beat)) return {edge,gap.y}; return {gap.x,roof};
    case TicketPunch: return p.focus;
    case Signet: return p.distinctFigures && beat ? refuge(p,0) : p.focus;
    case Overtone: return {p.focus.x,p.focus.y-forward(p)*153.f};
    case Bobline: return {gap.x,p.focus.y-forward(p)*96.f};
    case Counterweight: return {gap.x,beat ? floor : roof};
    case WickFlame: return {gap.x,inset(p.focus.y+forward(p)*58.f,p.height,4.f)};
    case ForkProngs: return {gap.x,p.focus.y-forward(p)*180.f};
    default: return {gap.x,roof};
    }
}

inline int rayCount(const SignaturePlan& p,int beat) {
    if(sealWorkshop::used(p)) return sealWorkshop::count(p);
    using enum BossSignature;
    const int rank=int(p.difficulty);
    switch(p.kind) {
    case GateLatch: return p.distinctFigures ? 4*(7+rank) : 2*Staff(p,beat,false).count();
    case RouteSwitch: return 2*(11+2*rank);
    case RavenSlip: return 2*(13+2*rank);
    case TicketPunch: return 18+4*rank;
    case Perforation: case Tightrope: case Sounding: case WaxDrip: return 2*Staff(p,beat,verticalStaff(p,beat)).count();
    case Counterweight: return 2*(9+2*rank)+int(p.distinctFigures && beat==1);
    case FareFold: case ForkProngs: return 2*(9+2*rank);
    case Slackline: case BeatNote: return 2*Staff(p,beat,false).count();
    case Overtone: return 2*(14+2*rank);
    case Bobline: return Staff(p,beat,true).count()*2;
    case Mooring: return 2*(10+rank);
    case Signet: return 4*(5+rank);
    case WickFlame: return 2*(10+2*rank);
    default: return 0;
    }
}

// Locked straight and diagonal strokes enter at the actual edge even when
// the receiver is in a corner. Offsets are perpendicular to the stroke.
inline BarragePath stroke(const SignaturePlan& p,Vec2 axis,float offset,float pace,BulletKind kind) {
    const float back=std::max(0.f,distanceToEdge(p,p.focus,{-axis.x,-axis.y})-4.f);
    return {{p.focus.x-axis.x*back-axis.y*offset,p.focus.y-axis.y*back+axis.x*offset},
            {axis.x*pace,axis.y*pace},{},0.f,kind};
}

inline BarragePath latch(const SignaturePlan& p,int beat,int ray) {
    if(p.distinctFigures) {
        const int bank=ray%2, trail=(ray/2)%2, teeth=p.count(beat)/4;
        const float u=2.f*(ray/4)/(teeth-1)-1.f;
        const auto contact=blockContact(p,beat);
        const float sign=bank ? -1.f : 1.f;
        // The arm passes the cockpit as the contact closes. The wheels then
        // coast straight through, leaving their old siding immediately reusable.
        const float room=sign>0.f ? p.focus.x-3.f : p.width-p.focus.x-3.f;
        const float clearance=std::abs(refuge(p,beat).y-contact.y);
        const float depth=std::min(11.f,clearance*.20f);
        // The two roof sidings are closer than the lower tracks. Their near
        // relays sit beside the pilot's column and clear before she crosses back.
        const float run=std::min(room,(clearance<40.f ? 9.f : 72.f)+3.f*trail+3.f*(1.f-std::abs(u)));
        const float speed=(clearance<40.f ? 940.f : 790.f)*speedScale(p);
        return {{p.focus.x-sign*run,contact.y+u*depth},{sign*speed,0.f},{},0.f,
                bank ? BulletKind::Needle : BulletKind::Diamond};
    }
    const Staff rows(p,beat,false);
    const float y=rows.at(ray/2), side=ray%2 ? 1.f : -1.f;
    const float start=side>0.f ? 4.f : p.width-4.f;
    const float time=(.76f+.06f*((ray/2+beat)%3))/speedScale(p);
    const float distance=std::max(12.f,(p.focus.x-start)*side+18.f);
    const float speed=side*2.f*distance/time;
    // The signal arms meet, stop, then pull apart along the same teeth.
    return {{start,y},{speed,0.f},{-speed/time,0.f},time*1.5f,beat ? BulletKind::Needle : BulletKind::Diamond};
}

inline BarragePath switching(const SignaturePlan& p,int beat,int ray) {
    const int bank=ray%2 ? 1 : -1, rails=p.count(beat)/2;
    const float t=2.f*(ray/2)/(rails-1)-1.f;
    if(p.revisedSteps) {
        // The signalman locks the pilot's last track, then its crossing, then
        // both points of the turnout. Each throws only after the previous train passes.
        Vec2 axis{0.f,forward(p)};
        Vec2 aim=beat==0 ? p.focus : refuge(p,beat-1);
        if(beat==1) axis={aim.x>=p.width*.5f ? 1.f : -1.f,0.f};
        if(beat==2) axis=radial(forward(p)*pi*.5f+bank*.53f);
        aim.x=inset(aim.x-axis.y*t*15.f,p.width,4.f);
        aim.y=inset(aim.y+axis.x*t*15.f,p.height,4.f);
        const float back=std::max(0.f,distanceToEdge(p,aim,{-axis.x,-axis.y})-4.f);
        const float travel=(.45f+(bank>0 ? .08f : 0.f)+.025f*std::abs(t))/speedScale(p);
        const float speed=std::max(240.f,back/travel);
        return {{aim.x-axis.x*back,aim.y-axis.y*back},{axis.x*speed,axis.y*speed},{},0.f,
                bank<0 ? BulletKind::Needle : BulletKind::Diamond};
    }
    const auto dir=radial(forward(p)*pi*.5f+bank*(.29f+.13f*beat+.075f*t));
    return stroke(p,dir,t*12.f,(243.f+65.f*beat+46.f*(1.f-std::abs(t)))*speedScale(p),
                  bank<0 ? BulletKind::Needle : BulletKind::Diamond);
}

inline BarragePath raven(const SignaturePlan& p,int beat,int ray) {
    const float side=ray%2 ? 1.f : -1.f;
    const float t=float(ray/2)/(p.count(beat)/2-1);
    if(p.revisedSteps) {
        // The leader opens a wake, the wingman rakes the pilot's old lane,
        // then both wings close on the wake. The leading edge of the second
        // pass arrives locally so the pilot can turn back as the feathers clear.
        const auto wake=refuge(p,0);
        const float direction=forward(p);
        float offset=26.f+65.f*t;
        if(beat==1) offset=50.f+36.f*t;
        if(beat==2) offset=14.f*t;
        float lane=inset(wake.x+side*offset,p.width,4.f);
        if(beat<2 && ray==0) lane=p.focus.x;
        const float bankSpan=beat==1 ? 21.f+16.f*t : 61.f+46.f*t;
        const float launch=inset(lane+side*(beat==2 ? bankSpan : -bankSpan),p.width,4.f);
        const float contactY=beat==0 ? p.focus.y : wake.y;
        const float y=beat==1 ? contactY-direction*(75.f+18.f*t) :
                                (direction>0.f ? 8.f+19.f*t : p.height-8.f-19.f*t);
        const float travel=(beat==1 ? .13f+.024f*t : .49f+.07f*t)/speedScale(p);
        const float bend=travel*.52f;
        const float vx=2.f*(lane-launch)/bend;
        return {{launch,y},{vx,(contactY-y)/travel},{-vx/bend,0.f},bend,
                (side>0.f)!=(beat==1) ? BulletKind::Needle : BulletKind::Diamond};
    }
    const auto mark=refuge(p,beat);
    const float wing=std::min(side>0.f ? p.width-mark.x : mark.x,18.f+59.f*t);
    const float y=source(p,beat).y+forward(p)*34.f*t;
    const float time=(.57f+.23f*t)/speedScale(p);
    if(ray==0) return stroke(p,{0.f,forward(p)},0.f,423.f*speedScale(p),BulletKind::Needle);
    // Feathers bank sharply outward in order from root to tip. The wingman
    // echoes the leader on the other bank before both peel away together.
    const float slew=side*(beat==2 ? 320.f : ((beat==0)==(side>0.f) ? 240.f : 95.f))*speedScale(p);
    return {{mark.x+side*wing,y},{0.f,forward(p)*(270.f+105.f*t)*speedScale(p)},
            {slew/time,0.f},time,t>.72f ? BulletKind::Diamond : BulletKind::Needle};
}

inline BarragePath punch(const SignaturePlan& p,int beat,float ray) {
    const auto mark=refuge(p,beat);
    const float opening=std::atan2(mark.y-p.focus.y,mark.x-p.focus.x), half=.39f;
    const float theta=opening+half+(2.f*pi-2.f*half)*ray/(p.count(beat)-1);
    const auto dir=radial(theta);
    // Four rounded bites expand out of the ticket. Punch two rotates them
    // through an eighth turn, while both impressions retain a common tear.
    const float tooth=.5f+.5f*std::cos(4.f*theta+beat*pi);
    const float pace=(156.f+76.f*tooth)*speedScale(p);
    return {{p.focus.x+4.f*dir.x,p.focus.y+4.f*dir.y},{dir.x*pace,dir.y*pace},{},0.f,
            tooth>.53f ? BulletKind::Diamond : BulletKind::Orb};
}

inline BarragePath fold(const SignaturePlan& p,int beat,int ray) {
    const int leaf=ray%2 ? 1 : -1;
    const float t=float(ray/2)/(p.count(beat)/2-1);
    const auto mark=refuge(p,beat);
    const float extent=leaf>0 ? p.width-mark.x : mark.x;
    const float fold=std::min(extent-3.f,ray/2==0 ? std::abs(p.focus.x-mark.x) : 18.f+65.f*t);
    const float width=std::min(extent-fold-2.f,48.f+58.f*t);
    const float time=(.67f+.22f*t)/speedScale(p);
    const float y=p.focus.y-forward(p)*(108.f+57.f*t);
    const float vx=-2.f*leaf*width/time;
    // The inside edge of one leaf grazes the locked spot at the fold, then
    // the two halves run back outward; the other crease folds from below.
    const float direction=beat ? -forward(p) : forward(p);
    return {{mark.x+leaf*(fold+width),beat ? 2.f*p.focus.y-y : y},{vx,(p.focus.y-y)*(beat ? -1.f : 1.f)/time},
            {-vx/time,0.f},time*1.65f,direction>0.f ? BulletKind::Diamond : BulletKind::Needle};
}

inline BarragePath weights(const SignaturePlan& p,int beat,int ray) {
    if(p.distinctFigures && beat && ray==p.count(beat)-1) {
        // A locking pin rides across the old rung when the counterweight falls.
        // Climb the cable before it arrives; the weights keep passing on both sides.
        const auto old=refuge(p,0);
        const float sign=old.x>=p.width*.5f ? 1.f : -1.f;
        const float distance=std::min(190.f,sign>0.f ? old.x-4.f : p.width-old.x-4.f);
        return {{old.x-sign*distance,old.y},{sign*distance*speedScale(p)/.53f,0.f},{},0.f,BulletKind::Diamond};
    }
    const float t=float(ray/2)/(p.count(beat)/2-1), bank=ray%2 ? 1.f : -1.f;
    const auto mark=refuge(p,beat);
    const float dist=ray/2==0 ? std::abs(mark.x-p.focus.x) : 21.f+std::floor(t*4.f)*17.f;
    const float x=mark.x+bank*std::min(dist,(bank>0.f ? p.width-mark.x : mark.x)-2.f);
    const float down=(beat ? -bank : bank);
    const float scale=speedScale(p);
    const float depth=6.f+std::fmod(4.f*t,1.f)*48.f;
    // The falling weight pulls its smaller counterweight upwards. At the
    // second chime the cable reverses and swaps the fast, heavy bank.
    return {{x,down>0.f ? depth : p.height-depth},{0.f,down*(down>0.f ? 94.f : 216.f)*scale},
            {0.f,down*(down>0.f ? 426.f : 173.f)*scale*scale},.82f/scale,
            down>0.f ? BulletKind::Orb : BulletKind::Needle};
}

inline BarragePath prongs(const SignaturePlan& p,int beat,int ray) {
    const auto gap=refuge(p,beat);
    const float t=float(ray/2)/(p.count(beat)/2-1), side=ray%2 ? 1.f : -1.f;
    const float clearance=ray/2==0 ? std::abs(p.focus.x-gap.x) : 19.f+38.f*t;
    const float bend=(.49f+.16f*t)/speedScale(p);
    // The stem splits into two prongs high above the pilot. Their launch
    // velocity falls to zero sideways at the split, then the notes go straight.
    const float vx=2.f*side*clearance/bend;
    return {{gap.x,p.focus.y-forward(p)*(180.f+18.f*t)},
            {vx,forward(p)*(134.f+48.f*t)/bend},{-vx/bend,0.f},bend,
            (ray/2+beat)%3 ? BulletKind::Needle : BulletKind::Orb};
}

inline BarragePath overtoneRing(const SignaturePlan& p,int beat,int ring,float note) {
    const auto hub=source(p,beat), gap=refuge(p,beat);
    const int notes=p.count(beat)/2;
    const float facing=std::atan2(gap.y-hub.y,gap.x-hub.x);
    const float notch=std::atan2(20.f,std::hypot(gap.x-hub.x,gap.y-hub.y));
    const float turn=notch+(2.f*pi-2.f*notch)*note/(notes-1);
    const float angle=note==0.f ? std::atan2(p.focus.y-hub.y,p.focus.x-hub.x) : facing+turn;
    const auto dir=radial(angle);
    const float harmonic=.5f+.5f*std::cos((ring ? 3.f : 2.f)*angle+beat*pi);
    const float pace=(ring ? 206.f+53.f*harmonic : 131.f+44.f*harmonic)*speedScale(p);
    return {hub,{dir.x*pace,dir.y*pace},{},0.f,ring ? BulletKind::Diamond : BulletKind::Orb};
}

inline BarragePath overtone(const SignaturePlan& p,int beat,int ray) {
    return overtoneRing(p,beat,ray%2,float(ray/2));
}

inline BarragePath signet(const SignaturePlan& p,int beat,int ray) {
    const auto gap=refuge(p,beat);
    const auto center=source(p,beat);
    const float facing=std::atan2(gap.y-center.y,gap.x-center.x);
    const float notch=.38f;
    const float theta=facing+notch+(2.f*pi-2.f*notch)*ray/(p.count(beat)-1);
    const auto dir=radial(theta);
    const float turn=theta+beat*pi*.25f;
    const float square=(74.f+15.f*beat)/std::max(std::abs(std::cos(turn)),std::abs(std::sin(turn)));
    // At a wall the rest of the seal begins just outside the glass. Keeping
    // a physical stamp radius also keeps the lifting edge moving visibly.
    const float distance=std::min(std::max(48.f,distanceToEdge(p,center,dir)-2.f),square);
    const float time=(.57f+.04f*beat)/speedScale(p);
    const float pace=-2.f*distance/time;
    // The square border contracts to the locked spot, pauses at contact,
    // then lifts back off the page along the same lines.
    return {{center.x+distance*dir.x,center.y+distance*dir.y},{dir.x*pace,dir.y*pace},
            {-dir.x*pace/time,-dir.y*pace/time},time*1.6f,beat ? BulletKind::Diamond : BulletKind::Orb};
}

inline BarragePath flame(const SignaturePlan& p,int beat,int ray) {
    const auto gap=refuge(p,beat);
    const int bank=ray%2 ? 1 : -1;
    const float t=float(ray/2)/(p.count(beat)/2-1);
    const float lip=ray/2==0 ? std::abs(gap.x-p.focus.x) : 17.f+34.f*t;
    const float radius=22.f+35.f*t, theta=-(1.5f+.54f*t+.13f*beat);
    const float rise=-forward(p), omega=-(4.2f-.65f*t)*speedScale(p);
    const float curl=bank*rise*omega;
    const float arc=(-3.62f-theta)/omega;
    const Vec2 hub{gap.x+bank*(lip+radius),p.focus.y+rise*22.f*t};
    const Vec2 offset{bank*radius*std::cos(theta),rise*radius*std::sin(theta)};
    return {{hub.x+offset.x,hub.y+offset.y},{-curl*offset.y,curl*offset.x},{},arc,
            ray/2%3 ? BulletKind::Needle : BulletKind::Orb,curl};
}

// Punched paper, humming wires and soundings all have straight staff lines.
// Each instrument shapes motion along or across its lines differently.
inline BarragePath staffNote(const SignaturePlan& p,int beat,int ray,float between=0.f) {
    using enum BossSignature;
    const bool vertical=verticalStaff(p,beat);
    const Staff staff(p,beat,vertical);
    const int row=ray/2, echo=ray%2;
    const float line=staff.at(row)+between*staff.pitch, scale=speedScale(p);
    const float direction=vertical ? forward(p) : (beat ? -p.side : p.side);
    const float length=vertical ? p.height : p.width;
    const auto point=[&](float along,float cross) {return vertical ? Vec2{cross,along} : Vec2{along,cross};};
    const auto rim=[&](float depth){return direction>0.f ? depth : length-depth;};
    switch(p.kind) {
    case Perforation: {
        const float dash=11.f*(row%3)+echo*19.f;
        return {point(rim(4.f+dash),line),point(direction*(254.f+20.f*beat)*scale,0.f),{},0.f,
                echo ? BulletKind::Needle : BulletKind::Diamond};
    }
    case Tightrope: {
        const float sign=echo ? -direction : direction;
        const float end=sign>0.f ? 5.f : length-5.f;
        // Beads run along the two cables in opposite directions. Knots on
        // every fourth rung arrive together even though the cables counter-run.
        const float startY=end+sign*(7.f+(row%4)*12.f);
        const float lean=((row+beat)%2 ? 1.f : -1.f)*(.16f+.035f*(row%3));
        const float startX=inset(line+lean*(startY-p.focus.y),p.width,2.f);
        const float slope=startY!=p.focus.y ? (startX-line)/(startY-p.focus.y) : 0.f;
        const float pace=sign*(195.f+41.f*echo+21.f*beat)*scale;
        return {{startX,startY},{slope*pace,pace},{},0.f,
                row%4==0 ? BulletKind::Orb : BulletKind::Needle};
    }
    case Slackline: {
        const float slot=refuge(p,beat).y, side=line<slot ? -1.f : 1.f;
        const float sag=std::min(echo ? 38.f : 19.f,side>0.f ? p.height-line-2.f : line-2.f);
        const float bend=(.77f+.07f*(row%3))/scale;
        const float x=source(p,beat).x;
        return {{x,line+side*sag},{(p.focus.x-x)/bend,-side*2.f*sag/bend},
                {0.f,2.f*side*sag/(bend*bend)},bend*1.47f,echo ? BulletKind::Orb : BulletKind::Diamond};
    }
    case BeatNote: {
        const float compression=.5f+.5f*std::cos((row+between)*.87f+beat*pi);
        if(p.distinctFigures) {
            // The two frequencies beat together at the old height. Their next
            // node is a further step up (or down), leaving the first node exposed.
            const float sign=echo ? -direction : direction;
            const float travel=(.072f+.042f*compression+.017f*echo)/scale;
            const float run=std::min(sign>0.f ? p.focus.x-3.f : p.width-p.focus.x-3.f,
                                     (echo ? 57.f : 87.f)+18.f*compression);
            return {{p.focus.x-sign*run,line},{sign*run/travel,0.f},{},0.f,
                    echo ? BulletKind::Diamond : BulletKind::Orb};
        }
        const float depth=9.f+(echo ? 0.f : 50.f)*compression;
        const float pace=std::clamp(p.width*.60f,215.f,960.f)*(echo ? 1.37f : .86f)*scale;
        return {point(rim(depth),line),point(direction*pace,0.f),{},0.f,echo ? BulletKind::Needle : BulletKind::Orb};
    }
    case Bobline: {
        const float crest=p.focus.y-direction*((echo ? -1.f : 1.f)*(64.f+33.f*std::sin((row+between)*.9f+beat)));
        const float bend=(.62f+.11f*echo)/scale, speed=2.f*(p.focus.y-crest)/bend;
        return {point(crest,line),point(speed,0.f),point(-speed/bend,0.f),bend*1.6f,
                echo ? BulletKind::Needle : BulletKind::Orb};
    }
    case Sounding: {
        if(p.distinctFigures) {
            // The first sounding strikes the original column. The reflected
            // sounding comes up through the column the pilot just sheltered in.
            const float sign=beat ? -direction : direction;
            const float receiver=p.focus.y;
            const float travel=(.080f+.035f*echo+.015f*((row+beat)%3))/scale;
            const float reach=std::min(sign>0.f ? receiver-3.f : p.height-receiver-3.f,62.f+26.f*echo);
            const float acceleration=sign*reach/(travel*travel);
            return {{line,receiver-sign*reach},{0.f,sign*.5f*reach/travel},{0.f,acceleration},
                    travel,echo ? BulletKind::Orb : BulletKind::Needle};
        }
        const float depth=9.f+14.f*(row%4)+18.f*echo, gain=(echo ? 330.f : 530.f)*scale*scale;
        return {point(rim(depth),line),point(direction*(108.f+29.f*beat)*scale,0.f),
                point(direction*gain,0.f),.88f/scale,echo ? BulletKind::Needle : BulletKind::Diamond};
    }
    default: { // Waxy heads fall slowly, then stretch into fine, faster tails.
        const float depth=8.f+44.f*std::abs(std::sin((row+between)*.59f+beat))+echo*12.f;
        const float away=line<refuge(p,beat).x ? -1.f : 1.f;
        const float wax=std::min(away>0.f ? p.width-line-2.f : line-2.f,(echo ? 13.f : 46.f)*(.5f+.5f*std::cos(row+between)));
        const float bend=(echo ? .85f : .68f)/scale;
        const float vx=-2.f*away*wax/bend;
        return {point(rim(depth),line+away*wax),{vx,direction*(echo ? 192.f : 78.f)*scale},
                {-vx/bend,direction*(echo ? 127.f : 510.f)*scale*scale},bend,
                echo ? BulletKind::Needle : BulletKind::Orb};
    }
    }
}

inline BarragePath projectile(const SignaturePlan& p,int beat,int ray) {
    if(sealWorkshop::used(p)) return sealWorkshop::path(p,beat,ray);
    using enum BossSignature;
    switch(p.kind) {
    case GateLatch: return latch(p,beat,ray);
    case RouteSwitch: return switching(p,beat,ray);
    case RavenSlip: return raven(p,beat,ray);
    case TicketPunch: return punch(p,beat,ray);
    case FareFold: return fold(p,beat,ray);
    case Counterweight: return weights(p,beat,ray);
    case ForkProngs: return prongs(p,beat,ray);
    case Overtone: return overtone(p,beat,ray);
    case Mooring: {
        const float t=2.f*(ray/2)/(p.count(beat)/2-1)-1.f;
        const float theta=(ray%2 ? 1.f : -1.f)*(.28f+.11f*beat+.05f*t);
        auto dir=radial(theta);
        if(beat) dir.x=-dir.x;
        const float pace=std::clamp(p.width*.56f,248.f,960.f)+30.f*t+62.f*beat;
        return stroke(p,dir,t*12.f,pace*speedScale(p),
                      ray%2 ? BulletKind::Diamond : BulletKind::Needle);
    }
    case Signet: return signet(p,beat,ray);
    case WickFlame: return flame(p,beat,ray);
    default: return staffNote(p,beat,ray);
    }
}
} // namespace neon::districtSignal
