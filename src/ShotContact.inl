// One search per player shot. No damage or scoring until every potentially
// overlapping surface has been considered. Time is a fraction of this tick.
struct Game::ShotContact {
    enum class Part { Valve, Hull, Relay, Battery, Instrument };
    struct Surface {
        Enemy* owner{};
        Part part{Part::Hull};
        int slot{-1};
        int beat{-1};
        InstrumentSet* set{};
    };
    Vec2 from, to;
    Surface target{};
    float time{2.f};
    Vec2 normal{};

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
        time=t;
        normal={p.x+d.x*t,p.y+d.y*t};
    }

    // Expensive curved courses are sampled once per tick, independent of
    // the number of player shots. Damage can still remove a later target.
    static void sampleDrones(Enemy& e,bool before) {
        const auto sample=[&](DroneStep& step,bool visible,auto position) {
            if(!visible) step={};
            else if(before) step.begin(position());
            else step.finish(position());
        };
        for(auto& f:e.funnels) sample(f.step,f.vulnerable(),[&]{return f.bodyCentre();});
        auto& rack=e.battery;
        for(int i=0;i<int(rack.steps.size());++i)
            sample(rack.steps[i],rack.alive(i),[&]{return rack.bodyCentre(i);});
        for(auto* set:{&e.instruments,&e.releasedInstruments})
            for(auto& row:set->banks) for(auto& c:row)
                sample(c.step,c.visible && c.hp,[&]{return c.centre;});
    }

    void scan(Enemy& e,float dt) {
        if(e.hp<=0) return;
        const Vec2 travel{e.flightVelocity.x*dt,e.flightVelocity.y*dt};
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
    // An explosion follows the body. A ricochet starts at the struck edge.
    const bool rim=hit && kind!=EventKind::Destroy;
    events.push_back({.kind=kind,.pos=rim ? hit->point() : centre,.impactTarget=EnemyKind::Relay,
                      .impactAngle=rim ? hit->angle() : 0.f});
}

void Game::applyShot(const ShotContact& hit) {
    const auto& target=hit.target;
    auto& e=*target.owner;
    using Part=ShotContact::Part;
    // Only shots enter this path. Bombs can clear the wing without spending
    // the bar's single interception opportunity.
    bool deploying=false, destroyed=false;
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
    case Part::Valve: {
        const auto valve=e.tideValve.position(e.pos);
        if(e.tideValve.hitFlash==0.f) {
            e.tideValve.hitFlash=.10f;
            events.push_back({EventKind::ValveHit,valve,sector});
        }
        damageEnemy(e,3,DamageSource::Shot,valve);
        return;
    }
    case Part::Instrument: {
        const auto& carrier=target.set->banks[target.beat][target.slot];
        deploying=carrier.travel<1.f;
        damageInstrument(*target.set,target.beat,target.slot,1,&hit);
        destroyed=carrier.hp==0;
        break;
    }
    case Part::Relay: {
        auto& relay=e.funnels[target.slot];
        deploying=relay.mode==FunnelMode::Launching;
        damageFunnel(relay,1,&hit);
        destroyed=relay.hp==0;
        break;
    }
    case Part::Battery:
        deploying=!e.battery.hasFiredFromFormation() && e.battery.carrierTravel()<1.f;
        damageBatteryCarrier(e,target.slot,1,&hit);
        destroyed=!e.battery.alive(target.slot);
        break;
    }
    if(destroyed && !phaseSeal.interception && drillIndex<0) {
        phaseSeal.interception=deploying ? 400 : 200;
        awardScore(phaseSeal.interception);
    }
}
