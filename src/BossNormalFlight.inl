// The gun mounting and trajectory are shared by the warning marks and live rounds.
BarragePath AttackTell::rayPath(Vec2 hull, bool echoBank, int ray) const {
    if(patrol.district)
        return patrol.path(hull,echoBank ? echo : primary(),pattern,echoBank,ray);
    if(press.bar) return press.path(echoBank,ray);
    if(optics.active()) {
        const auto bank=echoBank ? echo : primary();
        return optics.ray(echoBank,ray,bank.count,bank.speed,bank.kind);
    }
    hull=releaseHull.value_or(hull);
    const auto bank=echoBank ? echo : primary();
    if(engravingWidth>0.f) {
        // The frame is carried forward by the flight of the ammunition.
        // At contact its complete contour fits between both rims. All guns
        // start on their hull and keep flying along their terminal tangents.
        constexpr float contact=.85f,thrust=158.f;
        const int faces=interceptionMount ? 3 : 5,perFace=bank.count/faces;
        const float outer=std::min(152.f,engravingWidth*.415f);
        const float rimRoom=std::min(7.f,engravingWidth*.07f);
        const Vec2 hub{std::clamp(hull.x,outer+rimRoom,engravingWidth-outer-rimRoom),
                       std::clamp(hull.y+192.f,outer+14.f,FieldHeight-outer-108.f)};
        const int face=ray/perFace,grain=ray%perFace;
        const float pitch=Tau/faces;
        const float phase=(interceptionMount ? .17f : .12f)*mountBeat;
        // Leave the same five (or three) narrow radial aisles in both inks.
        // Every petal or corner still has its tip, two flanks and neighbour.
        const float gap=std::min(.55f*pitch,std::max(.29f,22.f/(outer*.42f)));
        const float centre=phase+pitch*face+(interceptionMount ? .5f*pitch : 0.f);
        const int tip=perFace/2;
        const float flank=float(grain-tip)/(grain<tip ? tip : perFace-1-tip);
        const float bearing=centre+.5f*flank*(pitch-gap);
        const float dx=std::cos(bearing),dy=std::sin(bearing);
        Vec2 muzzle{};
        float radius{};
        if(interceptionMount) {
            const float scale=.5f/std::cos(std::remainder(bearing-phase,pitch));
            radius=outer*scale;
            muzzle={hull.x+24.f*scale*dx,hull.y+24.f*scale*dy};
        } else {
            const float petal=std::cos(5.f*(bearing-phase));
            radius=outer*(echoBank ? .59f*(.78f-.22f*petal) : .75f+.25f*petal);
            const float mount=face*pitch+(echoBank ? -1.f : 1.f)*mountBeat*.23f+Pi*.5f;
            muzzle={hull.x+49.f*std::cos(mount),hull.y+24.f*std::sin(mount)};
        }
        const Vec2 destination{hub.x+radius*dx,hub.y+radius*dy};
        return {.origin=muzzle,.velocity={(destination.x-muzzle.x)/contact,
                    (destination.y-muzzle.y)/contact-.5f*thrust*contact},
                .acceleration={0.f,thrust},.curveTime=contact,.kind=bank.kind};
    }
    const float a=bank.angleAt(ray);
    const float dx=std::cos(a), dy=std::sin(a);
    BarragePath p{hull,{dx*bank.speed,dy*bank.speed},{},0.f,bank.kind};
    if(chasingKnots) {
        // The slow knot leaves first; its pursuer detaches along the very
        // same cable. Their heads meet at the white splice on that cable.
        p.origin={hull.x+24.f*dx,hull.y+24.f*dy};
        if(!echoBank) p.hold=.30f;
        return p;
    }
    const float u=bank.count>1 ? float(ray)/(bank.count-1) : .5f;
    const float hand=mountBeat%2 ? -1.f : 1.f;
    if(tuningTines) {
        // Two vibrating rods radiate their own wavefronts. The higher
        // partials leave each tip between its fundamental pulses.
        const float side=echoBank?1.f:-1.f;
        p.origin={hull.x+side*23.f,hull.y+16.f};
        p.hold=(echoBank?.10f:0.f)+(ray%3)*(echoBank?.045f:.025f);
        const float resonance=std::sin((echoBank?3.f:2.f)*a)*bank.speed*.42f;
        p.acceleration={dx*resonance,dy*resonance};
        p.curveTime=.30f;
        return p;
    }
    if(mountSector>0) {
        const float face=guardianFront(mountSector,interceptionMount,2.f*u-1.f,int(echoBank),mountBeat);
        const float relief=1.f+(echoBank ? -.22f : .22f)*(face-.5f);
        p.velocity={p.velocity.x*relief,p.velocity.y*relief};
    }
    if(interceptionMount) {
        // The smaller hulls carry different instruments from the guardians.
        // Each pair stays on its locked bearings; it is their mounts and the
        // relative speeds along those bearings that open the figure in flight.
        const float side=echoBank ? 1.f : -1.f;
        switch(mountSector) {
        case 1: p.origin={hull.x+side*(18.f+9.f*u),hull.y+14.f}; break;
        case 2: {
            // A hanging contact wire is a catenary y = a cosh(x/a).
            // In the gun's local frame every row is a scaled copy of that
            // cable; the two supports carry different tension and lean.
            const float slot=2.f*u-1.f, tension=echoBank ? 1.85f : 1.40f;
            const float sag=(std::cosh(tension)-std::cosh(tension*slot))/(std::cosh(tension)-1.f);
            const float cross=std::sin(.5f*(bank.count-1)*bank.spacing)*slot;
            const float along=.86f+(echoBank ? .42f : .33f)*sag;
            const float ax=std::cos(bank.angle),ay=std::sin(bank.angle);
            p.origin={hull.x+side*21.f,hull.y+12.f};
            p.velocity={bank.speed*(along*ax-cross*ay),bank.speed*(along*ay+cross*ax)};
            break;
        }
        case 4: p.origin={hull.x+(2.f*u-1.f)*21.f,hull.y+12.f+side*5.f}; break;
        case 5: {
            p.origin={hull.x+16.f*dx,hull.y+14.f*dy};
            if(pattern==AttackPattern::Ring) {
                // A die with three flat faces. In polar coordinates the
                // distance to the nearest face is the apothem / cos(angle).
                // Launch all grains around a small copy of that same die.
                const float face=std::remainder(a-.17f*mountBeat,Tau/3.f);
                const float radius=1.f/std::cos(face);
                p.origin={hull.x+13.f*radius*dx,hull.y+13.f*radius*dy};
                p.velocity={dx*.76f*bank.speed*radius,dy*.76f*bank.speed*radius};
            }
            break;
        }
        }
        return p;
    }
    switch (mountSector) {
    case 1: {
        // The crossing keeper lowers a row of signal lamps. Grouped replies rake
        // from one shoulder cannon, alternating sides like a swinging gate.
        const float rail=echoBank ? -hand*39.f : mountBeat%3==0 ? (1.f-2.f*u)*55.f :
                         (mountBeat%3==1 ? -40.f : 40.f)+(ray%3-1)*5.f;
        p.origin={hull.x+rail,hull.y+20.f};
        if (!echoBank && mountBeat%3!=0) {
            // Each three-shot unit forms a staircase as its leading bolt
            // pulls ahead while the pilot crosses the searchlight.
            const float drag=(ray%3-1)*54.f;
            p.acceleration={dx*drag,dy*drag};
            p.curveTime=.62f;
        }
        break;
    }
    case 2: {
        // A feather starts on the banked wingtip and hooks back across its pass.
        const float wing=echoBank ? -hand : hand;
        p.origin={hull.x-wing*(39.f+22.f*u),hull.y+15.f-24.f*u};
        p.turnRate=-wing*(echoBank ? .58f : .86f);
        p.curveTime=echoBank ? .72f : .61f;
        break;
    }
    case 3: {
        // The emitter and receiver send the same three-cycle carrier in
        // opposition. Its live radius is r0 + v*t*(1+A*sin(3*theta+phase)).
        // Angular alleys in the score remain between the radial pencils.
        const float rim=echoBank ? -19.f : 32.f;
        const float phase=.44f*mountBeat+(echoBank ? Pi : 0.f);
        const float pace=bank.speed*(1.f+.32f*std::sin(3.f*a-phase));
        p.origin={hull.x+dx*rim,hull.y+dy*rim};
        p.velocity={dx*pace,dy*pace};
        break;
    }
    case 4: {
        // Heavy drops gain head under gravity. The slower undertow exits below
        // the same manifold and keeps its initial speed in the alleys.
        p.origin={hull.x+(1.f-2.f*u)*35.f,hull.y+(echoBank ? 30.f : 13.f)};
        if (!echoBank) { p.acceleration.y=139.f; p.curveTime=.82f; }
        break;
    }
    case 5: {
        // Five nibs on the cathedral rose stamp separate strokes. The two
        // inks rotate in opposite directions, sharing the central approach.
        const int nib=std::min(4,ray*5/bank.count);
        const float bearing=Tau*nib/5.f+(echoBank ? -1.f : 1.f)*mountBeat*.23f+Pi*.5f;
        p.origin={hull.x+49.f*std::cos(bearing),hull.y+24.f*std::sin(bearing)};
        if (pattern==AttackPattern::Ring) {
            // All five physical pens meet the rose window at the same
            // instant, even though their origins are separate. The paler
            // inner ink fits between the outer ink's five rounded petals.
            constexpr float contact=.85f;
            const float phase=5.f*mountBeat*.12f+(echoBank ? Pi : 0.f);
            const float radius=20.f+contact*bank.speed*(1.f+.34f*std::cos(5.f*a-phase));
            p.velocity={(hull.x+dx*radius-p.origin.x)/contact,(hull.y+dy*radius-p.origin.y)/contact};
        }
        break;
    }
    }
    return p;
}

