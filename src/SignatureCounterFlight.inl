namespace {
// Prefer the gun's own bearing. Try adjacent headings when the hull, a
// shutter or a returning round still occupies that side of the old refuge.
Vec2 counterExit(const SignaturePlan& p,int sector,int pulse,Vec2 start,const Enemy& hull,
                 const std::vector<EnemyBullet>& rounds,float drift,float length,
                 Vec2 arrival={},float maxReturn=1.e6f) {
    constexpr float tau=6.2831853f;
    const int bearing=(int(p.kind)*3+sector+p.phase+pulse*3)*p.side;
    float best=-1.e9f; Vec2 exit=start;
    for(int turn:{0,1,-1,2,-2,3,-3,4}) {
        const float a=(bearing+turn)*tau/8.f;
        const Vec2 end{std::clamp(start.x+length*std::cos(a),11.f,std::max(11.f,p.width-11.f)),
                       std::clamp(start.y+length*std::sin(a),14.f,p.height-15.f)};
        const float walk=SignatureCounter::distance(end,start);
        if(walk<length*.8f || SignatureCounter::distance(end,arrival)>maxReturn) continue;
        float room=100.f;
        const auto position=[&](float time) {
            const float f=std::clamp((time-.24f)*PlayerFocusSpeed/walk,0.f,1.f);
            return Vec2{std::lerp(start.x,end.x,f),std::lerp(start.y,end.y,f)};
        };
        for(int sample=1;sample<=18 && room>=6.f;++sample) {
            const float time=sample*.08f;
            const Vec2 pos=position(time);
            const Vec2 hullAt=hull.kind==EnemyKind::Midboss ? interceptionPosition(hull.age+time,sector,p.width) :
                Vec2{p.width*(.5f+.12f*std::sin(drift+time*guardianDriftRate(p.width))),
                     std::min(BossHoverY,hull.pos.y+time*BossEntrySpeed)};
            room=std::min(room,SignatureCounter::distance(pos,hullAt)-hull.radius-9.f);
            for(const auto& b:rounds) {
                const float begin=std::max(time-.08f,b.holdTime);
                const float endTime=b.extinguishAtBend ? std::min(time,b.holdTime+b.curveTime) : time;
                if(endTime<=begin) continue;
                const BarragePath path{b.pos,b.velocity,b.acceleration,b.curveTime,b.kind,b.turnRate,b.holdTime,b.turnAspect};
                // A sidewall can cross a whole corridor in one sample.
                // Test the relative swept segment, including delayed launch.
                const auto pilotA=position(begin), pilotB=position(endTime);
                const auto a=path.pointAt(begin), z=path.pointAt(endTime);
                const float x=a.x-pilotA.x,y=a.y-pilotA.y;
                const float dx=z.x-pilotB.x-x,dy=z.y-pilotB.y-y;
                const float t=std::clamp(-(x*dx+y*dy)/std::max(.0001f,dx*dx+dy*dy),0.f,1.f);
                room=std::min(room,std::hypot(x+t*dx,y+t*dy)-b.radius);
                if(room<6.f) break;
            }
        }
        const float score=std::min(room,20.f)-std::abs(turn)*.3f;
        if(score>best) { best=score; exit=end; }
        if(room>=20.f) break;
    }
    return best>=6.f ? exit : start;
}
} // namespace

void Game::cueCounter(Enemy& e,const SignaturePlan& p,int beat,float seconds) {
    if(!p.mobileCounter || p.kind==BossSignature::None || fieldWidth<46.f ||
       (p.liveAmmunition && p.kind==BossSignature::BinaryStar)) return;
    // Ordered cards get the screen to themselves. The guns join the recall
    // once the last required direction has already been shown.
    if(!e.aperture.active() && beat>=std::max(0,p.orderedPreviewCount()-1))
        e.aperture.arm(p,sector,beat,std::max(.64f,seconds));
    const bool entrance=beat==0;
    const auto from=entrance ? player.pos : p.refugePoint(beat-1);
    Vec2 exit=p.refugePoint(beat);
    const float separation=SignatureCounter::distance(from,exit);
    // Double receivers, shelter and the pump ride ask the pilot to hold.
    if(!entrance && (separation<16.f || (p.kind==BossSignature::Maelstrom && beat==1))) return;
    bool temporary=false;
    float hold=0.f;
    if(!entrance) {
        // Sample the same release latch as the solid refuge bracket. Some
        // instruments must be held for up to .72s after their previous beat.
        for(int tick=1;tick<=32 && p.markedOpeningBeat(beat,hold/seconds)!=beat;++tick)
            hold=seconds*tick/32.f;
        if(p.kind==BossSignature::RelayEcho) {
            const auto ray=p.path(beat-1,0);
            const float travel=(SignatureCounter::distance(p.echoTarget(beat-1),ray.origin)-17.f)/
                               std::hypot(ray.velocity.x,ray.velocity.y);
            hold=std::max(hold,travel-(beat==1?.12f:0.f));
        }
    }
    float lead=entrance ? std::max(.30f,.68f*seconds) : seconds-.125f;
    if(entrance && p.orderedPreviewCount()) {
        return; // Complete the memory cards before presenting any live counter.
    } else if(entrance && separation<30.f) {
        const float travel=std::clamp((seconds-.62f)*PlayerFocusSpeed*.38f,17.f,42.f);
        lead=.25f+travel/PlayerFocusSpeed;
        const float walkBack=(seconds-lead-SignatureCounter::tail-.04f)*PlayerFocusSpeed;
        if(walkBack<15.f) return;
        exit=counterExit(p,sector,0,from,e,bullets,bossDriftPhase_,travel,p.refugePoint(0),walkBack);
        temporary=true;
    }
    e.counter.arm(p,sector,beat,from,exit,lead,temporary);
    if(e.counter.active()) {
        // A focused pilot can read for fifteen frames at the release latch
        // and still fly past the last live tooth with collision clearance.
        const float reachable=(lead+.065f-hold-.27f)*PlayerFocusSpeed-8.f;
        if(reachable<5.f) e.counter={};
        else e.counter.span=std::min(e.counter.span,reachable);
    }
}

