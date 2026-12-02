// Shape a bank around its locked centre, so scaling the difficulty changes
// the sampling of the same figure and the open angles remain legible.
BarragePath PatrolSalvo::path(Vec2 hull,const VolleyRays& bank,AttackPattern pattern,bool reply,int ray) const {
    const float angle=bank.angleAt(ray);
    const Vec2 axis{std::cos(angle),std::sin(angle)};
    const float slot=bank.count>1 ? 2.f*ray/(bank.count-1)-1.f : 0.f;
    const float edge=std::abs(slot);
    const bool ring=pattern==AttackPattern::Ring;
    const float accent=reply ? -1.f : 1.f;
    const float phrase=hand*(pulse%2 ? -1.f : 1.f);
    float reach=1.f,turn=0.f,bend=0.f,drift=0.f;
    Vec2 port=hull;
    switch(district) {
    case 1:
        // The middle signal leads. Neighbouring lamps reach successively
        // shorter distances, drawing clean chevrons in the rain.
        reach=ring ? 1.f+.13f*std::cos(4.f*angle) : 1.12f-.30f*edge;
        break;
    case 2:
        // Both wings bank inward. Their faster feathers peel away while
        // the slower return stroke bends in the opposite direction.
        reach=1.06f-.17f*edge;
        turn=-hand*accent*(.46f+.32f*edge);
        bend=.68f;
        break;
    case 3:
        // A three-lobed standing wave. The return opens in the troughs
        // of the carrier instead of tracing a smaller copy of its crest.
        reach=1.f+.22f*accent*std::cos(ring ? 3.f*angle-hand*pulse*.42f : Pi*slot);
        turn=.23f*phrase*accent;
        bend=.49f;
        break;
    case 4:
        // A travelling crest rolls across each valve; the thin return
        // climbs underneath before both layers fall with the current.
        reach=.98f+.22f*std::cos(slot*Pi*.88f+phrase*.70f);
        port.x+=11.f*slot;
        drift=reply ? 48.f : 82.f;
        bend=.72f;
        break;
    case 5: {
        // Pointed lancets in the forward bank. Radial relays cut six
        // scallops into stained glass, rotating the inner pane by half a petal.
        float pane;
        if(ring) pane=std::abs(std::cos(3.f*angle+pulse*.18f+(reply?Pi*.5f:0.f)));
        else {
            // One sharp nave between two lower arches. The reply picks up
            // the two shoulders while the leading central spire pulls away.
            pane=reply ? .22f+.68f*std::sin(Pi*edge) : 1.f-std::sqrt(edge);
            port.x+=(reply ? -6.f : 10.f)*slot;
        }
        reach=.78f+.40f*pane;
        break;
    }
    default:
        // The slow orbit tilts through the quick one. On a relay this
        // produces concentric, tilted ellipses; the escort shows their arcs.
        reach=1.f+.18f*std::cos(2.f*angle+.76f*hand*accent+pulse*.29f);
        turn=accent*phrase*(ring ? .40f : .33f);
        bend=.77f;
        break;
    }
    // Armoured escorts bracket their aim with two jaws. Any regional bend
    // opens those banks outward, preserving the slit between them in flight.
    if(splitJaws) turn=(reply ? 1.f : -1.f)*std::abs(turn);
    const float speed=bank.speed*reach;
    return {.origin=port,.velocity={axis.x*speed,axis.y*speed},.acceleration={0.f,drift},
            .curveTime=bend,.kind=bank.kind,.turnRate=turn};
}
