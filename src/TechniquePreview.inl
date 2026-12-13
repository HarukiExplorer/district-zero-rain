// The district itinerary has no role in a repeating drill. Put the opposing
// pilot and the two streaks there, leaving the full playfield unobstructed.
void Presentation::Impl::drillMarks(float x,float y,float r,int count,float pulse) {
    const int ink=count==TechniqueTake::CleanGoal?Gold:Teal;
    for(int i=0;i<TechniqueTake::CleanGoal;++i) {
        const float cx=x+r*3.25f*(i-1);
        const float shine=i==count-1?pulse:0.f;
        if(i<count) {
            shape(art::Halo,cx,y,r*5,r*5,ink,.21f+.4f*shine);
            sealMark(cx,y,r*(1.f+.23f*shine),true,ink);
        } else {
            for(int side:{-1,1}) {
                line(cx,y-r,cx+side*r,y,1.15f,Ice,.47f);
                line(cx+side*r,y,cx,y+r,1.15f,Ice,.47f);
            }
        }
    }
}

void Presentation::Impl::drillCard(const Game& g,float x,float w) {
    const auto& take=g.practiceJournal()[g.drillIndex];
    const auto& target=take.midboss()?midbossFor(take.sector):bossFor(take.sector);
    const int district=take.sector-1;
    constexpr float top=222.f,h=110.f;
    code("PATTERN",x,208,14,Teal);
    code((take.midboss()?"MID  P":"BOSS  P")+digits(take.phase,2),x+w,208,14,target.accent,1);
    rect(x,top,w,h,Ink,.94f);
    cover(districtArt(district).horizon,x,top,w,h,.58f,.68f,1.32f,.57f);
    auto face=artwork(take.midboss()?midbossPilots[district]:enemyPilots[district]);
    if(face.texture.IsValid()) {
        // Crop shoulders and sky consistently at every panel width.
        // The two observatory paintings have tighter source framing.
        constexpr std::array headX{.46f,.49f,.49f,.46f,.47f,.49f};
        constexpr std::array midX{.49f,.44f,.53f,.54f,.48f,.50f};
        const float fraction=(district==5?(take.midboss()?.304f:.265f):.218f)*
                             (1.f+.16f*std::clamp((230.f-w)/60.f,0.f,1.f));
        const float available=std::min(w*.56f,172.f);
        const int sw=face.area.right;
        const int sh=std::max(1,int(face.area.bottom*fraction));
        const float scale=(h-5.f)/float(sh);
        const int pixels=std::min(sw,int(available/scale));
        const int centre=int(sw*(take.midboss()?midX:headX)[district]);
        const int u=std::clamp(centre-pixels/2,0,sw-pixels);
        face.area={u,0,u+pixels,sh};
        image(face,x+w-available*.5f,top+h*.5f+2.5f,pixels*scale,h-5.f);
    }
    shape(art::FadeX,x+w*.34f,top+h*.5f,w*.68f,h,Ink,.96f);
    stroke(x,top,w,h,target.accent,.69f);
    code(g.extra?"EXTRA":std::string(w<226.f?"D / ":"DISTRICT  /  ")+digits(take.sector,2),x+10,top+24,11,target.accent);
    fitted(target.pilot(language),x+10,top+67,w*.46f,23,Paper,Type::Display);
    fitted(target.hull(language),x+10,top+93,w*.46f,14,Ice);
    fitted(take.name(language),x,366,w,23,Paper,Type::Display);
    const float r=std::min(8.f,w/24.f);
    const float cx=x+w-4.4f*r;
    const float blink=g.drillStreak?std::sin(Pi*ease(1.f-g.drillResetIn/.85f)):0.f;
    fitted(tr("連続回避","Clean streak"),x,404,w-r*9.5f,17,Teal);
    drillMarks(cx,398,r,g.drillStreak,blink);
    fitted(tr("最高記録","Best streak"),x,438,w-r*9.5f,16,g.drillRecord?Gold:Ice);
    drillMarks(cx,432,r,take.perfectRun,g.drillRecord?blink:0.f);
    rect(x,454,w,1,Ice,.25f);
}