void Game::updateCounter(Enemy& e,float dt) {
    auto& field=e.aperture;
    if(field.active()) {
        field.age+=dt;
        if(!field.fired && field.age>=field.windup) {
            field.fired=true;
            if(drillIndex<0 && e.tell.signature.kind==field.kind) recordFiringTake(field.kind);
            for(int edge=0;edge<4;++edge) for(int port=0;port<field.edgeCount(edge);++port) {
                auto b=movingRound(field.path(edge,port),SignatureAperture::bulletRadius);
                b.guardianRound=true; b.fieldRound=true; b.signature=field.kind; b.concealUntilRelease=true;
                b.trainingVolley=drillIndex>=0 ? -1 : firingTake_;
                bullets.push_back(b);
            }
        }
        if(field.age>=field.windup+field.duration()) field={};
    }
    if(e.counter.active()) {
        auto& s=e.counter;
        s.age+=dt;
        if(!s.fired && s.age>=s.windup) {
            s.fired=true;
            if(drillIndex<0 && e.tell.signature.kind==s.kind) recordFiringTake(s.kind);
            for(int i=0;i<s.count();++i) {
                const auto path=s.path(i);
                auto b=movingRound(path,3.5f);
                b.guardianRound=true; b.signature=s.kind; b.concealUntilRelease=true;
                b.rimRound=s.flowing;
                b.trainingVolley=drillIndex>=0 ? -1 : firingTake_;
                bullets.push_back(b);
            }
            events.push_back({.kind=EventKind::CounterShot,.pos=s.lock,.value=sector,.impactTarget=e.kind,
                              .signature=s.kind,.beat=s.beat,.bossPhase=phaseOf(e.kind)});
        }
        if(s.age>=s.windup+s.releaseTail()) s={};
    }
    if(e.partingScore.kind==BossSignature::None) return;
    e.partingWait-=dt;
    if(e.partingWait>0.f || e.counter.active()) return;
    const auto& p=e.partingScore;
    if(e.partingStep>=(p.beats<=2 || sector==ExtraSector ? 2 : 1)) {
        if(e.aperture.active()) return;
        e.partingScore={};
        e.shotTimer=std::max(e.shotTimer,warningTime(difficulty,e.kind,sector,phaseOf(e.kind),e.volley,true));
        return;
    }
    // If a late train or an outward wave is still grazing the station, let
    // it pass and shorten the handoff to stay within that narrow corridor.
    const float distance=(42.f+3.5f*int(difficulty)+(sector==ExtraSector ? 8.f : 0.f))*
                         (e.partingRetries>=3 ? .63f : 1.f);
    const float lead=.76f+.035f*(4-int(difficulty));
    SignatureAperture closing;
    closing.arm(p,sector,p.beats-1,lead,true);
    const bool withinCourse=!closing.active() || closing.contains(player.pos,12.f) || e.aperture.contains(player.pos,12.f);
    const Vec2 lock=withinCourse ? player.pos : p.refugePoint(p.beats-1);
    const auto exit=counterExit(p,sector,p.beats+e.partingStep,lock,e,bullets,bossDriftPhase_,distance);
    if(SignatureCounter::distance(lock,exit)<16.f) {
        if(++e.partingRetries>=6) {
            ++e.partingStep;
            e.partingRetries=0;
        }
        e.partingWait=.24f;
        return;
    }
    e.partingRetries=0;
    e.counter.arm(p,sector,p.beats+e.partingStep,lock,exit,lead);
    if(e.counter.active() && (!e.aperture.active() || e.aperture.fired)) {
        if(closing.active()) closing.protectHandoff(lock,exit);
        e.aperture=closing;
    }
    ++e.partingStep;
}
