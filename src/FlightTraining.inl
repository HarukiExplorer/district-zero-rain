void Game::startTraining() {
    startRun(1,true);
    training.enter(Lesson::Receiver);
    signal.kind=SignalKind::Carriage;
    signal.pos={fieldWidth*.32f,472.f};
    player.bombs=0;
    player.invulnerable=0.f;
}

void Game::repeatGate() {
    training.enter(training.lesson);
    training.retry=.92f;
    player.pos={fieldWidth*.5f,550.f};
    player.invulnerable=.55f;
    player.bombs=training.lesson==Lesson::Bomb ? 1 : 0;
    player.deathbombTime=0.f;
    shots.clear();
    bombsInFlight.clear();
    bombFlash=0.f;
}

void Game::advanceTraining(float dt,const Input& input) {
    // The training flight stays over the opening street. It has no formation
    // clock, story signals, timed exits or entries in the technique journal.
    auto& lesson=training;
    sectorTime=std::min(4.f,elapsed);
    if(lesson.returning()) {
        advanceRelayCourse(dt,input);
        return;
    }
    if(lesson.testing()) {
        advanceTestFlight(dt,input);
        return;
    }
    lesson.age+=dt;
    if(lesson.lesson==Lesson::Target && !enemies.empty()) {
        auto& e=enemies.front();
        e.age+=dt;
        const float u=std::min(1.f,e.age/1.15f);
        const float previous=e.pos.y;
        e.pos.y=std::lerp(e.origin.y,144.f,u*(2.f-u));
        e.flightVelocity={0.f,(e.pos.y-previous)/dt};
        e.flash=std::max(0.f,e.flash-dt);
    }
    // Give the two rows different speeds so the pilot has to stay in the gap.
    // The lamp spacing and launch points use the same emitter as the campaign.
    if(lesson.warning() && lesson.age>=lesson.lead()) {
        AttackTell tell;
        tell.gateX=lesson.gateX;
        tell.gateHalfWidth=lesson.halfGap();
        tell.speed=lesson.speed();
        tell.kind=BulletKind::Diamond;
        tell.curtainRows=2;
        fireCurtain(tell);
        lesson.releasedAt=lesson.age;
        events.push_back({.kind=EventKind::EnemyShot,.pos={fieldWidth*.5f,0.f},.enemyAttack=EnemyAttack::Curtain});
    }
    advanceFlight(dt,input);
    const auto warn=[&]() {
        events.push_back({EventKind::CurtainWarning,{lesson.gateX,0.f}});
    };
    if(lesson.retry>0.f) {
        lesson.retry=std::max(0.f,lesson.retry-dt);
        if(lesson.retry==0.f) {
            lesson.age=0.f;
            warn();
        }
        return;
    }
    switch(lesson.lesson) {
    case Lesson::Receiver:
        if(!signalReceived_) tuneSignal(dt);
        else if((signal.confirmed-=dt)<=.65f) {
            signal={};
            lesson.enter(Lesson::Target);
            enemies.push_back(makeEnemy(EnemyKind::Relay,{fieldWidth*.62f,-34.f},0,1,Difficulty::Normal));
        }
        break;
    case Lesson::Target:
        if(enemies.empty()) lesson.enter(Lesson::Pickup);
        break;
    case Lesson::Pickup:
        if(player.power>1) {
            lesson.enter(Lesson::Gate);
            // Choose the far side once. The opening never follows a moving pilot.
            lesson.gateX=fieldWidth*(player.pos.x<fieldWidth*.5f?.72f:.28f);
            warn();
        } else if(pickups.empty()) {
            // A missed supply gets another pass from a visible carrier.
            lesson.enter(Lesson::Target);
            enemies.push_back(makeEnemy(EnemyKind::Relay,{fieldWidth*.62f,-34.f},0,1,Difficulty::Normal));
        }
        break;
    case Lesson::Gate:
        if(lesson.releasedAt<0.f) break;
        if(!bullets.empty()) {
            if(bullets.front().pos.y>=player.pos.y && std::abs(player.pos.x-lesson.gateX)<lesson.halfGap())
                lesson.crossed=true;
        } else if(!lesson.crossed) {
            repeatGate();
        } else {
            events.push_back({EventKind::MenuConfirm});
            if(++lesson.passed==1) {
                lesson.enter(Lesson::Gate);
                lesson.gateX=fieldWidth-lesson.gateX;
            } else {
                lesson.enter(Lesson::Bomb);
                player.bombs=1;
                lesson.gateX=fieldWidth*.5f;
            }
            warn();
        }
        break;
    case Lesson::Bomb:
        if(lesson.releasedAt<0.f) break;
        if(!lesson.usedBomb && player.bombs==0) {
            lesson.usedBomb=true;
        }
        if(!lesson.usedBomb && bullets.empty()) repeatGate();
        else if(lesson.usedBomb && bullets.empty() && bombsInFlight.empty()) {
            lesson.enter(Lesson::Complete);
            finishPractice();
        }
        break;
    default: break;
    }
}
