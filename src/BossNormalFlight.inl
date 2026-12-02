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
        case 2: p.origin={hull.x+side*21.f,hull.y+8.f+12.f*u}; break;
        case 4: p.origin={hull.x+(2.f*u-1.f)*21.f,hull.y+12.f+side*5.f}; break;
        case 5: p.origin={hull.x+16.f*dx,hull.y+14.f*dy}; break;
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
        // The carrier is a short wavefront; its reply comes off the opposite
        // side of the dish while destructible repeaters pick their own aim.
        const float rim=echoBank ? -19.f : 32.f;
        p.origin={hull.x+dx*rim,hull.y+dy*rim*.56f};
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
        if (pattern==AttackPattern::Ring && mountBeat%8!=0) {
            // The slower ink outlines a rosette between the faster stamps.
            // Changing the radius along each spoke gives its lobes real gaps at range.
            const float ornament=(echoBank ? -1.f : 1.f)*.27f*bank.speed*std::cos(5.f*a-bearing);
            p.acceleration={dx*ornament,dy*ornament};
            p.curveTime=.78f;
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
    const auto dispatch=[&](RelayFunnel& f,int i) {
        f={};
        f.pos=guardian.pos;
        f.mode=FunnelMode::Launching;
        f.duration=f.timer=.70f+i*.12f;
        f.maxHp=f.hp=4+rank+std::min(2,bossPhase-1);
    };
    if (wing.empty()) {
        wing.resize(count);
        for (int i=0;i<count;++i) dispatch(wing[i],i);
    }
    for (int i=0;i<static_cast<int>(wing.size());++i) {
        auto& f=wing[i];
        const float side=i==0 ? -1.f : 1.f;
        const float orbit=guardian.age*.84f+i*2.24f;
        const Vec2 station{
            fieldWidth*(i==2 ? .5f+.125f*std::sin(orbit) :
                       .5f+side*(.294f+.042f*std::sin(orbit))),
            i==2 ? 162.f+14.f*std::cos(orbit) : 190.f+35.f*std::cos(orbit)};
        f.flash=std::max(0.f,f.flash-dt);
        f.timer=std::max(0.f,f.timer-dt);
        switch(f.mode) {
        case FunnelMode::Rebuilding:
            if (f.timer==0.f) dispatch(f,i);
            break;
        case FunnelMode::Launching: {
            const float p=smootherUnit(1.f-f.timer/f.duration);
            f.pos={std::lerp(guardian.pos.x,station.x,p),
                   std::lerp(guardian.pos.y,station.y,p)-18.f*std::sin(Pi*p)};
            if (f.timer==0.f) { f.mode=FunnelMode::Patrolling; f.timer=.76f+i*.54f; }
            break;
        }
        case FunnelMode::Patrolling: {
            // Ease out of a locked firing position instead of snapping back to orbit.
            const float follow=1.f-std::exp(-3.6f*dt);
            f.pos={std::lerp(f.pos.x,station.x,follow),std::lerp(f.pos.y,station.y,follow)};
            if (f.timer==0.f && !overlaps(player.pos,f.pos,82.f)) {
                f.target=player.pos;
                f.rays=difficulty==Difficulty::Easy ? 1 : (difficulty>=Difficulty::Savage && bossPhase>=2 ? 5 : 3);
                f.duration=f.timer=.88f-.065f*rank;
                f.mode=FunnelMode::Charging;
            }
            break;
        }
        case FunnelMode::Charging:
            if (f.timer==0.f) {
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
                f.mode=FunnelMode::Patrolling;
                f.timer=2.08f-.16f*rank+.13f*i;
            }
            break;
        }
    }
}

void Game::damageFunnel(RelayFunnel& f,int damage) {
    if (!f.exposed()) return;
    f.hp=std::max(0,f.hp-damage);
    if (f.hp==0) {
        f.mode=FunnelMode::Rebuilding;
        f.duration=f.timer=6.1f-.32f*static_cast<int>(difficulty);
        events.push_back({.kind=EventKind::Destroy,.pos=f.pos,.impactTarget=EnemyKind::Relay});
    } else if (f.flash<=0.f) {
        f.flash=.075f;
        events.push_back({.kind=EventKind::ShotImpact,.pos=f.pos,.impactTarget=EnemyKind::Relay});
    }
}
