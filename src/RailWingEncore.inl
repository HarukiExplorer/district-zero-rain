// Freight consists and feather wakes for the second-bar return calls.
namespace neon::railWingEncore {

inline int beats(const SignaturePlan& p) {
    return p.kind==BossSignature::BlockToken ? 2 : 3;
}

inline float delay(const SignaturePlan& p,int beat) {
    const float interval=p.kind==BossSignature::BlockToken ? 1.35f : 1.12f;
    return beat*interval*difficultyTuning(p.difficulty).warningTime;
}

inline Vec2 routeMark(const SignaturePlan& p,int beat,int draw) {
    const bool rail=p.kind==BossSignature::BlockToken;
    const float step=std::min(42.f,p.width*.145f);
    const bool nearHull=p.focus.y>44.f && p.focus.y<152.f;
    const float outward=p.focus.x<p.width*.5f ? -1.f : 1.f;
    const float shoulder=outward<0.f ? p.focus.x : p.width-p.focus.x;
    const float hand=nearHull && shoulder>2.f*step+18.f ? outward :
                     p.focus.x==p.width*.5f ? float(p.side) : -outward;
    // Above the nose, keep the entire crossing outside the hull's patrol altitude.
    float y=p.focus.y;
    if(nearHull) y=y<98.f ? 43.f : 153.f;
    float offset=step*(beat+1);
    if(rail) {
        // All three signals share the approach. Read the points for the
        // second train: run through, reverse to the old track, or hold.
        if(beat==1 && draw==2) offset=0.f;
        if(beat==1 && draw==3) offset=step;
    } else {
        if(y<=44.f) {
            constexpr float arc[]{.83f,1.50f,2.12f};
            constexpr float hook[]{.83f,.05f,.95f};
            constexpr float elbow[]{.83f,1.03f,2.05f};
            const float roof=y<29.f ? 44.f : 14.f;
            offset=step*(draw==2 ? hook[beat] : draw==3 ? elbow[beat] : arc[beat]);
            y=std::lerp(y,roof,draw==3 ? float(beat==1) : beat*.5f);
        } else {
            constexpr Vec2 arc[]{{.91f,0.f},{1.49f,25.f},{1.20f,66.f}};
            constexpr Vec2 hook[]{{.91f,0.f},{.10f,15.f},{.97f,42.f}};
            constexpr Vec2 elbow[]{{.91f,0.f},{.91f,42.f},{1.87f,42.f}};
            const Vec2 wing=draw==2 ? hook[beat] : draw==3 ? elbow[beat] : arc[beat];
            const float bend=y>p.height*.5f ? -1.f : 1.f;
            offset=step*wing.x;
            y+=bend*wing.y;
        }
    }
    return {scoreGeometry::inset(p.focus.x+hand*offset,p.width,11.f),
            scoreGeometry::inset(y,p.height,14.f)};
}

inline Vec2 mark(const SignaturePlan& p,int beat) {
    return routeMark(p,beat,p.routeVariant);
}

inline int count(const SignaturePlan& p,int) {
    const int rank=int(p.difficulty);
    return p.kind==BossSignature::BlockToken ? 2*(3+rank/2)*7 : 2*(12+2*rank);
}

inline BarragePath train(const SignaturePlan& p,int beat,int ray) {
    const int cars=count(p,beat)/14;
    const int bank=ray/(7*cars), car=(ray/7)%cars, rivet=ray%7;
    const auto siding=mark(p,0), exchange=mark(p,1);
    // The two banks pass in opposite directions. On the return the occupied
    // rails bracket the second platform; the outgoing train closes the first.
    const float hand=siding.x>p.focus.x ? 1.f : -1.f;
    const float nextTrack=p.routeVariant<=1 ? exchange.x :
        scoreGeometry::inset(2.f*siding.x-p.focus.x,p.width,11.f);
    const float farRail=nextTrack+hand*std::min(27.f,p.width*.08f);
    // A red signal for both exits keeps the siding safe. A reversing signal
    // closes the siding and the through track, leaving the entry track open.
    float rail=bank==0 ? p.focus.x : nextTrack;
    if(beat==1 && p.routeVariant!=3) {
        rail=bank==0 ? siding.x : farRail;
        if(bank==1 && p.routeVariant==1) rail=p.focus.x;
        if(bank==1 && p.routeVariant==2) rail=nextTrack;
    }
    constexpr Vec2 body[]{{0.f,-6.f},{-6.f,-3.f},{6.f,-3.f},{-9.f,2.f},{9.f,2.f},{-7.f,8.f},{7.f,8.f}};
    const float sign=(bank==beat ? 1.f : -1.f)*(siding.y>p.height*.5f ? 1.f : -1.f);
    const float speed=(408.f+34.f*bank)*difficultyTuning(p.difficulty).bulletSpeed;
    // Near the rim each roof emerges at the signal rather than spawning
    // outside the field and being culled before the advertised pass.
    const float crossing=.090f+.17f*car/(cars-1)+body[rivet].y/speed;
    const float y=std::clamp(siding.y-sign*speed*crossing,2.f,p.height-2.f);
    const float hold=std::max(0.f,crossing-std::abs(siding.y-y)/speed);
    return {{rail+body[rivet].x,y},{0.f,sign*speed},{},0.f,
            rivet==0 ? BulletKind::Diamond : bank==0 ? BulletKind::Needle : BulletKind::Orb,0.f,hold};
}

inline BarragePath feather(const SignaturePlan& p,int beat,int ray) {
    const int half=count(p,beat)/2, bank=ray/half, plume=ray%half;
    const Vec2 centre=mark(p,beat), previous=beat==0 ? p.focus : mark(p,beat-1);
    const Vec2 next=beat==2 ? Vec2{2.f*centre.x-previous.x,2.f*centre.y-previous.y} : mark(p,beat+1);
    // As the wing changes course its outer feather crosses the two unlit
    // exits. Repeating either of the other flights now meets an actual tip.
    const bool closesExit=p.routeVariant>0 && beat==1 && plume==half-1;
    const Vec2 tip=closesExit ? routeMark(p,beat,1+(p.routeVariant+bank)%3) : bank==0 ? previous : next;
    const float distance=std::hypot(tip.x-centre.x,tip.y-centre.y);
    const Vec2 normal{(tip.x-centre.x)/std::max(1.f,distance),(tip.y-centre.y)/std::max(1.f,distance)};
    const float s=float(plume)/(half-1);
    const float span=plume==0 || closesExit ? distance : 23.f*difficultyTuning(p.difficulty).gateWidth+94.f*s;
    const Vec2 tangent{-normal.y,normal.x};
    const float alongNext=tangent.x*(next.x-centre.x)+tangent.y*(next.y-centre.y);
    const float hand=bank==0 && std::abs(alongNext)>.05f ? (alongNext>0.f ? -1.f : 1.f) :
                     (beat%2 ? -p.side : p.side);
    const float pace=(324.f+134.f*s)*difficultyTuning(p.difficulty).bulletSpeed;
    const float bow=pace*(2.4f+1.1f*s);
    const float pass=.068f+.042f*s;
    // Each feather describes a parabola with its nearest point on the
    // outer edge of the wake. It peels away on a tangent after the bend.
    const Vec2 origin{centre.x+normal.x*(span+.5f*bow*pass*pass)-tangent.x*hand*pace*pass,
                      centre.y+normal.y*(span+.5f*bow*pass*pass)-tangent.y*hand*pace*pass};
    return {origin,{tangent.x*hand*pace-normal.x*bow*pass,tangent.y*hand*pace-normal.y*bow*pass},
            {normal.x*bow,normal.y*bow},.48f, bank==0 ? BulletKind::Diamond : BulletKind::Needle};
}

inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    return p.kind==BossSignature::BlockToken ? train(p,beat,ray) : feather(p,beat,ray);
}

inline Vec2 anchor(const SignaturePlan& p,int beat) {
    return path(p,beat,0).origin;
}
} // namespace neon::railWingEncore
