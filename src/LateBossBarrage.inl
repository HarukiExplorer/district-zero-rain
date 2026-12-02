// Geometry for the late guardians' alternate attacks. Included after SignaturePlan.
namespace neon {
namespace scoreGeometry {

inline constexpr float pi = 3.14159265f;
inline constexpr float tau = 2.f*pi;

inline float inset(float value, float extent, float margin) {
    margin = std::min(extent*.48f,margin);
    return std::clamp(value,margin,extent-margin);
}

inline float readingSide(const SignaturePlan& p) {
    if (p.focus.x < p.width*.29f) return 1.f;
    if (p.focus.x > p.width*.71f) return -1.f;
    return static_cast<float>(p.side);
}

// The two marks on one outer wing keep a pilot above the nose from having
// to cut diagonally back through the boss for the next signal.
inline Vec2 outerWingMark(const SignaturePlan& p,bool outer) {
    const float towardEdge=p.focus.x>p.width*.5f ? 1.f : p.focus.x<p.width*.5f ? -1.f : -float(p.side);
    const float step=std::min(62.f,p.width*.22f);
    const float last=inset(p.focus.x+towardEdge*2.f*step,p.width,11.f);
    const float altitude=p.focus.y<98.f ? std::min(p.focus.y,44.f) : std::max(p.focus.y,152.f);
    return {outer ? last : last-towardEdge*step,altitude};
}

inline Vec2 radial(float theta) { return {std::cos(theta),std::sin(theta)}; }
inline float distanceToEdge(const SignaturePlan& p,Vec2 at,Vec2 direction);

// One tooth from each bank lands at each marked X. Both banks leave exactly the
// same physical opening at the receiver altitude, even on an ultrawide display.
struct Comb {
    float width, node, gap, pitch;
    int left, right;
    explicit Comb(const SignaturePlan& p, int beat) :
        width(p.width), node(p.readPoint(beat).x), gap(34.f*difficultyTuning(p.difficulty).gateWidth),
        pitch(std::max(width/38.f,23.f/difficultyTuning(p.difficulty).rayCount)),
        left(std::max(0,1+int(std::floor((node-gap)/pitch)))),
        right(std::max(0,1+int(std::floor((width-node-gap)/pitch)))) {}

