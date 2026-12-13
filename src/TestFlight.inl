void Game::startTestFlight() {
    const TestFlight::Selection origin{titleAction,training.lesson,practice,extra,practiceSector,practicePlan,express.selected()};
    startRun(1,true);
    testFlight.selection=origin;
    training.enter(Lesson::TestFlight);
    player.bombs=1;
    player.invulnerable=0.f;
    events.clear();
    events.push_back({EventKind::MenuConfirm});
}

void Game::leaveTestFlight() {
    const auto origin=testFlight.selection;
    resetFlight();
    screen=Screen::PilotSelect;
    titleAction=origin.title;
    training.lesson=origin.lesson;
    practice=origin.practice;
    practiceSector=origin.district;
    practicePlan=origin.plan;
    if(origin.express) express.step=ExpressRun::Step::Select;
    if(origin.extra) {
        extra=true;
        sector=ExtraSector;
        beforeExtra_=difficulty;
        difficulty=Difficulty::Ultimate;
    }
    events.push_back({EventKind::MenuBack});
}

void Game::advanceTestFlight(float dt,const Input& input) {
    auto& range=testFlight;
    range.age+=dt;
    range.salute=std::max(0.f,range.salute-dt);
    const bool complete=range.ready();
    if(player.bombs==0) {
        if(range.reload<=0.f) {
            ++range.bombs;
            range.reload=TestFlight::Reload;
        }
        range.reload=std::max(0.f,range.reload-dt);
        if(range.reload==0.f) player.bombs=1;
    }

    // Unarmed targets descend from the rim. A bomb or shot destroys one
    // normally. The projector never replaces it on top of a moving player.
    for(int i=0;i<3;++i) {
        auto& delay=range.rebuild[i];
        delay=std::max(0.f,delay-dt);
        if(delay>0.f || std::any_of(enemies.begin(),enemies.end(),[i](const Enemy& e){return e.variant==i;}))
            continue;
        const float x=TestFlight::column(fieldWidth,i);
        if(player.pos.y<210.f && std::abs(player.pos.x-x)<52.f) continue;
        auto target=makeEnemy(i==1?EnemyKind::Relay:EnemyKind::Lancer,{x,-36.f},i,1,Difficulty::Normal);
        target.maxHp=target.hp=i==1 ? 32 : 18;
        enemies.push_back(target);
    }
    for(auto& e:enemies) {
        e.age+=dt;
        const float u=std::min(1.f,e.age/.9f);
        const float destination=e.variant==1 ? 108.f : 154.f;
        const float old=e.pos.y;
        e.pos.y=std::lerp(e.origin.y,destination,u*(2.f-u));
        e.flightVelocity={0.f,(e.pos.y-old)/dt};
        e.flash=std::max(0.f,e.flash-dt);
    }

    // The emitters are fixed to the north rail, independent of the targets.
    // Stay in the centre for two beats to bank a volley. The rail remains
    // lit until the third pair has left, then moves only after the tail exits.
    if(range.released<TestFlight::Pairs && range.age+.00001f>=range.due(range.released)) {
        for(const int side:{-1,1}) {
            const float x=range.outlet(fieldWidth,side);
            bullets.push_back({{x,0.f},{0.f,TestFlight::Speed},BulletKind::Orb,TestFlight::Radius});
        }
        ++range.released;
        events.push_back({.kind=EventKind::EnemyShot,.pos={range.centre(fieldWidth),0.f},.enemyAttack=EnemyAttack::Curtain});
    }
    if(range.age>=range.cycle(FieldHeight)) {
        range.age=0.f;
        range.released=0;
        range.lane=(range.lane+1)%int(TestFlight::Route.size());
        events.push_back({EventKind::CurtainWarning,{range.centre(fieldWidth),0.f}});
    }
    advanceFlight(dt,input);
    if(!complete && range.ready()) {
        range.salute=1.8f;
        events.push_back({EventKind::MenuConfirm});
    }
}
