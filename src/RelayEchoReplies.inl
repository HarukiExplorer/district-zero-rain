namespace neon {

// The previous receiver rows form one three-station array. The two ends call
// in order; the last memory card brings out the centre to answer both ends.
inline Vec2 SignaturePlan::relayStation(int beat) const {
    const Vec2 lead=beat==0 ? focus : echoTarget(beat==1 ? 1 : 0);
    const float sign=focus.y<height*.5f ? -1.f : 1.f;
    const float run=std::min(131.f,sign>0.f ? focus.y-4.f : height-focus.y-4.f);
    return {lead.x,focus.y-sign*run};
}

inline BarragePath SignaturePlan::relayReply(int beat,int ray) const {
    const int voices=relayVoices(), chord=ray/voices, voice=ray%voices;
    const float inward=focus.x<width*.5f ? 1.f : -1.f;
    const auto source=relayStation(beat);
    const auto former=beat ? echoTarget(beat-1) : focus;
    const auto door=echoTarget(beat);
    const auto tuning=difficultyTuning(difficulty);
    const float half=38.f*tuning.gateWidth;
    const float side=voice<voices/2 ? -1.f : 1.f;
    const float rung=float(voice%(voices/2))/float(voices/2-1);
    const float lane=float(voice)/float(voices-1);
    // The first chord opens into a scalloped fan behind the pilot, the
    // second curls back the other way, and the third divides around the
    // announced receiver. All are time-aligned to the same listening row.
    const float targetX=beat<2 ? former.x-inward*(9.f+lane*(54.f+4.f*int(difficulty)))
                              : door.x+inward*side*(half+12.f+42.f*rung);
    const float bend=beat==0 ? -inward : beat==1 ? inward : inward*side;
    const float hold=(beat==0 ? .045f : beat==1 ? .095f : .19f)+chord*relayAnswerSpacing()+
                     (beat==2 ? .036f*rung : .065f*(beat==0 ? lane : 1.f-lane));
    const float arrival=.54f/tuning.bulletSpeed;
    const float bow=bend*(beat==2 ? 22.f+11.f*rung : 23.f*std::sin(3.14159265f*lane));
    return {source,{(targetX-source.x+4.f*bow)/arrival,(door.y-source.y)/arrival},
            {-8.f*bow/(arrival*arrival),0.f},arrival,
            beat==2 ? BulletKind::Needle : chord%2 ? BulletKind::Diamond : BulletKind::Orb,0.f,hold};
}

} // namespace neon