    int teeth() const { return left + right; }
    float impact(int tooth) const {
        return tooth < left ? node-gap-tooth*pitch : node+gap+(tooth-left)*pitch;
    }
};

inline BarragePath interference(const SignaturePlan& p, int beat, int ray) {
    const Comb comb(p,beat);
    const int teeth = std::max(1,comb.teeth()), tooth = ray%teeth;
    const float endX = comb.impact(tooth);
    const float bank = ray < teeth ? -1.f : 1.f;
    const float direction = p.focus.y >= p.height*.5f ? 1.f : -1.f;
    const float edge = direction > 0.f ? 0.f : p.height;
    const float depth = 11.f + (bank > 0.f ? 13.f : 0.f) + (tooth%4)*4.f;
    const float y = edge + direction*depth;
    const float x = std::clamp(endX - bank*std::min(p.width*.28f,124.f),3.f,std::max(3.f,p.width-3.f));
    const float speed = (264.f + beat*21.f)*difficultyTuning(p.difficulty).bulletSpeed;
    const float time = std::max(.45f,std::abs(p.focus.y-y)/speed);
    return {{x,y},{(endX-x)/time,direction*speed},{},0.f,
            bank < 0.f ? BulletKind::Needle : BulletKind::Diamond};
}

inline BarragePath backscatter(const SignaturePlan& p, int beat, int ray) {
    const Vec2 scanner = p.anchor(beat);
    const float facing = std::atan2(p.focus.y-scanner.y,p.focus.x-scanner.x);
    const int lanes = p.count(beat)/2;
    const float unit = 2.f*(ray%lanes)/(lanes-1) - 1.f;
    const float theta = facing + unit*(beat ? .39f : .31f);
    const Vec2 axis = radial(theta);
    const int shell = ray/lanes;
    const float radius = 188.f + 21.f*beat + 12.f*shell - 14.f*unit*unit;
    const float peak = (.81f+.13f*shell)/difficultyTuning(p.difficulty).bulletSpeed;
    const float v = 2.f*radius/peak, a = -v/peak;
    return {scanner,{axis.x*v,axis.y*v},{axis.x*a,axis.y*a},1.6f*peak,
            shell ? BulletKind::Diamond : BulletKind::Orb};
}

inline BarragePath spillway(const SignaturePlan& p, int beat, int ray) {
    const int perNozzle = 11 + 2*int(p.difficulty);
    const float spread = float(ray%perNozzle)/(perNozzle-1);
    const int side = (beat == 1 || (beat == 2 && ray >= perNozzle)) ? -p.side : p.side;
    const float lane = p.readPoint(beat).x;
    const float offset = side*std::min(48.f,p.width*.14f);
    const float x = inset(lane+offset,p.width,5.f);
    const float gravity = (815.f + 105.f*spread) * std::pow(difficultyTuning(p.difficulty).bulletSpeed,2.f);
    const float rise = p.height*(.44f+.39f*spread);
    const float launch = std::sqrt(2.f*gravity*rise);
    // The middle jet on the pilot's bank falls through the original position.
    // Every jet stays on its own side of the dry channel throughout the arc.
    const float drop = std::max(0.f,p.height-5.f-p.focus.y);
    const float fallTime = (launch+std::sqrt(std::max(0.f,launch*launch-2.f*gravity*drop)))/gravity;
    const float aim = (p.focus.x-x)*side;
    const float speed = difficultyTuning(p.difficulty).bulletSpeed;
    const float driftAtCenter = aim >= 0.f ? aim/fallTime : 57.f*speed;
    const float drift = side*(spread <= .5f ? driftAtCenter*(.35f+1.3f*spread) :
                              driftAtCenter+(spread-.5f)*195.f*speed);
    return {{x,p.height-5.f},{drift,-launch},{0.f,gravity},2.f*launch/gravity,
            spread > .58f ? BulletKind::Orb : BulletKind::Diamond};
}

inline BarragePath maelstrom(const SignaturePlan& p, int beat, int ray) {
    const int perArm=5+int(p.difficulty);
    if(ray>=5*perArm) {
        // Two opposing gauge jets close across the upstream waiting spot once
        // the current has carried the pilot. Their line is perpendicular to it.
        const int index=ray-5*perArm;
        const auto wait=p.readPoint(0), push=p.pumpOffset();
        const float length=std::max(1.f,std::hypot(push.x,push.y));
        const Vec2 normal{push.x/length,push.y/length};
        const float sign=index%2 ? 1.f : -1.f;
        const Vec2 axis{-normal.y*sign,normal.x*sign};
        const float band=((index/2)%3-1)*5.f;
        const Vec2 aim{inset(wait.x+band*normal.x,p.width,3.f),inset(wait.y+band*normal.y,p.height,3.f)};
        const float room=distanceToEdge(p,aim,{-axis.x,-axis.y});
        const float run=std::min(std::max(1.f,room-2.f),99.f+17.f*(index/6));
        const float travel=.25f+.045f*(index/6);
        return {{aim.x-axis.x*run,aim.y-axis.y*run},{axis.x*run/travel,axis.y*run/travel},{},0.f,
                index%2 ? BulletKind::Diamond : BulletKind::Needle,0.f,.29f};
    }
    const int arm = ray/perArm;
    const float along = float(ray%perArm)/(perArm-1);
    const float radius = 35.f+along*80.f;
    const Vec2 hub = p.anchor(beat), target = p.readPoint(beat);
    const float dx = target.x-hub.x, dy = target.y-hub.y;
    const float spin = float(p.side)*(beat == 1 ? -1.f : 1.f);
    const float speed = difficultyTuning(p.difficulty).bulletSpeed;
    const float rotation=2.f+.52f*(1.f-along);
    // The inner spoke has less distance to cover while it turns. Give it
    // the same minimum release speed as the spray at the outside, so the
    // next mark need not wait for a slow inner drop to cross the whole field.
    const float spinSpeed=p.legacyRecording ? rotation : std::max(rotation,169.f/radius);
    const float omega=spin*spinSpeed*speed;
    const float turn=(.93f+.17f*along)*rotation/(spinSpeed*speed);
    // Tangents start away from the axle. Correct for their radius when placing
    // the absent spoke, so all five arms release to the sides of the same exit.
    const float aim = std::atan2(dy,dx) + spin*std::asin(std::min(.97f,radius/std::max(1.f,std::hypot(dx,dy))));
    constexpr float spokes[]{-.87f,-1.80f,pi,1.80f,.87f};
    float tangent = aim + spokes[arm] + spin*(along-.5f)*.46f;
    if (arm == 0) {
        // One arm releases through the old position. Following the absent
        // spoke is a real sidestep even near the bottom of a wide playfield.
        const float sx = p.focus.x-hub.x, sy = p.focus.y-hub.y;
        tangent = std::atan2(sy,sx) + spin*std::asin(std::min(.97f,radius/std::max(1.f,std::hypot(sx,sy)))) +
                  spin*(along-.5f)*.035f;
    }
    if(p.distinctFigures) {
        // An older whirl can still be crossing the cockpit as the pump moves it.
        // Keep the exit tangent outside the entire drift, including both endpoints.
        const auto wait=p.readPoint(0), push=p.pumpOffset();
        const Vec2 middle{wait.x+.5f*push.x-hub.x,wait.y+.5f*push.y-hub.y};
        const float distance=std::hypot(middle.x,middle.y), bearing=std::atan2(middle.y,middle.x);
        const float clearance=.5f*std::hypot(push.x,push.y)+15.f;
        const float sideDistance=distance*std::sin(bearing-tangent)+spin*radius;
        if(std::cos(bearing-tangent)>0.f && std::abs(sideDistance)<clearance) {
            const float clearSide=std::copysign(clearance+2.f*along,sideDistance);
            tangent=bearing-std::asin(std::clamp((clearSide-spin*radius)/distance,-1.f,1.f));
        }
    }
    const Vec2 offset = radial(tangent - spin*pi*.5f - omega*turn);
    return {{hub.x+radius*offset.x,hub.y+radius*offset.y},
            {-offset.y*omega*radius,offset.x*omega*radius},{},turn,
            arm%2 ? BulletKind::Diamond : BulletKind::Orb,omega};
}

inline BarragePath roseWindow(const SignaturePlan& p, int beat, float ray) {
    const Vec2 hub = p.anchor(beat), target = p.readPoint(beat);
    const float aim = std::atan2(target.y-hub.y,target.x-hub.x);
    const float gap = std::atan2(34.f*difficultyTuning(p.difficulty).gateWidth,
                                 std::max(1.f,std::hypot(target.x-hub.x,target.y-hub.y)));
    const float turn = gap + (tau-2.f*gap)*ray/(p.count(beat)-1);
    const int petals = p.scoreLevel()+3;
    const float lobes = .5f + .5f*std::cos(petals*turn + (beat ? pi : 0.f));
    const Vec2 axis = radial(aim+turn);
    // Speed, not heading jitter, traces the scalloped silhouette: the second
    // rosette opens between the tips of the first without filling its notch.
    const float speed = (139.f + 152.f*lobes*lobes)*difficultyTuning(p.difficulty).bulletSpeed;
    return {{hub.x+15.f*axis.x,hub.y+15.f*axis.y},{axis.x*speed,axis.y*speed},{},0.f,
            lobes>.61f ? BulletKind::Diamond : BulletKind::Orb};
}

// Pilots above the guardian read across the top margin. Two separate writing
// lines fit above its whole patrol, including the ship's collision radius.
inline float cathedralTopLine(const SignaturePlan& p,bool returnStroke) {
    constexpr float outer=14.f, inner=47.f;
    const bool enterInner=p.focus.y<(outer+inner)*.5f;
    return enterInner!=returnStroke ? inner : outer;
}

inline BarragePath palimpsest(const SignaturePlan& p, int beat, int ray) {
    const bool vertical = beat == 2;
    const int rows = p.count(beat)/3;
    const int row = ray/3, nib = ray%3;
    const Vec2 target = p.readPoint(beat);
    const float limit = vertical ? p.width : p.height;
    const float crease = vertical ? target.x : target.y;
    const float halfGap=p.revisedSteps && !vertical && p.focus.y<98.f ? 13.f : 40.f;
    const float gap = std::min(limit*.17f,halfGap*difficultyTuning(p.difficulty).gateWidth);
    const float lowerEdge = crease-gap, upperEdge = crease+gap;
    const float printable = std::max(0.f,lowerEdge) + std::max(0.f,limit-upperEdge);
    const float paper = (row+.5f)/rows*printable;
    float line = paper <= lowerEdge ? paper : paper + 2.f*gap;
    float sign = (row+beat)%2 ? -1.f : 1.f;
    const float length = vertical ? p.height : p.width;
    // Stagger the stamps across the actual paper so two consecutive rows can
    // travel in opposite directions. Three nibs make a short legible stroke.
    const float margin = (.12f+.085f*((row+beat)%4))*length;
    float start = sign>0.f ? margin : length-margin;
    if (p.revisedSteps && row==0) {
        // The leading type overprints the pilot's previous margin. The rest
        // of the press can be read around it; this nib makes the turn matter.
        line=vertical ? p.focus.x : p.focus.y;
        const float oldMark=vertical ? p.readPoint(0).y : p.focus.x;
        sign=oldMark<length*.5f ? -1.f : 1.f;
        start=inset(oldMark-sign*144.f,length,5.f);
    }
    const float place = inset(start + 6.f*nib*sign,length,5.f);
    const float speed = sign * (248.f+42.f*nib+14.f*beat)*difficultyTuning(p.difficulty).bulletSpeed;
    return {vertical ? Vec2{line,place} : Vec2{place,line},
            vertical ? Vec2{0.f,speed} : Vec2{speed,0.f},{},0.f,
            nib==1 ? BulletKind::Diamond : BulletKind::Needle,0.f,.52f+.04f*(row%2)};
}
} // namespace scoreGeometry
} // namespace neon

