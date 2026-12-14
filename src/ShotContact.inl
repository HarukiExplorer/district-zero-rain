// One search per player shot. No damage or scoring until every potentially
// overlapping surface has been considered. Time is a fraction of this tick.
struct Game::ShotContact {
    enum class Part { Valve, Hull, Relay, Battery, Instrument, Echo };
    struct Surface {
        Enemy* owner{};
        Part part{Part::Hull};
        int slot{-1};
        int beat{-1};
        InstrumentSet* set{};
    };
    Vec2 from, to;
    float seconds;
    Surface target{};
    float time{2.f};
    Vec2 normal{},movement{};

    // Sweep relative to the moving target. A grazing hit may have BOTH
    // endpoints outside. Work in the target's frame until the contact is known.
    void test(Surface surface,Vec2 centre,float radius,Vec2 travel={}) {
        constexpr float shotRadius=3.f;
        const float r=radius+shotRadius;
        const Vec2 p{from.x-centre.x+travel.x,from.y-centre.y+travel.y};
        const Vec2 d{to.x-from.x-travel.x,to.y-from.y-travel.y};
        if(std::abs(p.x)>r+std::abs(d.x) || std::abs(p.y)>r+std::abs(d.y)) return;
        const float c=p.x*p.x+p.y*p.y-r*r;
        float t=0.f;
        if(c>0.f) {
            const float approach=-(p.x*d.x+p.y*d.y);
            if(approach<=0.f) return;
            const float disc=approach*approach-(d.x*d.x+d.y*d.y)*c;
            if(disc<0.f) return;
            // Rationalized entry root avoids cancellation just outside the rim.
            t=c/(approach+std::sqrt(disc));
            if(t>1.f) return;
        }
        // A tie favours an open port, then the hull covering its launch bay.
        if(t>time || (t==time && surface.part>=target.part)) return;
        target=surface;
        movement=travel;
        time=t;
        normal={p.x+d.x*t,p.y+d.y*t};
    }

    // A focused shot can address a tuned transmitter through one of its
    // marked rounds. Sweep them together so a fast curtain has no blind
    // frame. The round stays hostile. A nearer hull always blocks the link.
    void echo(Enemy& e,const std::vector<EnemyBullet>& bullets,float width) {
        if(!e.relayWindow.ready() || e.hp<=0 || outside(e.pos,0.f,width)) return;
        for(const auto& b:bullets) {
            if(b.relayId!=e.relayId || b.holdTime>0.f || outside(b.pos,0.f,width)) continue;
            const Vec2 d=b.curveTime>0.f ? b.motion().pointAt(seconds)
                                         : Vec2{b.velocity.x*seconds,b.velocity.y*seconds};
            test({&e,Part::Echo},{b.pos.x+d.x,b.pos.y+d.y},b.radius,d);
        }
    }

    // Expensive curved courses are sampled once per tick, independent of
    // the number of player shots. Damage can still remove a later target.
    static void sampleDrones(Enemy& e,bool before,bool firing) {
        const auto sample=[&](DroneStep& step,bool visible,auto position) {
            if(!visible) step={};
            else if(before) step.begin(position());
            else step.finish(position());
        };
        // Orbiting relays can touch the pilot even with the guns released.
        for(auto& f:e.funnels) sample(f.step,f.vulnerable(),[&]{return f.bodyCentre();});
        if(!firing || (e.kind!=EnemyKind::Boss && e.kind!=EnemyKind::Midboss)) return;
        auto& rack=e.battery;
        for(int i=0;i<int(rack.steps.size());++i)
            sample(rack.steps[i],rack.alive(i),[&]{return rack.bodyCentre(i);});
        for(auto* set:{&e.instruments,&e.releasedInstruments})
            for(auto& row:set->banks) for(auto& c:row)
                sample(c.step,c.visible && c.hp,[&]{return c.centre;});
    }

