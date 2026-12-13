// Simulation and presentation share the same captured socket, course and body centre.
static void disengageInstrument(Enemy& e,InstrumentSet& set,int beat,int slot) {
    auto& c=set.banks[beat][slot];
    if(!c.hp || c.returning || c.launch.previous<0.f) return;
    const Vec2 forward{-std::sin(c.pose.angle),std::cos(c.pose.angle)};
    e.recoverDrone(c.pose.nose,forward,slot,c.launch.side,c.size,c.hp,c.maxHp,c.armoured);
    c.returning=true; c.visible=false;
    set.protectSurvivor(beat,slot);
}

void Game::recallInstruments(Enemy& e) {
    for(auto* set:{&e.instruments,&e.releasedInstruments})
        for(int beat=0;beat<int(set->banks.size());++beat) for(int slot=0;slot<3;++slot)
            disengageInstrument(e,*set,beat,slot);
    for(int slot=0;slot<int(e.funnels.size());++slot) {
        const auto& f=e.funnels[slot];
        if(f.vulnerable() && f.mode!=FunnelMode::Returning) {
            const Vec2 aim{-std::sin(f.heading),std::cos(f.heading)};
            e.recoverDrone(f.pos,aim,slot,f.launchSide,31.f,f.hp,f.maxHp,false);
        } else if(f.mode==FunnelMode::Returning && f.hp) {
            e.recoverDrone(f.returnFrom,f.returnBearing,slot,f.launchSide,31.f,f.hp,f.maxHp,false,f.duration);
            e.returningDrones.back().age=f.duration-f.timer;
        }
    }
    e.funnels.clear();
    e.instruments={}; e.releasedInstruments={};
}

void Game::commissionInstruments(Enemy& e) {
    auto& tell=e.tell;
    if(tell.instrumentId || phaseOf(e.kind)<=0) return;
    const bool named=tell.pattern==AttackPattern::Signature;
    if(!named && !tell.optics.active()) return;
    if(named && tell.signature.trackingRailAim() && tell.progress<SignaturePlan::RailAimLock) return;
    for(int b=0;b<int(e.releasedInstruments.banks.size());++b) for(int slot=0;slot<3;++slot)
        disengageInstrument(e,e.releasedInstruments,b,slot);
    e.releasedInstruments=std::move(e.instruments);
    e.instruments={};
    auto& set=e.instruments;
    set.id=nextInstrumentId_++;
    tell.instrumentId=set.id;
    const int hp=4+int(difficulty);
    if(tell.optics.active()) {
        set.kind=InstrumentSet::Optical; set.banks.resize(1);
        for(int s=0;s<(tell.optics.twoSources()?2:1);++s) set.banks[0][s].install(hp+3,32.f);
        set.tail=tell.optics.releaseTail();
    } else if(tell.signature.kind==BossSignature::BinaryStar && tell.signature.liveAmmunition) {
        set.kind=InstrumentSet::Stellar; set.stellar.push_back(tell.signature); set.banks.resize(1);
        for(auto slot:{0,1}) set.banks[0][slot].install(hp+6,34.f);
        set.tail=tell.signature.delay(tell.signature.beats-1)+observatory::binaryRelease(1,observatory::binaryPulses-1)+.24f;
    } else {
        set.charts.emplace_back(tell.signature);
        const auto& banks=set.charts.front().banks;
        set.banks.resize(banks.size());
        for(int beat=0;beat<int(banks.size());++beat) {
            const auto& bank=banks[beat];
            for(const auto& gun:bank.mounts) {
                if(gun.droneSlot<0 || (!gun.echoStation && overlaps(gun.point,e.pos,e.radius*.85f))) continue;
                auto& c=set.banks[beat][gun.droneSlot];
                c.install(hp+(gun.strikes.size()>1 || gun.echoStation ? 3 : 0),gun.echoStation ? 38.f : bank.mounts.size()<=4 ? 34.f : 30.f);
                set.tail=std::max(set.tail,bank.starts+bank.lastStrike+SignatureMounts::Afterglow);
            }
            for(const auto& gun:bank.mounts) if(gun.rackSlot>=0) {
                auto& c=set.banks[beat][gun.rackSlot];
                c.lastStrike=std::max(c.lastStrike,gun.strikes.back());
            }
        }
    }
}

