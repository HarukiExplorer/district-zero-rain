// Draw the boss instruments outside the simulation's scissor. Even the first
// few frames of a volley entering from the top remain at full contrast.
void Presentation::Impl::encounterRail(const Game& g,const FlightLayout& view,const Enemy* boss,float visibility) {
    const auto rail=view.encounterRail();
    if(visibility<=0.f || rail.height<=0.f || g.screen==Screen::Dialogue) return;
    originX=rail.x; originY=rail.y; zoom=rail.height/FlightLayout::RailHeight;
    const auto start=quads.size();
    const int sector=std::clamp(g.sector,1,ExtraSector);
    const auto& guardian=bossFor(sector);
    constexpr float label=55.f,left=112.f,track=286.f,midpoint=left+track*.5f;
    const auto nameplate=[&](const DistrictBoss& target,float alpha) {
        const auto name=std::string(target.hull(language))+tr("・"," / ")+std::string(target.pilot(language));
        const float measured=japanese?float(japanese->MeasureString(name).x):0.f;
        const float size=std::min(14.f,32.f*98.f/std::max(1.f,measured));
        text(name,label,10.f+.34f*size,size,Ivory,Type::Japanese,.5f,alpha);
    };
    if(g.drillIndex>=0) {
        const auto& take=g.practiceJournal()[g.drillIndex];
        const auto& contact=take.midboss()?midbossFor(sector):guardian;
        consolePlate(Finish::Glass,{0.f,0.f,FieldWidth,19.f},1.f,0xffffff,2.6f);
        nameplate(contact,1.f);
        rect(left,9,43,1,contact.accent,.57f);
        fitted(tr("連続回避","Clean streak"),162,14,98,13,Ice);
        drillMarks(299,9.5f,5.8f,g.drillStreak,g.drillStreak?std::sin(Pi*ease(1.f-g.drillResetIn/.85f)):0.f);
        rect(333,9,39,1,contact.accent,.57f);
        if(g.drillResetIn>0.f) {
            const bool gold=g.drillStreak==TechniqueTake::CleanGoal;
            const auto result=g.player.lives<3?tr("再挑戦","Retry"):!g.drillStreak?tr("通過","Clear"):
                              gold?tr("三連回避","Triple clear"):tr("回避成功","Perfect");
            fitted(result,473,15,95,14,g.player.lives<3?Red:gold?Gold:Teal,Type::Japanese,1);
        }
        else code("P"+digits(take.phase)+"   LOOP",473,14,13,Teal,1);
        fadeSpritesFrom(start,visibility);
        return;
    }
    const auto midDown=std::find_if(effects.rbegin(),effects.rend(),[](const FlightEffect& e){
        return e.type==EventKind::MidbossDown;
    });
    auto award=std::find_if(effects.rbegin(),effects.rend(),[](const FlightEffect& e){ return e.type==EventKind::PhaseDecoded; });
    const bool midboss=boss ? boss->kind==EnemyKind::Midboss :
                       g.bossPhase==0 && (midDown!=effects.rend() || (award!=effects.rend() && award->target==EnemyKind::Midboss));
    const auto& contact=midboss?midbossFor(sector):guardian;
    if(award!=effects.rend() && (award->target==EnemyKind::Midboss)!=midboss) award=effects.rend();
    const int currentPhase=midboss ? (g.midbossPhase>0?g.midbossPhase:contact.phases) : g.bossPhase;
    const float ending=midboss && midDown!=effects.rend()?BossFinale-midDown->age:g.finale;
    const auto gauge=bossHealthBar(currentPhase,boss?boss->hp:0,
                                   boss?boss->maxHp:1,g.phaseBreak,ending,
                                   g.practicePlan.firstBar);
    // The name and the brief score receipt trade places without changing
    // the length of the life gauge, its midpoint, or the phase counter.
    float receipt=0.f;
    int points=0;
    const bool hasAward=award!=effects.rend();
    if(hasAward) {
        receipt=ease(award->age/.10f)*ease((award->duration-award->age)/.22f);
        points=award->value;
    } else if(boss && gauge.opacity>0.f && g.phaseSeal.interception) {
        const auto cut=std::find_if(effects.rbegin(),effects.rend(),[&](const FlightEffect& e) {
            return e.droneBreak && e.value==g.phaseSeal.interception && e.droneBreak->midboss==midboss;
        });
        if(cut!=effects.rend()) {
            receipt=gauge.opacity*ease(cut->age/.08f)*ease((cut->duration-cut->age)/.20f);
            points=cut->value;
        }
    }
    if((boss || ending>0.f) && gauge.opacity>0.f) {
        const auto first=quads.size();
        consolePlate(Finish::Glass,{0.f,0.f,FieldWidth,19.f},1.f,0xffffff,2.6f);
        nameplate(contact,1.f-ease(receipt*2.f));
        const bool whole=gauge.phase==currentPhase && ending<=0.f ? g.phaseSeal.eligible : hasAward;
        sealMark(412,9.6f,5.1f,whole,ArcBlue);
        code("P"+digits(gauge.phase)+"/"+digits(contact.phases),473,14,12.5f,contact.accent,1);
        const float filled=track*gauge.fill;
        // Keep the phase key fixed while the wick recedes under the glass.
        rect(left-2,4,track+4,7,0x8c6540);
        rect(left,5,track,5,0x283640);
        if(boss) {
            const float damage=track*damageTrace.update(boss->kind,currentPhase,gauge.fill,g.elapsed,
                                                      g.phaseBreak>0.f || ending>0.f);
            if(damage>.2f) {
                rect(left+filled,5,damage,5,Vermilion,.52f);
                rect(left+filled,9,damage,1,Gold,.88f);
            }
        }
        if(filled>0.f) {
            const float lower=std::min(filled,track*.5f);
            rect(left,5,lower,5,contact.accent);
            if(filled>lower) rect(left+lower,5,filled-lower,5,Ivory);
            rect(left,5,filled,1,0xffffff,.31f);
            const float edge=std::min(2.f,filled);
            rect(left+filled-edge,5,edge,5,Paper,.9f);
        }
        rect(midpoint-1.8f,4,3.6f,7,Ink);
        rect(midpoint-.6f,4,1.2f,7,Champagne);
        shape(art::Solid,midpoint,3.7f,3.9f,3.9f,Champagne,1.f,Pi*.25f);
        const float pitch=track/contact.phases;
        for(int i=1;i<=contact.phases;++i) {
            const int color=i<gauge.phase?0x37404b:i==gauge.phase?Paper:contact.accent;
            rect(left+(i-1)*pitch,13,pitch-2,2.f,color,i>gauge.phase?.48f:.88f);
        }
        fadeSpritesFrom(first,gauge.opacity);
    }
    const float light=ease((receipt-.44f)/.56f);
    if(light>0.f) {
        if(!hasAward) interceptMark(label,9.5f,points,22.f+6.f*light,3.7f,light);
        text("+"+digits(points),label,14,13,hasAward?ArcBlue:points==400?Gold:Teal,Type::Mono,.5f,light);
    }
    fadeSpritesFrom(start,visibility);
}