    void scan(Enemy& e) {
        if(e.hp<=0) return;
        const Vec2 travel{e.flightVelocity.x*seconds,e.flightVelocity.y*seconds};
        if(e.pos.y>=0.f) test({&e,Part::Hull},e.pos,e.radius,travel);
        if(e.kind!=EnemyKind::Boss && e.kind!=EnemyKind::Midboss) return;
        if(e.tideValve.open()) test({&e,Part::Valve},e.tideValve.position(e.pos),TideValve::Radius,travel);
        for(int i=0;i<int(e.funnels.size());++i) {
            const auto& f=e.funnels[i];
            if(f.vulnerable()) test({&e,Part::Relay,i},f.step.centre,RelayFunnel::Radius+2.f,f.step.travel);
        }
        const auto& rack=e.battery;
        if(rack.deployed()) for(int i=0;i<rack.carriers();++i)
            if(rack.alive(i)) test({&e,Part::Battery,i},rack.steps[i].centre,rack.radius(),rack.steps[i].travel);
        for(auto* set:{&e.instruments,&e.releasedInstruments})
            for(int b=0;b<int(set->banks.size());++b) for(int i=0;i<3;++i) {
                const auto& c=set->banks[b][i];
                if(c.visible && c.hp) test({&e,Part::Instrument,i,b,set},c.centre,c.radius,c.step.travel);
            }
    }

    Vec2 point() const { return {std::lerp(from.x,to.x,time),std::lerp(from.y,to.y,time)}; }
    float angle() const {
        return normal.x*normal.x+normal.y*normal.y>.001f ? std::atan2(normal.y,normal.x) : Pi*.5f;
    }
};

void Game::droneImpact(EventKind kind,Vec2 centre,const ShotContact* hit) {
    events.push_back({.kind=kind,.pos=hit ? hit->point() : centre,.impactTarget=EnemyKind::Relay,
                      .impactAngle=hit ? hit->angle() : 0.f});
}

void Game::breakDrone(Vec2 centre,float size,float heading,bool deploying,const ShotContact* hit) {
    int bonus=0;
    Vec2 velocity{};
    if(hit) {
        // A shot breaks the hull where it was intercepted. A bomb detonates
        // around the current position and can never claim a direct-hit award.
        const auto point=hit->point();
        centre={point.x-hit->normal.x,point.y-hit->normal.y};
        if(hit->seconds>0.f) velocity={hit->movement.x/hit->seconds,hit->movement.y/hit->seconds};
        if(!phaseSeal.interception && drillIndex<0) {
            bonus=deploying ? 400 : 200;
            phaseSeal.interception=bonus;
        }
    }
    events.push_back({.kind=EventKind::Destroy,.pos=centre,.value=bonus,.impactTarget=EnemyKind::Relay,
                      .droneBreak=DroneBreak{velocity,droneSpan(size),heading,midbossPhase>0}});
    if(bonus) awardScore(bonus);
}

void Game::applyShot(const ShotContact& hit) {
    const auto& target=hit.target;
    auto& e=*target.owner;
    using Part=ShotContact::Part;
    switch(target.part) {
    case Part::Hull: {
        const bool shielded=hasPhaseShield(e);
        damageEnemy(e,1,DamageSource::Shot,hit.point());
        if(!e.impactSent && (shielded || (e.hp>0 && !hasPhaseShield(e)))) {
            events.push_back({.kind=shielded ? EventKind::ShieldDeflect : EventKind::ShotImpact,
                              .pos=hit.point(),.impactTarget=e.kind,.impactAngle=hit.angle()});
        }
        e.impactSent=true;
        return;
    }
    case Part::Echo: {
        e.relayWindow.cooldown=RelayWindow::Interval;
        const Vec2 point=hit.point();
        events.push_back({.kind=EventKind::RelayReturn,.pos=point,.impactTarget=e.kind,
                          .relayId=e.relayId,.echoTarget=e.pos});
        damageEnemy(e,RelayWindow::PulseDamage,DamageSource::Shot,e.pos);
        return;
    }
    case Part::Valve: {
        const auto valve=e.tideValve.position(e.pos);
        if(e.tideValve.hitFlash==0.f) {
            e.tideValve.hitFlash=.10f;
            events.push_back({EventKind::ValveHit,valve,sector});
        }
        damageEnemy(e,3,DamageSource::Shot,valve);
        return;
    }
    case Part::Instrument:
        damageInstrument(*target.set,target.beat,target.slot,1,&hit);
        return;
    case Part::Relay:
        damageFunnel(e.funnels[target.slot],1,&hit);
        return;
    case Part::Battery:
        damageBatteryCarrier(e,target.slot,1,&hit);
        return;
    }
}