void Game::moveInstruments(Enemy& e,float dt) {
    const bool mid=e.kind==EnemyKind::Midboss;
    for(auto* wing:{&e.instruments,&e.releasedInstruments}) {
        auto& set=*wing;
        if(!set.id) continue;
        const bool warning=e.tell.instrumentId==set.id;
        const float age=warning ? -e.shotTimer : e.age-set.firedAt;
        set.tick(dt);
        if(!warning && set.firedAt<0.f) continue;
        if(!warning && age>set.tail) {
            for(int b=0;b<int(set.banks.size());++b) for(int slot=0;slot<3;++slot)
                disengageInstrument(e,set,b,slot);
            continue;
        }
        if(set.kind==InstrumentSet::Optical) {
            if(!warning) {
                for(int slot=0;slot<3;++slot) {
                    auto& c=set.banks.front()[slot];
                    if(age>=c.lastStrike) disengageInstrument(e,set,0,slot);
                    else c.visible=c.hp>0 && !c.returning && c.launch.previous>=0.f;
                }
                continue;
            }
            const auto& tell=e.tell;
            const auto& optic=tell.optics;
            const float elapsedWarning=tell.progress*tell.duration;
            const float priorAge=elapsed-bossDischarge.firedAt;
            const float departure=bossDischarge.attack.optics.active() ? std::min(elapsedWarning,
                std::max(priorAge-bossDischarge.attack.optics.releaseTail(),elapsedWarning-(tell.duration-.55f))) : elapsedWarning;
            for(int slot=0;slot<(optic.twoSources()?2:1);++slot) {
                const bool echo=slot!=0;
                const float seconds=departure-.065f*slot;
                if(seconds<0.f) continue;
                const int count=echo ? tell.echo.count : tell.count;
                const auto round=optic.ray(echo,count/2,count,echo ? tell.echo.speed : tell.speed,echo ? tell.echo.kind : tell.kind);
                const Vec2 station=optic.field(optic.node(optic.emitter(echo),tell.progress));
                set.banks[0][slot].fly(e.pos,station,round.velocity,mid,slot,seconds/.36f);
            }
        } else if(set.kind==InstrumentSet::Stellar) {
            const auto& plan=set.stellar.front();
            for(int slot=0;slot<2;++slot) {
                const float seconds=warning ? e.tell.duration+age-slot*.085f : 2.f;
                if(seconds<0.f) continue;
                const auto at=observatory::binaryPosition(plan,slot,age);
                set.banks[0][slot].fly(e.pos,at,{plan.focus.x-at.x,plan.focus.y-at.y},mid,slot,seconds/.50f);
                const auto& c=set.banks[0][slot];
                if(!warning && set.lastBeat==plan.beats-1 && c.finalRelease>=0.f && e.age>=c.finalRelease)
                    disengageInstrument(e,set,0,slot);
            }
        } else {
            const auto& layout=set.charts.front();
            const auto& plan=layout.score;
            const auto card=orderExposure(warning ? e.tell.progress : 1.f);
            const int recall=plan.orderedPreviewCount(),revealed=warning && card.beat>=0 ? std::min(recall,card.beat+1) : recall;
            const int active=warning ? 0 : std::min(plan.beats-1,set.lastBeat+1);
            const float lead=warning ? e.tell.duration*(plan.trackingRailAim()?1.f-SignaturePlan::RailAimLock:1.f) : SignatureMounts::DeployLead;
            for(int beat=0;beat<=std::max(active,revealed-1);++beat) {
                if(!warning && beat<=set.lastBeat) for(int slot=0;slot<3;++slot) {
                    const auto& c=set.banks[beat][slot];
                    if(c.finalRelease>=0.f && e.age>=c.finalRelease)
                        disengageInstrument(e,set,beat,slot);
                }
                if(!layout.mounted(beat,age,active,revealed)) continue;
                const auto& bank=layout.banks[beat];
                const float progress=layout.deployment(beat,age,revealed,warning && card.beat>=0?card.progress:1.f,lead);
                for(const auto& gun:bank.mounts) {
                    const int slot=gun.droneSlot;
                    if(slot<0 || progress<.09f*slot) continue;
                    if(beat>=recall && age>bank.starts+set.banks[beat][slot].lastStrike+SignatureMounts::Afterglow) continue;
                    set.banks[beat][slot].fly(e.pos,gun.point,gun.direction,mid,slot,SignatureMounts::slotTravel(progress,slot),bank.launchWings[slot]);
                }
            }
        }
    }
}