// Reuse the exact field geometry. Scissor the miniature before restoring
// the menu so departing bullets never pass through the row being selected.
void Presentation::Impl::patternSample(const Game& menu,const TechniqueTake& take,const MenuButton& b,float dt) {
    const bool slow=menu.studyingTechnique;
    const auto& g=techniquePreview.update(take,dt,slow,menu.studyPaused,menu.studyStep);
    const auto& contact=take.midboss()?midbossFor(g.sector):bossFor(g.sector);
    const bool hot=!slow && hover==MenuCommand::StudyTechnique;
    const int accent=hot?Teal:contact.accent;
    const float left=b.x,top=b.y,right=b.x+b.width,bottom=b.y+b.height;
    const float cx=left+b.width*.5f;
    const auto& boss=g.enemies.front();
    const bool launched=boss.volley!=take.volley;
    const bool ready=g.drillResetIn>0;
    const auto& tell=boss.tell;
    const float countdown=tell.pattern==AttackPattern::Signature ? tell.progress : 0.f;
    const int beats=std::max(1,take.beats);
    const int done=launched ? (boss.sequence.kind==BossSignature::None?beats:boss.nextBeat) : 0;

    rect(left-13,top-49,b.width+26,b.height+(slow?57.f:110.f),Ink,.93f);
    rect(left-13,top-49,3,31,accent);
    fitted(take.name(language),left,top-15,b.width-102,26,Paper,Type::Display);
    if(menu.studyPaused) code(digits(techniquePreview.frame(),3)+"  F",right,top-17,14,Gold,1.f);
    else code(slow?"1/2  SPEED":"PREVIEW",right,top-17,14,accent,1.f);
    cover(districtArt(g.sector-1).floor,left,top,b.width,b.height,.5f,.5f);
    rect(left,top,b.width,b.height,Ink,std::min(.78f,.34f+menu.settings.shade()));
    flush();

    const auto priorCamera=camera;
    const float oldX=originX,oldY=originY,scale=zoom;
    const FlightRect frame{originX+left*zoom,originY+top*zoom,b.width*zoom,b.height*zoom};
    originX=frame.x; originY=frame.y; zoom=frame.height/FieldHeight;
    const float menuClock=clock;
    clock=g.elapsed;
    camera={};
    enemyFormation(g,false,false,menu.settings.glow());
    // This is a reference, not a safe spot. Let rounds pass over the ghost.
    const auto point=g.player.pos;
    fighter(g.pilot,point.x,point.y,.96f,.49f);
    shape(art::Ring,point.x,point.y,24,24,Teal,.78f);
    shape(art::Disc,point.x,point.y,5,5,Paper,.95f);
    enemyBullets(g);
    flush(&frame);
    clock=menuClock;
    camera=priorCamera;
    originX=oldX; originY=oldY; zoom=scale;

    stroke(left,top,b.width,b.height,Ice,hot?.86f:.43f);
    for(float side:{-1.f,1.f}) {
        const float x=cx+side*b.width*.5f;
        rect(x-1,top-1,2,22,accent);
        rect(x-1,bottom-21,2,22,accent);
    }
    // The thin fuse fills to the first release. Each beat then lights
    // one segment outside the field so it cannot be taken for a safe gap.
    const float pitch=(b.width+3.f)/float(beats);
    for(int i=0;i<beats;++i) {
        const float x=left+pitch*i;
        rect(x,bottom+3,pitch-3,3,accent,i<done?.96f:.27f);
        if(!launched) {
            const float fill=std::clamp(countdown*beats-i,0.f,1.f);
            if(fill>0.f) rect(x,bottom+3,(pitch-3)*fill,3,Paper,.93f);
        }
    }
    if(!slow) {
        code(contact.callsign,left,bottom+29,15,accent);
        code("P"+digits(take.phase)+"   /   "+std::string(take.rankName()),right,bottom+29,14,Ice,1.f);
        const auto& pilot=pilotInfo(take.pilot,language);
        code(std::string(pilot.callsign)+"  /  PWR "+digits(take.power),left,bottom+50,13,Ice);
        code(ready?"RESET":launched?"LIVE":"CUE",right,bottom+50,13,ready?Muted:launched?Gold:Teal,1.f);
    }
}

void Presentation::Impl::studyPattern(const Game& g,bool compact,float dt) {
    const auto layout=patternStudyLayout(compact);
    const auto& entry=g.practiceJournal()[g.techniqueAt(g.techniqueCursor)];
    patternSample(g,entry,layout.field,dt);
    const auto arrow=[&](const MenuButton& b,MenuCommand action,float side,bool enabled) {
        const bool hot=enabled && hover==action;
        rect(b.x,b.y,b.width,b.height,hot?0x19333b:Ink,.84f);
        stroke(b.x,b.y,b.width,b.height,hot?Teal:Ice,enabled?.45f:.18f);
        const float center=b.x+b.width*.5f,cy=b.y+b.height*.5f;
        if(g.studyPaused) code("1 F",center,cy+39,13,enabled?Gold:Muted,.5f);
        for(float dir:{-1.f,1.f})
            line(center-side*5,cy+dir*11,center+side*5,cy,2.f,hot?Teal:Ice,enabled?1.f:.22f);
    };
    if(g.studyPaused || g.techniqueCount()>1) {
        arrow(layout.previous,MenuCommand::StudyPrevious,-1.f,g.studyPaused?techniquePreview.frame()>0:g.techniqueCursor>0);
        arrow(layout.next,MenuCommand::StudyNext,1.f,g.studyPaused || g.techniqueCursor+1<g.techniqueCount());
    }
    const auto action=[&](const MenuButton& b,MenuCommand command,std::string_view keys,std::string_view label) {
        const bool hot=hover==command;
        const int tint=command==MenuCommand::Launch?Teal:command==MenuCommand::StudyPlay && g.studyPaused?Gold:Ice;
        rect(b.x,b.y,b.width,b.height,hot?0x19333b:Ink,.97f);
        stroke(b.x,b.y,b.width,b.height,tint,hot?1.f:.59f);
        key(b.x+15,b.y+12,68,keys,tint);
        fitted(label,b.x+99,b.y+30,b.width-112,19,Paper);
    };
    action(layout.back,MenuCommand::StudyTechnique,"H / LB",tr("一覧へ","List"));
    action(layout.play,MenuCommand::StudyPlay,"T / Y",g.studyPaused?tr("再生","Play"):tr("一時停止","Pause"));
    action(layout.start,MenuCommand::Launch,"ENTER / A",tr("練習開始","Practice"));
}
