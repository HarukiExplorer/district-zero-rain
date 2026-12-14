void Game::startRelayCourse() {
    startRun(1,true);
    training.enter(Lesson::Relay);
    training.course.started=true;
    player.pos={fieldWidth*.5f,RelayCourse::GateY};
    player.bombs=0;
    player.invulnerable=0.f;
    events.push_back({EventKind::MenuConfirm});
}

void Game::advanceRelayCourse(float dt,const Input& input) {
    using Course=RelayCourse;
    auto& drill=training.course;
    training.age+=dt;
    training.retry=std::max(0.f,training.retry-dt);
    drill.direct=std::max(0.f,drill.direct-dt);
    const bool pair=drill.banks[0].cleared;
    for(int i=0;i<int(drill.banks.size());++i) {
        if(!drill.needs(i)) continue;
        auto& bank=drill.banks[i];
        if(bank.rebuild>0.f) {
            bank.rebuild=std::max(0.f,bank.rebuild-dt);
            if(bank.rebuild>0.f) continue;
        }
        const auto id=std::uint32_t(i+1);
        if(std::any_of(enemies.begin(),enemies.end(),[id](const auto& e){return e.relayId==id;})) continue;
        const float x=Course::mount(i,fieldWidth);
        if(player.pos.y<Course::LaunchY+52.f && std::abs(player.pos.x-x)<52.f) continue;
        auto target=makeEnemy(EnemyKind::Relay,{x,-36.f},i,1,Difficulty::Normal);
        bank.returned=false;
        target.hp=target.maxHp=RelayWindow::PulseDamage*(pair?4:3);
        target.relayId=id;
        enemies.push_back(target);
    }
    for(auto& e:enemies) {
        const int i=Course::index(e.relayId);
        const auto path=Course::path(i,fieldWidth);
        e.age+=dt;
        const float u=std::min(e.age/Course::Inbound,1.f);
        const auto from=e.pos;
        e.pos={path.origin.x,std::lerp(e.origin.y,path.origin.y,u*(2.f-u))};
        e.flightVelocity={(e.pos.x-from.x)/dt,(e.pos.y-from.y)/dt};
        e.flash=std::max(0.f,e.flash-dt);
        e.impactSent=false;
        e.relayWindow.step(dt);
        if(e.age+.00001f<Course::due(i,e.volley)) continue;
        auto next=movingRound(path,Course::Radius);
        next.relayId=e.relayId;
        bullets.push_back(next);
        ++e.volley;
        events.push_back({.kind=EventKind::EnemyShot,.pos=e.pos,.enemyAttack=EnemyAttack::Ring,
                          .impactTarget=EnemyKind::Relay,.relayId=e.relayId});
    }

    // Let the combat simulation decide whether a signal made the round
    // trip. Direct kills are legal, but alone do not complete a bank.
    advanceFlight(dt,input);
    for(const auto& event:events) {
        if(!event.relayId || event.relayId>drill.banks.size()) continue;
        auto& bank=drill.banks[Course::index(event.relayId)];
        if(event.kind==EventKind::Graze) drill.grazed=true;
        if(event.kind==EventKind::RelayReturn) {
            ++drill.pulses;
            bank.returned=true;
        }
        if(event.kind==EventKind::Destroy) {
            bank.rebuild=1.6f;
            drill.direct=bank.rebuild;
        }
        if(event.kind==EventKind::RelayCut && event.boostedCut && bank.returned) {
            bank.cleared=true;
            drill.rounds+=event.value;
            drill.direct=0.f;
        }
    }
    if(drill.cuts()==3 && (drill.closing+=dt)>=Course::Salute) {
        training.enter(Lesson::Complete);
        finishPractice();
    }
}