void Game::damageInstrument(InstrumentSet& set,int beat,int slot,int damage) {
    auto& c=set.banks[beat][slot];
    if(!c.visible || !c.hp) return;
    const bool announce=c.flash<=0.f;
    if(announce) c.flash=DroneImpactTime;
    if(c.armoured) {
        if(announce) events.push_back({.kind=EventKind::ShieldDeflect,.pos=c.centre,.impactTarget=EnemyKind::Relay});
        return;
    }
    c.hp=std::max(0,c.hp-damage);
    if(c.hp) {
        if(announce) events.push_back({.kind=EventKind::ShotImpact,.pos=c.centre,.impactTarget=EnemyKind::Relay});
        return;
    }
    c.visible=false;
    const auto tag=set.tag(beat,slot);
    std::erase_if(bullets,[&](const EnemyBullet& round) {return round.instrumentTag==tag && round.holdTime>0.f;});
    set.protectSurvivor(beat,slot);
    events.push_back({.kind=EventKind::Destroy,.pos=c.centre,.impactTarget=EnemyKind::Relay});
}

void Game::damageBatteryCarrier(Enemy& e,int slot,int damage) {
    auto& rack=e.battery;
    const Vec2 at=rack.bodyCentre(slot);
    const int lost=rack.damageCarrier(slot,damage);
    if(rack.carrierFlash[slot]>0.f && rack.alive(slot)) return;
    rack.carrierFlash[slot]=DroneImpactTime;
    const auto kind=!lost ? EventKind::ShieldDeflect : rack.alive(slot) ? EventKind::ShotImpact : EventKind::Destroy;
    events.push_back({.kind=kind,.pos=at,.impactTarget=EnemyKind::Relay});
}

bool Game::interceptDrone(Enemy& e,Vec2 start,Vec2 end) {
    const Vec2 step{end.x-start.x,end.y-start.y};
    const float length2=step.x*step.x+step.y*step.y;
    // Compare the near skins, not their projected centres. A carrier still
    // inside its bay cannot absorb a shot which already entered the boss.
    const auto contact=[&](Vec2 p,float r) {
        const Vec2 delta{start.x-p.x,start.y-p.y};
        const float c=delta.x*delta.x+delta.y*delta.y-r*r;
        if(c<=0.f) return 0.f;
        if(length2<.00001f) return 2.f;
        const float b=delta.x*step.x+delta.y*step.y, d=b*b-length2*c;
        if(b>=0.f || d<0.f) return 2.f;
        const float t=(-b-std::sqrt(d))/length2;
        return t<=1.f ? t : 2.f;
    };
    float first=e.hp>0 && overlaps(end,e.pos,e.radius+3.f) ? contact(e.pos,e.radius+3.f) : 2.f;
    const auto touches=[&](Vec2 centre,float radius) {
        const float t=contact(centre,radius+3.f);
        if(t>=first) return false;
        first=t;
        return true;
    };
    RelayFunnel* relay=nullptr;
    InstrumentSet* target=nullptr;
    int beat=-1,slot=-1;
    for(auto& f:e.funnels) if(f.vulnerable() && touches(f.bodyCentre(),RelayFunnel::Radius+2.f)) relay=&f;
    if(e.battery.deployed()) for(int i=0;i<e.battery.carriers();++i) {
        if(e.battery.alive(i) && touches(e.battery.bodyCentre(i),e.battery.radius())) { relay=nullptr; slot=i; }
    }
    for(auto* wing:{&e.instruments,&e.releasedInstruments}) {
        for(int b=0;b<int(wing->banks.size());++b) for(int i=0;i<3;++i) {
            const auto& c=wing->banks[b][i];
            if(c.visible && c.hp && touches(c.centre,c.radius)) { relay=nullptr; target=wing; beat=b; slot=i; }
        }
    }
    // Only shots enter this path. Bombs can clear the wing without spending
    // the bar's single interception opportunity.
    bool deploying=false, destroyed=false;
    if(target) {
        const auto& carrier=target->banks[beat][slot];
        deploying=carrier.travel<1.f;
        damageInstrument(*target,beat,slot,1);
        destroyed=carrier.hp==0;
    } else if(relay) {
        deploying=relay->mode==FunnelMode::Launching;
        damageFunnel(*relay,1);
        destroyed=relay->hp==0;
    } else if(slot>=0) {
        deploying=!e.battery.hasFiredFromFormation() && e.battery.carrierTravel()<1.f;
        damageBatteryCarrier(e,slot,1);
        destroyed=!e.battery.alive(slot);
    } else return false;
    if(destroyed && !phaseSeal.interception && drillIndex<0) {
        phaseSeal.interception=deploying ? 400 : 200;
        awardScore(phaseSeal.interception);
    }
    return true;
}
