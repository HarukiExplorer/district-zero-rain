void Game::startExpress() {
    // Reuse the isolated practice field, including the real pilots and
    // scoring, without writing into story, difficulty or district records.
    startRun(2,true);
    express.step=ExpressRun::Step::Flying;
    express.previousRank=difficulty;
    express.record=bests.express.best(pilot);
    difficulty=Difficulty::Hard;
    express.result.line.marks.reserve(ExpressTrace::Count);
    express.result.line.sample(0.,player.pos,0,false);
    player.power=3;
    player.invulnerable=1.35f;
    nextFormation_=.45f;
    events.clear();
    events.push_back({EventKind::Start,player.pos});
}

void Game::advanceExpress(float dt,const Input& input) {
    auto& r=express;
    if(r.clock+.000001<(r.finished+1)*ExpressRun::Sector) {
        if(r.clock+.000001>=nextFormation_ && nextFormation_<87.f) spawnFormation();
        sectorTime+=dt;
        advanceFlight(dt,input);
        r.recovery=std::max(0.f,r.recovery-dt);
        r.receipt=std::max(0.f,r.receipt-dt);
        r.lapFlash=std::max(0.f,r.lapFlash-dt);
        if(!player.deathbombTime && r.available()) {
            const Vec2 ticket=r.path(r.progress(),fieldWidth);
            if(overlaps(player.pos,ticket,ExpressRun::Radius)) {
                const int band=r.tier();
                r.stampedAt=ticket;
                awardScore(r.collect());
                events.push_back({EventKind::TicketStamped,ticket,band});
            }
        }
        const int i=r.index();
        r.clock=std::min(r.clock+dt,double(ExpressRun::Duration));
        if(!r.stamps[i] && r.clock>=i*double(ExpressRun::Interval)+double(ExpressRun::Entry+ExpressRun::Travel)) {
            r.stamps[i]=-1;
            r.chain=0;
        }
    }
    // The last frame of a leg can open a deathbomb window. Resolve that
    // before awarding a clean split, even if the clock is already at zero.
    const auto sample=[&]() {
        r.result.line.sample(r.clock,player.pos,player.score,r.recovery>0.f);
    };
    if(player.deathbombTime>0.f || r.clock+.000001<(r.finished+1)*ExpressRun::Sector) {
        sample();
        return;
    }
    const int leg=r.finished++;
    if(!r.hits[leg]) awardScore(ExpressRun::CleanBonus);
    if(r.finished==3) closePickupField();
    r.result.splits[leg]=player.score;
    r.result.grazes=player.grazes;
    sample();
    r.lapFlash=1.9f;
    events.push_back({EventKind::ExpressSplit,player.pos,r.finished});
    if(r.finished<3) return;

    r.step=ExpressRun::Step::Arrived;
    bests.express.credit(pilot,r.result);
    departure=DepartureDuration;
    departureStartY_=player.pos.y;
    player.firing=player.focused=false;
    shots.clear();
    bullets.clear();
    enemies.clear();
    bombsInFlight.clear();
}
