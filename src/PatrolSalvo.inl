// Slew toward the direction of travel. The heavier airframes turn more
// slowly and retain their forward orientation as they back out of a district.
static float steerAirframe(const Enemy& e,float dt) {
    // Keep massive hulls close to their firing axis. Drones, valves and the
    // targeting geometry are all positioned in field coordinates.
    if(e.kind==EnemyKind::Boss || e.kind==EnemyKind::Midboss) {
        const bool escort=e.kind==EnemyKind::Midboss;
        const float limit=escort?.116f:.073f;
        const float target=std::clamp(-e.flightVelocity.x*.0023f,-limit,limit);
        return std::lerp(e.flightBank,target,-std::expm1(-(escort?5.2f:3.6f)*dt));
    }
    const bool agile=e.kind==EnemyKind::Scout;
    const bool heavy=e.kind==EnemyKind::Warden || e.kind==EnemyKind::Relay;
    const float limit=agile?.34f:heavy?.16f:.24f;
    const float inertia=agile?12.f:heavy?6.f:9.f;
    const float heading=std::atan2(-e.flightVelocity.x,std::max(115.f,std::abs(e.flightVelocity.y)));
    const float target=std::clamp(heading*(heavy?.52f:.88f),-limit,limit);
    return std::lerp(e.flightBank,target,-std::expm1(-inertia*dt));
}

PatrolLamps AttackTell::patrolLamps() const {
    if(!patrol.district || (pattern!=AttackPattern::Fan && pattern!=AttackPattern::Ring)) return {};
    const auto bank=[&](bool reply,const VolleyRays& rays) {
        // Patrol ports are sampled uniformly on a horizontal chord centred
        // on the fuselage. The last ray gives its signed half span.
        const float end=rays.count>1 ? rayPath({},reply,rays.count-1).origin.x : 0.f;
        return PatrolLamps::Bank{rays.kind,rays.count,end};
    };
    return {bank(false,primary()),bank(true,echo)};
}

float PatrolSalvo::ringAxis() const {
    if(district==3) return hand*(.19f+.14f*pulse);
    if(district==5) return .22f-.06f*pulse;
    return hand*.36f+.17f*pulse;
}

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
        if(ring) reach=1.f+.13f*std::cos(4.f*angle);
        else if(bank.count>1) {
            // Intersect each ray with the two straight signal arms:
            // axial distance + slope * absolute lateral distance = height.
            const float halfArc=.5f*(bank.count-1)*bank.spacing;
            // On a lancer the reply folds the other way, closing a kite.
            const bool fold=pairedLance && reply;
            const float slope=((fold ? .74f : 1.32f)-std::cos(halfArc))/std::sin(halfArc);
            const float offset=angle-bank.angle;
            reach=(fold ? .83f : 1.12f)/(std::cos(offset)+slope*std::abs(std::sin(offset)));
        }
        break;
    case 2:
        // Both wings bank inward. Their faster feathers peel away while
        // the slower return stroke bends in the opposite direction.
        // Lift each elbow while the slower wing curls under it.
        reach=pairedLance ? .995f+accent*(.17f*std::sin(Pi*edge)-.06f) : 1.06f-.17f*edge;
        turn=-hand*accent*(.46f+.32f*edge);
        bend=.68f;
        break;
    case 3:
        // A three-lobed standing wave. The return opens in the troughs
        // of the carrier instead of tracing a smaller copy of its crest.
        // The open wing fits two complete periods across the two banks.
        reach=1.f+.22f*accent*std::cos(ring ? 3.f*(angle-ringAxis()) : (pairedLance ? 2.f : 1.f)*Pi*slot);
        turn=.23f*phrase*accent;
        bend=.49f;
        break;
    case 4: {
        // A travelling crest rolls across each valve; the thin return
        // climbs underneath before both layers fall with the current.
        const float shift=pairedLance ? Pi*.5f : Pi*.25f;
        reach=.98f+.22f*accent*std::cos(slot*Pi+phrase*shift);
        port.x+=11.f*slot;
        drift=reply ? 48.f : 82.f;
        bend=.72f;
        break;
    }
    case 5: {
        // Six outer lancets bracket a smaller trefoil. Each inner tip
        // sits between two of the six outer tips.
        float pane;
        if(ring) {
            const float phase=3.f*(angle-ringAxis());
            pane=reply ? .5f+.5f*std::sin(phase) : std::abs(std::cos(phase));
        }
        else {
            // One sharp nave between two lower arches. The reply picks up
            // the two shoulders while the leading central spire pulls away.
            if(pairedLance) {
                // Interlocking pointed arches. The centre of each return
                // arch faces a cusp of the foreground tracery.
                const float u=reply ? std::abs(2.f*edge-1.f) : edge;
                pane=std::sqrt(std::max(0.f,(1.f-u)*(1.f+.44f*u)));
                port.x+=(reply ? 6.f : 10.f)*slot;
            } else {
                pane=reply ? .22f+.68f*std::sin(Pi*edge) : 1.f-std::sqrt(edge);
                port.x+=(reply ? -6.f : 10.f)*slot;
            }
        }
        reach=.78f+.40f*pane;
        break;
    }
    default: {
        // Polar radius of an ellipse about its centre. The two relay rings
        // precess together, preserving their common centre and right angle.
        const float offset=angle-ringAxis()-(reply ? Pi*.5f : 0.f);
        const float major=1.22f,minor=.80f;
        if(pairedLance) {
            // Both open conics share the gun as focus. The second one
            // looks back toward the first before their opposite turns.
            const float sag=1.f-std::cos(angle-bank.angle);
            reach=reply ? .86f/(1.f-.45f*sag) : 1.16f/(1.f+.60f*sag);
        } else reach=1.f/std::hypot(std::cos(offset)/major,std::sin(offset)/minor);
        turn=phrase*(ring ? .40f : accent*.33f);
        bend=.77f;
        break;
    }
    }
    // Armoured escorts bracket their aim with two jaws. Any regional bend
    // opens those banks outward, preserving the slit between them in flight.
    if(splitJaws) turn=(reply ? 1.f : -1.f)*std::abs(turn);
    const float speed=bank.speed*reach;
    return {.origin=port,.velocity={axis.x*speed,axis.y*speed},.acceleration={0.f,drift},
            .curveTime=bend,.kind=bank.kind,.turnRate=turn};
}
