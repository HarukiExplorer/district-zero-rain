// Later movements of the tower, floodgate and cathedral scores.
namespace neon::scoreGeometry {

// Tune the lattice to the locked position so that a hole between lattice
// samples cannot accidentally make standing still the solution on a wide field.
struct Staff {
    float lock, pitch;
    int first, last, omitFirst, omitCount;

    Staff(const SignaturePlan& p, int beat, bool columns) {
        const Vec2 refuge=p.readPoint(beat);
        const float extent=columns ? p.width : p.height;
        const float node=columns ? refuge.x : refuge.y;
        lock=columns ? p.focus.x : p.focus.y;
        if(p.distinctFigures && beat && (p.kind==BossSignature::Sounding || p.kind==BossSignature::BeatNote))
            lock=columns ? p.readPoint(beat-1).x : p.readPoint(beat-1).y;
        // Put a real tooth through the tempting wrong opening. A change of
        // viewport width cannot leave an accidental hole at that exact mark.
        if (p.revisedSteps && beat>0) {
            if (p.kind==BossSignature::Doppler) lock=p.readPoint(beat==1 ? 2 : 1).x;
            if (p.kind==BossSignature::Breakwater) lock=columns ? p.readPoint(beat-1).x : p.readPoint(beat-1).y;
        }
        if (p.revisedSteps && p.kind==BossSignature::Coda && beat==2) lock=p.readPoint(0).y;
        const auto tuning=difficultyTuning(p.difficulty);
        pitch=std::max(extent/37.f,22.f/tuning.rayCount);
        const bool topStaff=(p.kind==BossSignature::GateLatch || (p.revisedSteps && p.kind==BossSignature::Coda)) &&
                            p.focus.y<98.f && !columns;
        const float gap=(topStaff ? 12.f : 33.f)*tuning.gateWidth;
        first=int(std::ceil((3.f-lock)/pitch));
        last=int(std::floor((extent-3.f-lock)/pitch));
        omitFirst=std::max(first,int(std::ceil((node-gap-lock)/pitch)));
        const int omitLast=std::min(last,int(std::floor((node+gap-lock)/pitch)));
        omitCount=std::max(0,omitLast-omitFirst+1);
    }
    int count() const { return last-first+1-omitCount; }
    float at(int index) const {
        int line=first+index;
        if (line>=omitFirst) line+=omitCount;
        return lock+line*pitch;
    }
};

inline float speedScale(const SignaturePlan& p) { return difficultyTuning(p.difficulty).bulletSpeed; }

inline BarragePath doppler(const SignaturePlan& p,int beat,int ray,float between=0.f) {
    const Staff staff(p,beat,true);
    const float x=staff.at(ray/2)+between*staff.pitch, sign=p.focus.y>=p.height*.5f ? 1.f : -1.f;
    const float carrier=.5f+.5f*std::cos((x-p.focus.x)*.031f+beat*1.7f);
    const int echo=ray%2;
    const float depth=9.f+44.f*carrier+18.f*echo;
    if (p.revisedSteps) {
        // The first transmission and its overtones reach the listening line
        // before the short local echo. Only after the echo can the pilot step
        // across the printed teeth to the neighbouring receiver.
        const float scale=speedScale(p);
        const float receiverY=p.readPoint(beat).y;
        if (beat==1) {
            const float pace=(390.f+70.f*echo)*scale;
            const float time=(.10f+.032f*carrier+.010f*echo)/std::sqrt(scale);
            return {{x,receiverY-sign*pace*time},{0.f,sign*pace},{},0.f,
                    echo ? BulletKind::Needle : BulletKind::Orb};
        }
        const float y=sign>0.f ? depth : p.height-depth;
        const float time=(.67f+.06f*carrier-.075f*echo)/std::sqrt(scale);
        return {{x,y},{0.f,(receiverY-y)/time},{},0.f,echo ? BulletKind::Needle : BulletKind::Orb};
    }
    // The trailing crest is faster than the first; compression and overtaking
    // are visible even when the receiver starts against a wall.
    const float pace=(218.f+36.f*beat+86.f*echo+26.f*carrier)*speedScale(p);
    return {{x,sign>0.f ? depth : p.height-depth},{0.f,sign*pace},{},0.f,
            echo ? BulletKind::Needle : BulletKind::Orb};
}

inline BarragePath phaseKey(const SignaturePlan& p,int beat,int ray) {
    const bool columns=p.overheadChannel();
    const Staff staff(p,beat,columns);
    const int row=ray/2, twin=ray%2, step=(row+beat)%4;
    const float lane=staff.at(row);
    const float sign=(beat%2 ? -p.side : p.side)*(twin ? -1.f : 1.f);
    const float extent=columns ? p.height : p.width;
    float depth=8.f+step*std::min(24.f,extent*.045f);
    if (columns) depth=std::min(depth,(sign>0.f ? p.readPoint(beat).y : extent-p.readPoint(beat).y)-3.f);
    // Signals climb a four-step delay line in opposite directions. Each digit
    // speeds up as the corresponding digit on the other bank slows down.
    const float scale=speedScale(p);
    const float pace=std::clamp(extent*.66f,220.f,780.f)*scale;
    const float gain=(twin ? 3-step : step)*.17f;
    const float start=sign>0.f ? depth : extent-depth;
    const float acceleration=sign*pace*gain*scale;
    return {columns ? Vec2{lane,start} : Vec2{start,lane},
            columns ? Vec2{0.f,sign*pace} : Vec2{sign*pace,0.f},
            columns ? Vec2{0.f,acceleration} : Vec2{acceleration,0.f},
            .80f/scale,twin ? BulletKind::Diamond : BulletKind::Needle};
}

inline BarragePath siphon(const SignaturePlan& p,int beat,int ray) {
    const int perBank=p.count(beat)/2;
    const float t=float(ray/2)/(perBank-1), sign=ray%2 ? 1.f : -1.f;
    const float channel=p.readPoint(beat).x;
    const float bank=(sign>0.f ? p.width-channel : channel)-3.f;
    float nozzle=20.f+77.f*t;
    if(p.distinctFigures && !beat) {
        // A rising jet on the outside of the throat bends past the whole walk.
        // The return stroke drives a new jet straight down the former throat.
        nozzle+=std::max(0.f,sign*(p.readPoint(1).x-channel));
    } else if(p.distinctFigures && beat && ray/2==0) {
        nozzle=std::max(18.f,std::abs(p.readPoint(0).x-channel));
    }
    const float lip=std::min(bank,nozzle);
    const float suction=std::min(bank-lip,42.f+101.f*t);
    const float time=(.58f+.39f*t)/speedScale(p);
    const float origin=channel+sign*(lip+suction);
    const float up=beat ? 1.f : -1.f;
    // Outside streams bend into the throat, then travel vertically through
    // the whole field; the second pump reverses the direction of the flow.
    return {{origin,beat ? 4.f : p.height-4.f},
            {-2.f*sign*suction/time,up*(235.f+110.f*t)*speedScale(p)},
            {2.f*sign*suction/(time*time),0.f},time,t>.72f ? BulletKind::Orb : BulletKind::Diamond};
}

inline BarragePath breakwater(const SignaturePlan& p,int beat,int ray) {
    const bool columns=p.overheadChannel();
    const Staff staff(p,beat,columns);
    const int row=ray/2, spray=ray%2;
    const Vec2 mark=p.readPoint(beat);
    const float bank=columns ? mark.y : mark.x;
    const float breadth=columns ? p.width : p.height, run=columns ? p.height : p.width;
    const float y=staff.at(row), channel=columns ? mark.x : mark.y;
    const float outward=y<channel ? -1.f : 1.f;
    const float sign=(beat%2 ? -p.side : p.side);
    const float terrace=((row/3+beat)%3)*std::min(32.f,p.width*.06f);
    const float edge=7.f+terrace+9.f*spray;
    const float drop=std::min(spray ? 18.f : 7.f,outward>0.f ? breadth-y : y);
    if (p.revisedSteps) {
        // By release the stepped crest is already inside the basin. At the
        // pilot's column it flattens onto its ledge, then sweeps out to sea.
        // A focused ship can start toward the next notch as this one breaks.
        const float scale=speedScale(p);
        const float pace=std::clamp(run*(spray ? .90f : .73f),288.f,960.f)*scale;
        const float lead=(.067f+.024f*((row/3+beat)%3)+.011f*spray)/std::sqrt(scale);
        const float x=inset(bank-sign*pace*lead,run,2.f);
        const float settle=std::max(.012f,std::abs(bank-x)/pace);
        const float froth=std::min(drop,96.f*settle);
        const float surge=-outward*2.f*froth/settle, acceleration=-surge/settle;
        return {columns ? Vec2{y+outward*froth,x} : Vec2{x,y+outward*froth},
                columns ? Vec2{surge,sign*pace} : Vec2{sign*pace,surge},
                columns ? Vec2{acceleration,0.f} : Vec2{0.f,acceleration},
                settle,spray ? BulletKind::Needle : BulletKind::Orb};
    }
    const float time=(.48f+.10f*(row%3))/speedScale(p);
    // Each step spills down onto its ledge and continues across it. Neither
    // the lip nor the falling spray enters the marked notch.
    return {{sign>0.f ? edge : p.width-edge,y+outward*drop},
            {sign*std::clamp(p.width*(spray ? .88f : .71f),275.f,1020.f)*speedScale(p),-outward*2.f*drop/time},
            {0.f,outward*2.f*drop/(time*time)},time,spray ? BulletKind::Needle : BulletKind::Orb};
}

inline BarragePath quire(const SignaturePlan& p,int beat,int ray) {
    const bool turned=p.distinctFigures && beat==1;
    const auto opening=p.readPoint(beat);
    const float spine=turned ? opening.y : opening.x, side=ray%2 ? 1.f : -1.f;
    const int perLeaf=p.count(beat)/2;
    const float t=float(ray/2)/(perLeaf-1);
    const float across=turned ? p.height : p.width, along=turned ? p.width : p.height;
    const auto former=turned ? p.readPoint(0) : p.focus;
    const float previous=turned ? former.y : former.x, receiver=turned ? former.x : former.y;
    const float inward=receiver>=along*.5f ? 1.f : -1.f;
    const float bank=(side>0.f ? across-spine : spine)-3.f;
    // The inked edge of the first leaf folds onto the receiver's former
    // position. It shares the timing of the fold at every player altitude.
    const bool inked=ray/2==0;
    const float crease=std::min(bank,inked ? std::abs(previous-spine) : 19.f+57.f*t);
    const float paper=std::min(bank-crease,46.f+165.f*t);
    const float fold=(.65f+.57f*t)/speedScale(p);
    const float start=inward>0.f ? 8.f+31.f*t : along-8.f-31.f*t;
    const float descent=inked ? (receiver-start)/fold : inward*(248.f+72.f*t+48.f*beat)*speedScale(p);
    const auto axes=[turned](float a,float b){return turned ? Vec2{b,a} : Vec2{a,b};};
    // Two curved leaves turn inside out. The bend ends after the fold, when
    // the leaves are already peeling away from the central spine.
    return {axes(spine+side*(crease+paper),start),axes(-2.f*side*paper/fold,descent),
            axes(2.f*side*paper/(fold*fold),0.f),fold*1.38f,inked || beat ? BulletKind::Diamond : BulletKind::Needle};
}

inline BarragePath pendulum(const SignaturePlan& p,int beat,int ray) {
    const float channel=p.readPoint(beat).x;
    const int bank=ray%2 ? 1 : -1, perArm=p.count(beat)/2;
    const float t=float(ray/2)/(perArm-1);
    const float forward=p.focus.y>=p.height*.5f ? 1.f : -1.f;
    const float radius=36.f+65.f*t;
    const float theta=-1.36f-.60f*t-.12f*(beat%2);
    const float omega=-(2.0f+.51f*t)*speedScale(p);
    const float arc=(-3.42f-.18f*t-theta)/omega;
    const Vec2 hub{channel+bank*(22.f+radius+13.f*t),p.focus.y-forward*(98.f+48.f*t)};
    const Vec2 offset{bank*radius*std::cos(theta),forward*radius*std::sin(theta)};
    const float turn=bank*forward*omega;
    return {{hub.x+offset.x,hub.y+offset.y},{-turn*offset.y,turn*offset.x},{},arc,
            (ray/2)%3 ? BulletKind::Orb : BulletKind::Diamond,turn};
}

inline float distanceToEdge(const SignaturePlan& p, Vec2 at, Vec2 direction) {
    const float dx=direction.x==0.f ? 1.e6f : ((direction.x>0.f ? p.width : 0.f)-at.x)/direction.x;
    const float dy=direction.y==0.f ? 1.e6f : ((direction.y>0.f ? p.height : 0.f)-at.y)/direction.y;
    return std::min(dx,dy);
}

inline BarragePath oculusLeaf(const SignaturePlan& p,int beat,int leaf,float t) {
    const auto quiet=p.readPoint(beat);
    const float axis=std::atan2(quiet.y-p.focus.y,quiet.x-p.focus.x);
    // Opposing shutters pass through the old position. Remove both directions
    // of the exit diameter, including the returning rays on the far side.
    const float wing=(leaf%2 ? .78f : .04f);
    const float gap=.28f*difficultyTuning(p.difficulty).gateWidth;
    const float theta=axis+(leaf/2)*pi+gap+(pi-2.f*gap)*(wing+t*(leaf%2 ? .22f : .70f));
    const auto dir=radial(theta);
    const float radius=std::min(std::max(0.f,distanceToEdge(p,p.focus,dir)-2.f),
                                91.f+26.f*beat+44.f*std::sin(pi*t));
    const float time=(.70f+.09f*std::cos(pi*t))/speedScale(p);
    const float v=(115.f+radius)/time;
    return {{p.focus.x+radius*dir.x,p.focus.y+radius*dir.y},{-dir.x*v,-dir.y*v},{},0.f,
            beat ? BulletKind::Diamond : BulletKind::Orb};
}

// Two lamps shine past the same brass shutter. The safe wedge is the
// perspective projection of its actual edges onto the pilot's altitude.
struct OculusShutter {
    Vec2 lamp, plate;
    float halfWidth, arrival;
    static constexpr float plateDepth=.64f;
};

inline OculusShutter oculusShutter(const SignaturePlan& p,int beat) {
    const auto mark=p.readPoint(beat);
    const float center=(p.readPoint(0).x+p.readPoint(1).x)*.5f;
    const float depth=mark.y>=p.height*.5f ? 145.f : -145.f;
    constexpr float u=OculusShutter::plateDepth;
    const Vec2 lamp{(center-u*mark.x)/(1.f-u),mark.y-depth};
    return {lamp,{center,mark.y-depth*(1.f-u)},10.5f*difficultyTuning(p.difficulty).gateWidth,
            .31f/speedScale(p)};
}

inline BarragePath oculus(const SignaturePlan& p,int beat,int ray) {
    if(p.distinctFigures) {
        const auto shutter=oculusShutter(p,beat);
        const auto mark=p.readPoint(beat);
        const int rays=p.count(beat);
        const float spread=std::min(196.f,p.width*.46f);
        // Two sighting rays hit the current and former bearings exactly;
        // the remaining fan exposes both sides of the physical occluder.
        const Vec2 old=beat ? p.readPoint(0) : p.focus;
        const float previousBearing=shutter.lamp.x+(old.x-shutter.lamp.x)*
                                    ((mark.y-shutter.lamp.y)/(old.y-shutter.lamp.y));
        const float target=ray==0 ? previousBearing : ray==1 ? mark.x :
            mark.x+spread*(2.f*(ray-2)/(rays-3)-1.f);
        const float plateX=std::lerp(shutter.lamp.x,target,OculusShutter::plateDepth);
        const bool blocked=std::abs(plateX-shutter.plate.x)<=shutter.halfWidth;
        return {.origin=shutter.lamp,
                .velocity={(target-shutter.lamp.x)/shutter.arrival,(mark.y-shutter.lamp.y)/shutter.arrival},
                .curveTime=blocked ? shutter.arrival*OculusShutter::plateDepth : 0.f,
                .kind=blocked ? BulletKind::Diamond : BulletKind::Needle,.extinguishAtBend=blocked};
    }
    const int group=p.count(beat)/4;
    return oculusLeaf(p,beat,ray/group,float(ray%group)/(group-1));
}

inline Vec2 nibDirection(const SignaturePlan& p,int beat) {
    const float across=readingSide(p);
    const float down=p.focus.y>p.height*.5f ? 1.f : -1.f;
    if (beat==0) return {across,0.f};
    if (beat==1) return {0.f,down};
    return {across*.70710678f,down*.70710678f};
}

inline Vec2 nibOrigin(const SignaturePlan& p,int beat) {
    const auto dir=nibDirection(p,beat);
    const float back=std::max(0.f,distanceToEdge(p,p.focus,{-dir.x,-dir.y})-4.f);
    return {p.focus.x-dir.x*back,p.focus.y-dir.y*back};
}

inline BarragePath rubric(const SignaturePlan& p,int beat,int ray) {
    const auto start=nibOrigin(p,beat), dir=nibDirection(p,beat);
    const int nibs=p.count(beat)/5, band=ray/nibs;
    const float t=2.f*(ray%nibs)/(nibs-1)-1.f;
    const float thick=t*(14.f-1.9f*band);
    const float leader=band*7.f+10.f*t*t;
    const float pace=std::clamp(p.width*.62f,308.f,760.f)*(1.f-.085f*band)*speedScale(p);
    return {{start.x+dir.x*leader-dir.y*thick,start.y+dir.y*leader+dir.x*thick},
            {dir.x*pace,dir.y*pace},{},0.f,band==0 ? BulletKind::Diamond : band==4 ? BulletKind::Orb : BulletKind::Needle};
}

inline BarragePath coda(const SignaturePlan& p,int beat,int ray) {
    const auto quiet=p.readPoint(beat);
    if (beat==3) {
        const int perPetal=p.count(beat)/4;
        const float t=float(ray%perPetal)/(perPetal-1);
        const bool initialNib=p.revisedSteps && ray%perPetal==0;
        const float angle=ray/perPetal*(pi*.5f)+(initialNib ? 0.f : p.side*(t-.5f)*1.18f);
        const auto dir=radial(angle);
        // The leading nib of the last flourish stamps the vacated corner
        // on the beat. The remaining nibs orbit a clear central pocket.
        const float radius=initialNib ? std::max(22.f,std::abs(quiet.x-p.readPoint(2).x)) : 24.f+32.f*t;
        const float omega=p.side*(2.8f+.8f*t)*speedScale(p);
        // Four curls finish the signature around an empty centre. Each nib
        // leaves tangentially and can never sweep back through that centre.
        return {{quiet.x+dir.x*radius,quiet.y+dir.y*radius},{-omega*radius*dir.y,omega*radius*dir.x},
                {},(.90f+.20f*t)/speedScale(p),BulletKind::Diamond,omega};
    }
    const bool vertical=beat==1;
    const Staff staff(p,beat,vertical);
    const int rank=ray/2, colour=ray%2;
    const float line=staff.at(rank);
    const float extent=vertical ? p.height : p.width;
    const float direction=beat==2 ? -1.f : 1.f;
    if (p.revisedSteps) {
        // Place the ink within a sheet's reach of the entire route. Time its
        // passage so the previous staff clears the next turn even on a wide
        // field. Only the orthogonal move is required while this staff passes.
        const auto first=p.readPoint(0), corner=p.readPoint(2);
        const float lower=vertical ? std::min(first.y,corner.y) : std::min(first.x,corner.x);
        const float upper=vertical ? std::max(first.y,corner.y) : std::max(first.x,corner.x);
        const float wave=12.f*std::sin(rank*.42f)+8.f*colour;
        const float origin=inset(direction>0.f ? lower-174.f+wave : upper+174.f-wave,extent,3.f);
        const float crossing=direction>0.f ? upper-origin : origin-lower;
        const float duration=(.57f-.07f*colour)*difficultyTuning(p.difficulty).warningTime;
        const float pace=direction*std::max(222.f,(crossing+16.f)/duration);
        return {vertical ? Vec2{line,origin} : Vec2{origin,line},vertical ? Vec2{0.f,pace} : Vec2{pace,0.f},
                {},0.f,colour ? BulletKind::Needle : BulletKind::Orb};
    }
    const float depth=8.f+std::min(extent*.13f,82.f)*std::abs(std::sin(rank*.31f)) + 10.f*colour;
    const float origin=direction>0.f ? depth : extent-depth;
    const float pace=direction*std::clamp(extent*(.75f+colour*.19f),264.f,920.f)*speedScale(p);
    return {vertical ? Vec2{line,origin} : Vec2{origin,line},vertical ? Vec2{0.f,pace} : Vec2{pace,0.f},
            {},0.f,colour ? BulletKind::Needle : BulletKind::Orb};
}
} // namespace neon::scoreGeometry
