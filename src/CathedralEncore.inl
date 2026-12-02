// Each plate strikes two of the three registration marks. The pilot reads when
// the double impression will leave the centre fold open.
namespace neon::cathedralEncore {

inline float pitch(const SignaturePlan& p) {
    const float normal=std::min(42.f,p.width*.17f);
    if(p.focus.y<45.f || p.focus.y>151.f) return normal;
    // Give the first sheet the outside shoulder when the pilot is abeam of
    // the hull. A narrow page still needs two distinct, reachable panels.
    const float shoulder=std::min(p.focus.x,p.width-p.focus.x)-12.f;
    return std::min(normal,std::max(30.f,shoulder));
}

inline float firstSide(const SignaturePlan& p) {
    const float margin=pitch(p)+11.f;
    if(p.focus.x<margin) return 1.f;
    if(p.focus.x>p.width-margin) return -1.f;
    if(p.focus.y>=45.f && p.focus.y<=151.f) return p.focus.x<p.width*.5f ? -1.f : 1.f;
    return scoreGeometry::readingSide(p);
}

inline Vec2 crease(const SignaturePlan& p) {
    const float step=pitch(p);
    // At the edge, register the old ship position under the outside type.
    // Elsewhere the first type stamps that position on the crease itself.
    const bool atEdge=p.focus.x<step+11.f || p.focus.x>p.width-step-11.f;
    const float x=p.focus.x+(atEdge ? firstSide(p)*step : 0.f);
    const float y=p.focus.y<98.f ? std::min(p.focus.y,35.f) : std::max(p.focus.y,163.f);
    return {x,y};
}

inline int beats(const SignaturePlan&) { return 3; }

inline float delay(const SignaturePlan& p,int beat) {
    return beat*1.25f*difficultyTuning(p.difficulty).warningTime;
}

inline int impression(const SignaturePlan& p,int beat) {
    // Original, reflected and double impression. Archived sheets keep their order.
    constexpr int orders[4][3]{{0,1,2},{0,1,2},{0,2,1},{2,1,0}};
    return orders[std::clamp(p.routeVariant,0,3)][std::clamp(beat,0,2)];
}

inline Vec2 mark(const SignaturePlan& p,int beat) {
    auto gap=crease(p);
    const float half=pitch(p)*firstSide(p);
    const int stamp=impression(p,beat);
    if(stamp==0) gap.x+=half;
    if(stamp==1) gap.x-=half;
    return gap;
}

inline int copies(const SignaturePlan& p) {
    return 2+int(p.difficulty)/2;
}

inline int count(const SignaturePlan& p,int) { return 2*copies(p)*9; }

inline BarragePath path(const SignaturePlan& p,int beat,int ray) {
    const auto fold=crease(p);
    const int perPlate=9*copies(p);
    const int plate=ray/perPlate, copy=ray%perPlate/9, nib=ray%9;
    // A spine, cap and crossbar stay recognisable as a group of live rounds.
    constexpr Vec2 type[]{{0,-2},{0,-1},{0,0},{0,1},{0,2},{1,-2},{2,-2},{1,0},{2,0}};
    const int stamp=impression(p,beat);
    const float face=stamp==0 ? firstSide(p) : stamp==1 ? -firstSide(p) : (plate ? -1.f : 1.f);
    const float column=stamp==2 ? (plate ? 1.f : -1.f) : (plate ? -face : 0.f);
    const float scale=difficultyTuning(p.difficulty).bulletSpeed;
    const float pace=960.f*scale, feed=fold.y>p.height*.5f ? 1.f : -1.f;
    const float inkX=fold.x+column*pitch(p)+face*type[nib].x*6.f;
    const float inkY=fold.y-feed*(pace*.060f+copy*32.f)+type[nib].y*6.f;
    const float bend=.055f/scale;
    const float skew=(stamp==2 ? column : face)*6.f;
    // The head closes its last six units sideways before it crosses the
    // registration line, then the impression travels straight off the page.
    return {{inkX+skew,inkY},{-2.f*skew/bend,feed*pace},{2.f*skew/(bend*bend),0.f},
            bend,nib<5 ? BulletKind::Diamond : BulletKind::Needle};
}

inline Vec2 anchor(const SignaturePlan& p,int beat) {
    return path(p,beat,2).origin;
}

} // namespace neon::cathedralEncore
