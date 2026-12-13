// Keep two recent starting points during real stage practice and pin just
// one of them when contact occurs. No recording of a campaign or a drill.
// The full game state, including moving devices and the random generator,
// is needed to let a different steering input change the outcome.
void Game::rememberPractice() {
    if(!canRestartPractice() || screen!=Screen::Playing || reentryLeft>0.f ||
       departure>0.f || arrival>0.f || finale>0.f || player.deathbombTime>0.f) return;
    auto& points=practiceMemory_;
    constexpr float interval=1.25f;
    if(points.recent && elapsed-points.recent->elapsed<interval-.0001f) return;

    // Don't copy the recorder's 55 arrays, nor retain a chain of older
    // checkpoints. Shared snapshots are immutable, even in copied games.
    auto film=std::exchange(review,{});
    auto state=std::make_shared<Game>(*this);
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
    const auto log=encounters;
    const auto preferences=settings;
    const auto savedSlot=intermission.slot;
    *this=*state;
    settings=preferences;
    intermission.slot=savedSlot;
    encounters=log;
    // Recording another take only appends to the journal or updates the same
    // exercise in place. Indices held by shots in flight are still valid.
    journal=std::move(learned);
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