#include "GuardianFinalBarrage.inl"
#include "GuardianDuets.inl"
#include "SealWorkshop.inl"
#include "RailActions.inl"
#include "DistrictSignalBarrage.inl"
#include "EncoreScore.inl"
#include "ObservatoryBarrage.inl"
#include "SignalWaterBarrage.inl"

namespace neon {

inline int SignaturePlan::authoredBeats() const {
    if(isObservatoryArt(kind)) return observatory::chart(*this).length;
    if(isEncore(kind)) return encoreScore(kind).beats(*this);
    switch (kind) {
    case BossSignature::None: return 0;
    case BossSignature::WingDive: return phase == 1 ? 1 : 2;
    case BossSignature::RelayEcho:
    case BossSignature::Spillway:
    case BossSignature::Maelstrom:
    case BossSignature::Doppler:
    case BossSignature::PhaseKey:
    case BossSignature::Breakwater:
    case BossSignature::Pendulum:
    case BossSignature::RouteSwitch:
    case BossSignature::RavenSlip:
    case BossSignature::Rubric: return 3;
    case BossSignature::Coda: return 4;
    case BossSignature::Seal: return scoreLevel() + 1 + int(reprise);
    case BossSignature::Palimpsest: return phase >= 3 ? 3 : 2;
    default: return 2;
    }
}

inline float SignaturePlan::scoreDelay(int beat) const {
    if(sealWorkshop::used(*this)) return beat*1.16f*difficultyTuning(difficulty).warningTime;
    if(signalWater::active(*this)) return beat*1.22f;
    if(railAction()) return beat*(kind==BossSignature::Slackline ? .88f : .96f);
    if(isObservatoryArt(kind)) return beat*observatory::chart(*this).period;
    if(isEncore(kind)) return encoreScore(kind).delay(*this,beat);
    if(revisedSteps && (kind==BossSignature::RouteSwitch || kind==BossSignature::RavenSlip)) {
        const float interval=kind==BossSignature::RouteSwitch ? .89f : .96f;
        return beat*interval*difficultyTuning(difficulty).warningTime;
    }
    if (kind>=BossSignature::GateLatch) return districtSignal::spacing(kind)*beat;
    switch (kind) {
    case BossSignature::Interference: return beat * .68f;
    case BossSignature::Backscatter: return beat * .85f;
    case BossSignature::Spillway: return beat * .63f;
    case BossSignature::Maelstrom: return beat*(distinctFigures ? .88f : .60f);
    case BossSignature::RoseWindow: return beat * .55f;
    case BossSignature::Palimpsest: return beat * .74f;
    case BossSignature::Doppler:
        if (revisedSteps) return (beat == 0 ? 0.f : beat == 1 ? .97f : 1.87f)*difficultyTuning(difficulty).warningTime;
        return beat == 0 ? 0.f : beat == 1 ? .74f : 1.23f;
    case BossSignature::PhaseKey: return beat * .69f;
    case BossSignature::Siphon: return beat * .91f;
    case BossSignature::Breakwater: return beat * (revisedSteps ? .92f*difficultyTuning(difficulty).warningTime : .76f);
    case BossSignature::Quire: return beat * .80f;
    case BossSignature::Pendulum: return beat * .84f;
    case BossSignature::Oculus: return beat * (distinctFigures ? 1.20f : .67f);
    case BossSignature::Rubric: return beat * .57f;
    case BossSignature::Coda:
        if (revisedSteps) {
            constexpr float strokes[]{0.f,.90f,1.91f,2.82f};
            return strokes[std::clamp(beat,0,3)]*difficultyTuning(difficulty).warningTime;
        }
        return beat < 3 ? beat * .67f : 2.25f;
    case BossSignature::ScissorDive: return beat*.84f;
    case BossSignature::ValveWake: return beat*.71f;
    default: return 0.f;
    }
}

inline Vec2 SignaturePlan::pumpOffset() const {
    // Beside the patrol, flow along the upper siding instead of into the hull.
    const auto wait=readPoint(0);
    if(wait.y<98.f) {
        const float sign=wait.x<width*.5f ? 1.f : -1.f;
        return {sign*std::min(53.f,width*.22f),0.f};
    }
    return {0.f,wait.y<height*.5f ? 53.f : -53.f};
}

inline Vec2 SignaturePlan::readPoint(int beat) const {
    if(signalWater::active(*this)) return signalWater::mark(*this,beat);
    if(railAction()) return railMark(beat);
    if(isObservatoryArt(kind)) return observatory::mark(*this,beat);
    if(isEncore(kind)) return encoreScore(kind).mark(*this,beat);
    if (kind>=BossSignature::GateLatch) return districtSignal::refuge(*this,beat);
    using namespace scoreGeometry;
    const float dir = readingSide(*this);
    const float vertical = focus.y > height*.5f ? -1.f : 1.f;
    switch (kind) {
    case BossSignature::Interference: return {inset(focus.x+dir*(42.f+beat*29.f),width,18.f),focus.y};
    case BossSignature::Backscatter: return {inset(focus.x+dir*107.f,width,11.f),focus.y};
    case BossSignature::Spillway: return {inset(focus.x+dir*62.f,width,std::min(98.f,width*.24f)),focus.y};
    case BossSignature::Maelstrom: {
        const Vec2 wait{inset(focus.x+dir*53.f,width,11.f),focus.y};
        if(!distinctFigures || !beat) return wait;
        const auto flow=pumpOffset();
        return {wait.x+flow.x,wait.y+flow.y};
    }
    case BossSignature::RoseWindow: return {inset(focus.x+dir*69.f,width,14.f),focus.y};
    case BossSignature::Palimpsest:
        // Slide along the open line while the second horizontal row is still
        // printing, ready for the vertical stroke that closes the old column.
        return {inset(focus.x+(beat==2 || (revisedSteps && beat==1) ? dir*53.f : 0.f),width,11.f),
                revisedSteps && focus.y<98.f ? cathedralTopLine(*this,false) : inset(focus.y+vertical*49.f,height,42.f)};
    case BossSignature::Doppler: {
        if (!revisedSteps) return {inset(focus.x+dir*64.f,width,11.f),focus.y};
        if (focus.y<166.f) return outerWingMark(*this,beat>=2);
        const float inward=focus.x<width*.5f ? 1.f : focus.x>width*.5f ? -1.f : dir;
        const float step=std::min(62.f,width*.22f);
        return {inset(focus.x+inward*step*(beat>=2 ? 2.f : 1.f),width,11.f),focus.y};
    }
    case BossSignature::PhaseKey:
        if (overheadChannel()) return outerWingMark(*this,false);
        return {focus.x,inset(focus.y+vertical*(46.f+8.f*beat),height,11.f)};
    case BossSignature::Siphon:
        return {inset(focus.x+dir*(distinctFigures && beat ? 104.f : 60.f),width,11.f),focus.y};
    case BossSignature::Breakwater: {
        if (overheadChannel()) return outerWingMark(*this,beat==1);
        const float level=revisedSteps ? (beat==1 ? 119.f : 56.f) : 64.f-7.f*beat;
        return {focus.x,inset(focus.y+vertical*level,height,11.f)};
    }
    case BossSignature::Quire:
        return {inset(focus.x+dir*64.f,width,11.f),distinctFigures && beat ?
                (focus.y<98.f ? cathedralTopLine(*this,false) : inset(focus.y+vertical*54.f,height,14.f)) : focus.y};
    case BossSignature::Pendulum: return {inset(focus.x+dir*67.f,width,11.f),focus.y};
    case BossSignature::Oculus: {
        if(!distinctFigures) return {inset(focus.x+dir*61.f,width,11.f),inset(focus.y+vertical*26.f,height,11.f)};
        const float inward=focus.x<width*.5f ? 1.f : focus.x>width*.5f ? -1.f : dir;
        const float step=std::min(43.f,(width*.5f-11.f)*.46f);
        if(focus.y>43.f && focus.y<155.f) {
            // A pilot beside the cockpit must clear its flight deck before
            // crossing. The second lamp keeps the whole transfer on that row.
            const float first=inset(focus.x-inward*18.f,width,25.f);
            return {first+(beat ? inward*step : 0.f),focus.y<98.f ? 32.f : 164.f};
        }
        return {inset(focus.x+inward*(beat ? 2.f : 1.f)*step,width,11.f),focus.y};
    }
    case BossSignature::Rubric: return {inset(focus.x+dir*47.f,width,11.f),inset(focus.y+vertical*47.f,height,11.f)};
    case BossSignature::Coda: {
        if (revisedSteps) {
            // Enter the margin, traverse its line, turn down the column, then
            // tuck back inside the flourish. Each turn keeps the firing lane open.
            constexpr Vec2 marks[]{{0,52},{62,52},{62,134},{22,134}};
            const auto offset=marks[std::clamp(beat,0,3)];
            const float row=focus.y<98.f ? cathedralTopLine(*this,beat>=2) : inset(focus.y+vertical*offset.y,height,14.f);
            return {inset(focus.x+dir*offset.x,width,11.f),row};
        }
        if(difficulty==Difficulty::Ultimate && crossfireEnabled && fullField && !legacyRecording) {
            // Read across the first staff, then take the margin down the page
            // (up from the lower half). Each step keeps the previous staff open.
            constexpr Vec2 steps[]{{18,42},{45,42},{45,58},{60,58}};
            const Vec2 step=steps[std::clamp(beat,0,3)];
            return {inset(focus.x+dir*step.x,width,11.f),inset(focus.y+vertical*step.y,height,11.f)};
        }
        return {inset(focus.x+dir*50.f,width,11.f),inset(focus.y+vertical*48.f,height,11.f)};
    }
    case BossSignature::ScissorDive: {
        // Leave enough room at either field edge for both legs of the cut.
        const float wing=distinctFigures ? (focus.x<width*.5f ? 1.f : -1.f) : dir;
        return {inset(focus.x+wing*(distinctFigures && beat ? 106.f : 62.f),width,distinctFigures ? 11.f : 32.f),focus.y};
    }
    case BossSignature::ValveWake: return {focus.x,inset(focus.y+vertical*59.f,height,32.f)};
    default: return focus;
    }
}

inline Vec2 SignaturePlan::refugePoint(int beat) const {
    if(kind==BossSignature::RelayEcho && distinctFigures) return echoTarget(beat);
    if(kind==BossSignature::Counterflow && mobileCounter)
        return {focus.x,std::midpoint(gateY(0),gateY(beats-1))};
    if(kind==BossSignature::Crossing && difficulty==Difficulty::Ultimate && crossfireEnabled && fullField && !legacyRecording && width>=180.f) {
        const float first=anchor(0).x, last=anchor(beats-1).x, clearance=trainHalfWidth()+11.f;
        float best=focus.x, cost=width+1.f;
        for(float edge:{first-clearance,first+clearance,last-clearance,last+clearance}) {
            if(edge<11.f || edge>width-11.f || std::min(std::abs(edge-first),std::abs(edge-last))<clearance-.01f) continue;
            const float walk=std::abs(edge-focus.x);
            if(walk<cost) {best=edge; cost=walk;}
        }
        return {best,focus.y};
    }
    if (kind != BossSignature::Interference || signalWater::active(*this)) return readPoint(beat);
    // Both carriers are still in flight when the second warning appears.
    // Their open lanes overlap here for the full passage of both combs.
    const auto first = readPoint(0), second = readPoint(1);
    return {std::midpoint(first.x,second.x),first.y};
}

inline EncounterCurtain SignaturePlan::fieldCurtain(int sector,int beat) const {
    if(!fullField || legacyRecording || kind==BossSignature::None) return {};
    // Every optical instrument supplies its own wide-angle hazard. A second
    // generic curtain over the lenses hides the missing sectors and the mirror order.
    if(isObservatoryArt(kind)) return {};
    float left=focus.x,right=focus.x;
    for(int i=0;i<beats;++i) {
        const float mark=kind==BossSignature::RelayEcho ? echoTarget(i).x : refugePoint(i).x;
        left=std::min(left,mark);
        right=std::max(right,mark);
    }
    // The crossing and the diving wing advertise an obstacle to leave,
    // whereas the receiver attacks advertise a position to enter.
    if(kind==BossSignature::Crossing || kind==BossSignature::WingDive) {left-=61.f; right+=61.f;}
    auto curtain=encounterCurtain(difficulty,sector,beat,width,left,right,true);
    if(!distinctFigures || isObservatoryArt(kind) || curtain.count()==0) return curtain;
    // Only reinforce strokes for which the outside notes describe the same movement.
    // In particular a recalled signal, a contracting stamp or a returning echo must
    // occupy the sky on its own: an unrelated wall masks its timing and shape.
    using enum BossSignature;
    switch(kind) {
    case Crossing: case GateLatch: case Perforation: case BlockToken:
        curtain.figure=OuterFigure::Signal; break;
    case WingDive: case ScissorDive: case RavenSlip: case Tightrope: case WakeShadow:
        curtain.figure=OuterFigure::Pinion; break;
    case Interference: case PhaseKey: case ForkProngs: case RelayMute:
        curtain.figure=OuterFigure::Carrier; break;
    case Counterflow: case Spillway: case Breakwater: case Bobline: case FloodLock:
        curtain.figure=OuterFigure::Surge; break;
    case Quire: case Palimpsest: case Rubric: case CarbonCopy:
        curtain.figure=OuterFigure::Leaves; break;
    default: return {};
    }
    curtain.height=height;
    curtain.rows=1;
    return curtain;
}

inline float SignaturePlan::recoveryAfterLastBeat() const {
    if(relayTrio())
        return .26f+(relayChords()-1)*relayAnswerSpacing()+.54f/difficultyTuning(difficulty).bulletSpeed;
    if(kind==BossSignature::WingDive && phase==1 && difficulty==Difficulty::Ultimate && crossfireEnabled && fullField && !legacyRecording)
        return .74f; // The returning feather must reach the old aim before the next dive turns it off.
    if (kind<BossSignature::Interference || beats<1) return .16f;
    // A new mark can send a pilot back across the previous mark. Only wait for
    // strokes that can still enter the local step, even on an ultrawide field.
    const auto quiet=refugePoint(beats-1);
    // The tower's returning scanner needs the longest sidestep. The other
    // scores return to a mark within 72 units, including diagonal strokes.
    const float step=kind==BossSignature::Interference ? 57.f : kind==BossSignature::Backscatter ? 108.f : 72.f;
    const float radius=step+10.f; // ship, largest orb, and rounding at the walls
    const float last=delay(beats-1);
    float clear=.42f;
    for (int beat=0;beat<beats;++beat) {
        const int rays=count(beat);
        for (int i=0;i<rays;++i) {
            const auto bullet=path(beat,i);
            // Coda's curls initially enclose the pilot. After the bend all
            // these scores use straight flight; solve its last disc crossing.
            const float bend=bullet.hold+bullet.curveTime;
            if(bullet.extinguishAtBend) {
                clear=std::max(clear,delay(beat)-last+bend+.06f);
                continue;
            }
            const auto origin=bullet.pointAt(bend), velocity=bullet.velocityAt(bend);
            const double x=origin.x-quiet.x, y=origin.y-quiet.y;
            const double vx=velocity.x, vy=velocity.y;
            const double speed2=vx*vx+vy*vy;
            const double dot=x*vx+y*vy;
            const double cross=x*vy-y*vx;
            const double discriminant=radius*radius*speed2-cross*cross;
            float exit=bend;
            if (discriminant>=0. && speed2>0.)
                exit+=static_cast<float>(std::max(0.,(std::sqrt(discriminant)-dot)/speed2));
            clear=std::max(clear,delay(beat)-last+exit+.06f);
        }
    }
    return clear;
}

inline Vec2 SignaturePlan::scoreAnchor(int beat) const {
    if(signalWater::active(*this)) return signalWater::anchor(*this,beat);
    if(isObservatoryArt(kind)) return observatory::path(*this,beat,0).origin;
    if(isEncore(kind)) return encoreScore(kind).anchor(*this,beat);
    if (kind>=BossSignature::GateLatch) return districtSignal::source(*this,beat);
    using namespace scoreGeometry;
    const float forward = focus.y >= height*.5f ? 1.f : -1.f;
    switch (kind) {
    case BossSignature::Interference: return {readPoint(beat).x,forward>0.f ? 9.f : height-9.f};
    case BossSignature::Backscatter:
        return {inset(focus.x-readingSide(*this)*(beat ? 11.f : -11.f),width,13.f),focus.y-forward*146.f};
    case BossSignature::Spillway:
        return {inset(readPoint(beat).x + (beat==1 ? -side : side)*std::min(48.f,width*.14f),width,5.f),height-5.f};
    case BossSignature::Maelstrom:
        return {inset(focus.x+side*(beat-1)*34.f,width,std::min(width*.37f,120.f)),forward>0.f ? height*.18f : height*.82f};
    case BossSignature::RoseWindow:
        return {inset(focus.x,width,std::min(width*.36f,137.f)),forward>0.f ? height*.19f : height*.81f};
    case BossSignature::Palimpsest:
        return beat==2 ? Vec2{readPoint(beat).x,35.f} : Vec2{beat ? width-8.f : 8.f,readPoint(beat).y};
    case BossSignature::Doppler:
        if (revisedSteps && beat==1) return {readPoint(beat).x,readPoint(beat).y-forward*58.f};
        return {focus.x,forward>0.f ? 10.f : height-10.f};
    case BossSignature::PhaseKey:
    case BossSignature::Breakwater:
        if (overheadChannel()) return {readPoint(beat).x,(beat%2 ? -side : side)>0 ? 4.f : height-4.f};
        return {(beat%2 ? -side : side)>0 ? 8.f : width-8.f,readPoint(beat).y};
    case BossSignature::Siphon: return {readPoint(beat).x,beat ? 5.f : height-5.f};
    case BossSignature::Quire:
        if(distinctFigures && beat) return {readPoint(0).x>=width*.5f ? 6.f : width-6.f,readPoint(beat).y};
        return {readPoint(beat).x,forward>0.f ? 6.f : height-6.f};
    case BossSignature::Pendulum: return {readPoint(beat).x,forward>0.f ? height*.20f : height*.80f};
    case BossSignature::Oculus: return distinctFigures ? oculusShutter(*this,beat).lamp : focus;
    case BossSignature::Rubric: return scoreGeometry::nibOrigin(*this,beat);
    case BossSignature::Coda:
        if (beat==3) return readPoint(beat);
        if (revisedSteps) {
            const auto edge=scoreGeometry::coda(*this,beat,0).origin;
            return beat==1 ? Vec2{readPoint(beat).x,edge.y} : Vec2{edge.x,readPoint(beat).y};
        }
        return beat==1 ? Vec2{readPoint(beat).x,6.f} : Vec2{beat ? width-6.f : 6.f,readPoint(beat).y};
    case BossSignature::ScissorDive: return {readPoint(beat).x,forward>0.f ? 10.f : height-10.f};
    case BossSignature::ValveWake: return {side>0 ? 6.f : width-6.f,readPoint(beat).y};
    default: return focus;
    }
}

inline int SignaturePlan::scoreCount(int beat) const {
    if(signalWater::active(*this)) return signalWater::count(*this,beat);
    if(isObservatoryArt(kind)) return observatory::count(*this);
    if(isEncore(kind)) return encoreScore(kind).count(*this,beat);
    if (kind>=BossSignature::GateLatch) return districtSignal::rayCount(*this,beat);
    const int rank = int(difficulty);
    switch (kind) {
    case BossSignature::Interference: return 2*scoreGeometry::Comb(*this,beat).teeth();
    case BossSignature::Backscatter: return 2*(12+2*rank+scoreLevel());
    case BossSignature::Spillway: return (11+2*rank)*(beat==2 ? 2 : 1);
    case BossSignature::Maelstrom: return 5*(5+rank)+(distinctFigures && beat==1 ? 12 : 0);
    case BossSignature::RoseWindow: return (scoreLevel()+3)*(9+2*rank);
    case BossSignature::Palimpsest: return 3*(13+3*rank+scoreLevel());
    case BossSignature::Doppler: return scoreGeometry::Staff(*this,beat,true).count()*2;
    case BossSignature::PhaseKey: return scoreGeometry::Staff(*this,beat,overheadChannel()).count()*2;
    case BossSignature::Siphon: return 2*(13+rank*2);
    case BossSignature::Breakwater: return scoreGeometry::Staff(*this,beat,overheadChannel()).count()*2;
    case BossSignature::Quire: return 2*(14+rank*3);
    case BossSignature::Pendulum: return 2*(12+rank*2);
    case BossSignature::Oculus: return 4*(7+rank*2);
    case BossSignature::Rubric: return 5*(5+2*rank);
    case BossSignature::Coda: return beat==3 ? 4*(8+2*rank) : scoreGeometry::Staff(*this,beat,beat==1).count()*2;
    case BossSignature::ScissorDive: return 2*(13+2*rank);
    case BossSignature::ValveWake: return 2*(15+2*rank);
    default: return 0;
    }
}

inline BarragePath SignaturePlan::scorePath(int beat,int ray) const {
    if(signalWater::active(*this)) return signalWater::path(*this,beat,ray);
    if(isObservatoryArt(kind)) return observatory::path(*this,beat,ray);
    if(isEncore(kind)) return encoreScore(kind).path(*this,beat,ray);
    if (kind>=BossSignature::GateLatch) return districtSignal::projectile(*this,beat,ray);
    using namespace scoreGeometry;
    switch (kind) {
    case BossSignature::Interference: return interference(*this,beat,ray);
    case BossSignature::Backscatter: return backscatter(*this,beat,ray);
    case BossSignature::Spillway: return spillway(*this,beat,ray);
    case BossSignature::Maelstrom: return maelstrom(*this,beat,ray);
    case BossSignature::RoseWindow: return roseWindow(*this,beat,ray);
    case BossSignature::Palimpsest: return palimpsest(*this,beat,ray);
    case BossSignature::Doppler: return doppler(*this,beat,ray);
    case BossSignature::PhaseKey: return phaseKey(*this,beat,ray);
    case BossSignature::Siphon: return siphon(*this,beat,ray);
    case BossSignature::Breakwater: return breakwater(*this,beat,ray);
    case BossSignature::Quire: return quire(*this,beat,ray);
    case BossSignature::Pendulum: return pendulum(*this,beat,ray);
    case BossSignature::Oculus: return oculus(*this,beat,ray);
    case BossSignature::Rubric: return rubric(*this,beat,ray);
    case BossSignature::Coda: return coda(*this,beat,ray);
    case BossSignature::ScissorDive: return scissorDive(*this,beat,ray);
    case BossSignature::ValveWake: return valveWake(*this,beat,ray);
    default: return {};
    }
}

} // namespace neon
