// Keep two short-lived checkpoints during stage practice and on the last
// life of a ranked flight. Only a finished defeat may open the latter.
// The full game state, including moving devices and the random generator,
// is needed to let a different steering input change the outcome.
void Game::rememberPractice() {
    if((practice ? !canRestartPractice() : player.lives!=1) || screen!=Screen::Playing || reentryLeft>0.f ||
       departure>0.f || arrival>0.f || finale>0.f || player.deathbombTime>0.f) return;
    auto& points=practiceMemory_;
    constexpr float interval=1.25f;
    if(points.recent && elapsed-points.recent->elapsed<interval-.0001f) return;

    // Don't copy the recorder's 55 arrays, nor retain a chain of older
    // checkpoints. Shared snapshots are immutable, even in copied games.
    auto film=std::exchange(review,{});
    // A retry already keeps the current record book. Do not copy the
    // three 90-second flight paths into every normal practice checkpoint.
    auto records=std::exchange(bests.express,{});
    auto state=std::make_shared<Game>(*this);
    bests.express=std::move(records);
    review=std::move(film);
    state->practiceMemory_={};
    state->events.clear();
    points.previous=std::move(points.recent);
    points.recent=std::move(state);
}

void Game::pinPractice(float contactTime) {
    auto& points=practiceMemory_;
    points.contact=points.previous ? points.previous : points.recent;
    points.lead=points.contact ? contactTime-points.contact->elapsed : 0.f;
}

void Game::retryContact(const Input& input) {
    const auto state=practiceMemory_.contact;
    const float lead=practiceMemory_.lead;
    auto film=std::move(review);
    auto learned=std::move(journal);
    auto sky=std::move(observatoryJournal);
    const auto heard=listening.records;
    const auto log=encounters;
    const auto preferences=settings;
    const auto savedSlot=intermission.slot;
    auto book=bests;
    bankFlight(book);
    *this=*state;
    // A defeat is a one-way transfer to the rehearsal deck. The copied
    // snapshot may itself be reused by R before a second contact happens.
    if(!practice) {
        practice=true;
        practiceSector=sector;
        if(midbossActive()) practicePlan={PracticeStart::Midboss,midbossPhase};
        else if(bossPhase>0) practicePlan={PracticeStart::Guardian,bossPhase};
        else practicePlan={};
        // Keep once-per-bar interception credit spent. Only the rehearsal's
        // own bars belong on the practice result sheet.
        const int intercepted=phaseSeal.interception;
        phaseSeal={};
        if(practicePlan.direct()) {
            phaseSeal.begin(stationBar(sector,practicePlan.interceptor(),practicePlan.firstBar));
            phaseSeal.interception=intercepted;
        }
    }
    bests=book;
    settings=preferences;
    intermission.slot=savedSlot;
    encounters=log;
    // Recording another take only appends to the journal or updates the same
    // exercise in place. Indices held by shots in flight are still valid.
    journal=std::move(learned);
    observatoryJournal=std::move(sky);
    listening.records=heard;
    review=std::move(film);
    review.close();
    review.cut();
    practiceMemory_.recent=practiceMemory_.contact=state;
    practiceMemory_.lead=lead;
    // Only a whole, unassisted health bar earns its clean-clear diamond.
    phaseSeal.eligible=false;
    startHeld_=input.start;
    advanceHeld_=input.advance;
    bombHeld_=input.bomb;
    events.push_back({EventKind::PracticeReturn,player.pos});
    beginReentry(true);
}

void Game::beginReentry(bool count) {
    pausedByDisconnect=false;
    screen=Screen::Playing;
    reentryLeft=count ? settings.reentryDuration() : 0.f;
    if(reentryLeft>0.f) events.push_back({EventKind::ReentryBeat,player.pos,3});
    else events.push_back({EventKind::Resume,player.pos});
}