void Game::moveFunnels(Enemy& guardian, float dt) {
    const int rank=static_cast<int>(difficulty);
    const int count=2+int(bossPhase>=2 && difficulty>=Difficulty::Hard);
    auto& wing=guardian.funnels;
    const auto orbitStation=[&](const RelayFunnel& f,int slot,float age) {
        const float orbit=age*.84f+slot*2.24f;
        const float side=f.patrolAnchor.x<.5f ? -1.f : 1.f;
        return Vec2{fieldWidth*(f.patrolAnchor.x+side*(slot==2 ? .029f : .034f)*std::sin(orbit)),
                    FieldHeight*f.patrolAnchor.y+(slot==2 ? 11.f : 20.f)*std::cos(orbit)};
    };
    const auto dispatch=[&](RelayFunnel& f,int i) {
        const int retained=f.mode==FunnelMode::Docked ? f.hp : 0;
        f={};
        f.mode=FunnelMode::Launching;
        f.redeployed=retained>0;
        f.persistent=i==0;
        f.duration=f.timer=f.redeployed ? .58f+.04f*i : .70f+i*.12f;
        f.launchHull=guardian.pos;
        const float lane=std::clamp(player.pos.x*2.f/fieldWidth-1.f,-1.f,1.f);
        const float depth=std::clamp((player.pos.y/FieldHeight-.55f)*2.f,-1.f,1.f);
        // Within the central tenth of the field use the original left-hand
        // staging. Small corrections around centre never flip the deployment.
        const int pilotFlank=lane>.10f ? 1 : -1;
        if(i==0) {
            // The sustained relay takes the pilot's flank and pins that lane for the entire bar.
            f.patrolAnchor={.5f+pilotFlank*(.214f+.081f*std::abs(lane)),.319f+.032f*depth};
        } else if(i==1) {
            // Answer from across the standing transmitter. Re-sorties can be baited deeper
            // or wider, but cannot stack on top of the pilot's first transmitter.
            const int opposite=wing.front().hp>0 ? (wing.front().patrolAnchor.x<.5f ? 1 : -1) : -pilotFlank;
            f.patrolAnchor={.5f+opposite*(.240f+.061f*lane*opposite),.249f-.043f*lane*opposite+.019f*depth};
        } else {
            // The optional third receiver covers the inside chord, well above both flanks.
            f.patrolAnchor={.5f+.132f*lane,.187f+.019f*depth};
        }
        f.target=orbitStation(f,i,guardian.age+f.duration);
        // A high pilot can already occupy the proposed seat. Slide the entire
        // patrol vertically before the launch flashes, retaining the same flank.
        if(overlaps(player.pos,f.target,82.f)) {
            constexpr float ceiling=65.f,floor=FieldHeight*.405f;
            const float away=player.pos.y<(ceiling+floor)*.5f ? 94.f : -94.f;
            const float clearY=std::clamp(player.pos.y+away,ceiling,floor);
            f.patrolAnchor.y+=(clearY-f.target.y)/FieldHeight;
            f.target.y=clearY;
        }
        f.launchSide=droneLaunchSide(f.launchHull,f.target,i);
        const auto pose=droneFlightPose(f.launchHull,f.target,{0.f,1.f},false,i,0.f,f.launchSide);
        f.pos=pose.nose;
        f.heading=pose.angle;
        f.maxHp=f.hp=4+rank+std::min(2,bossPhase-1)+(f.persistent ? 6 : 0);
        if(retained) f.hp=retained;
    };
    if (wing.empty()) {
        wing.resize(count);
        for (int i=0;i<count;++i) dispatch(wing[i],i);
    }
    for (int i=0;i<static_cast<int>(wing.size());++i) {
        auto& f=wing[i];
        const float orbit=guardian.age*.84f+i*2.24f;
        const Vec2 station=orbitStation(f,i,guardian.age);
        f.flash=std::max(0.f,f.flash-dt);
        f.hitFlash=std::max(0.f,f.hitFlash-dt);
        f.timer=std::max(0.f,f.timer-dt);
        switch(f.mode) {
        case FunnelMode::Destroyed:
            break;
        case FunnelMode::Returning: {
            const auto pose=droneRecovery(f.returnFrom,f.returnBearing,guardian.pos,false,i,f.launchSide).sample(1.f-f.timer/f.duration);
            f.pos=pose.nose; f.heading=pose.angle;
            if(f.timer==0.f) { f.mode=FunnelMode::Docked; f.timer=f.dockWait; }
            break;
        }
        case FunnelMode::Docked:
        case FunnelMode::Rebuilding:
            if (f.timer==0.f) dispatch(f,i);
            break;
        case FunnelMode::Launching: {
            const auto pose=droneFlightPose(f.launchHull,f.target,{0.f,1.f},false,i,1.f-f.timer/f.duration,f.launchSide);
            f.pos=pose.nose;
            f.heading=pose.angle;
            if (f.timer==0.f) { f.pos=station; f.mode=FunnelMode::Patrolling; f.timer=f.redeployed ? 0.f : .76f+i*.54f; }
            break;
        }
        case FunnelMode::Patrolling: {
            // Ease out of a locked firing position instead of snapping back to orbit.
            const float follow=1.f-std::exp(-3.6f*dt);
            f.pos={std::lerp(f.pos.x,station.x,follow),std::lerp(f.pos.y,station.y,follow)};
            if(f.flash<=0.f) f.heading+=follow*std::remainder(.12f*std::sin(orbit)-f.heading,Tau);
            if (f.timer==0.f && !overlaps(player.pos,f.pos,82.f)) {
                f.target=player.pos;
                f.rays=difficulty==Difficulty::Easy ? 1 : (difficulty>=Difficulty::Savage && bossPhase>=2 ? 5 : 3);
                if(f.persistent) f.rays+=2;
                f.duration=f.timer=.88f-.065f*rank;
                f.mode=FunnelMode::Charging;
            }
            break;
        }
        case FunnelMode::Charging: {
            const float aim=std::atan2(f.target.y-f.pos.y,f.target.x-f.pos.x)-Pi*.5f;
            f.heading+=std::remainder(aim-f.heading,Tau)*(1.f-std::exp(-12.f*dt));
            if (f.timer==0.f) {
                f.heading=aim;
                const float speed=(154.f+6.f*std::min(4,bossPhase))*difficultyTuning(difficulty).bulletSpeed;
                for(int ray=0;ray<f.rays;++ray) {
                    const float a=f.rayAngle(ray);
                    EnemyBullet b{f.pos,{std::cos(a)*speed,std::sin(a)*speed},BulletKind::Diamond,3.5f};
                    b.guardianRound=true;
                    bullets.push_back(b);
                }
                events.push_back({.kind=EventKind::EnemyShot,.pos=f.pos,.enemyAttack=EnemyAttack::Fan,
                                  .impactTarget=EnemyKind::Relay});
                f.flash=.13f;
                ++f.pulses;
                if(f.persistent) {
                    f.mode=FunnelMode::Patrolling;
                    f.timer=1.36f-.12f*rank;
                    break;
                }
                f.mode=FunnelMode::Returning; f.returnFrom=f.pos; f.returnBearing={-std::sin(aim),std::cos(aim)};
                f.duration=f.timer=.43f+.03f*i;
                f.dockWait=std::max(0.f,2.08f-.16f*rank+.13f*i-f.duration-(.58f+.04f*i));
            }
            break;
        }
        }
    }
}

void Game::damageFunnel(RelayFunnel& f,int damage) {
    if (!f.vulnerable()) return;
    f.hp=std::max(0,f.hp-damage);
    if (f.hp==0) {
        f.mode=f.persistent ? FunnelMode::Destroyed : FunnelMode::Rebuilding;
        f.duration=f.timer=f.persistent ? 0.f : 6.1f-.32f*static_cast<int>(difficulty);
        events.push_back({.kind=EventKind::Destroy,.pos=f.bodyCentre(),.impactTarget=EnemyKind::Relay});
    } else if (f.hitFlash<=0.f) {
        f.hitFlash=DroneImpactTime;
        events.push_back({.kind=EventKind::ShotImpact,.pos=f.bodyCentre(),.impactTarget=EnemyKind::Relay});
    }
}
