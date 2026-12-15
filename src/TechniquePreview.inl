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

void Presentation::Impl::opponentTabs(const Game& g,int count) {
    if(count<=0) return;
    const auto tab=OpponentPlate;
    const bool several=g.canTurnOpponent();
    if(several) {
        for(bool next:{false,true}) {
            const auto b=next?LaterOpponentButton:EarlierOpponentButton;
            const auto cmd=next?MenuCommand::LaterOpponent:MenuCommand::EarlierOpponent;
            const auto key=next?KeyLegend{"X","RT"}:KeyLegend{"Z","LT"};
            const bool hot=hover==cmd;
            const float mid=b.x+b.width*.5f,aim=next?1.f:-1.f;
            consolePlate(hot?Finish::Lacquer:Finish::Blue,b,1,0xffffff,7);
            for(float dir:{-1.f,1.f})
                line(mid-aim*4.f,b.y+21+dir*7.f,mid+aim*4.f,b.y+21,2.3f,hot?Ivory:Champagne);
            controlKey(mid-22,b.y+34,44,key.label(device),hot);
        }
    } else {
        brassRule(EarlierOpponentButton.x,tab.x-8,tab.y+tab.height*.5f);
        brassRule(tab.x+tab.width+8,LaterOpponentButton.x+LaterOpponentButton.width,tab.y+tab.height*.5f);
    }
    if(g.directory.opponent || !several) {
        const auto& take=g.practiceJournal()[g.techniqueAt(g.techniqueCursor)];
        studyPilot(take,tab.x,tab.y,tab.width,true);
    } else {
        consolePlate(Finish::Glass,tab,1,0xffffff,8);
        const float cy=tab.y+tab.height*.5f;
        fitting(Fitting::Spool,tab.x+43,cy,54);
        code("ARCHIVE   /   "+digits(count,2),tab.x+83,cy-9,13,Champagne);
        fitted(tr("すべての相手","All opponents"),tab.x+82,cy+20,tab.width-96,22,Ivory,Type::Display);
    }
}

void Presentation::Impl::studyPilot(const TechniqueTake& take,float x,float y,float w,bool tab) {
    const auto& target=take.midboss()?midbossFor(take.sector):bossFor(take.sector);
    const int district=take.sector-1;
    const float height=tab?OpponentPlate.height:119.f;
    consolePlate(Finish::Glass,{x,y,w,height},1.f,0xffffff,9);
    const float inset=7.f;
    const float width=w-2*inset;
    const float port=x+inset;
    const float top=y+inset,h=height-inset*2.f;
    cover(scenery[district].horizon,port,top,width,h,.58f,.68f,1.32f,.57f);
    auto face=artwork(take.midboss()?midbossPilots[district]:enemyPilots[district]);
    if(face.texture.IsValid()) {
        // Crop shoulders and sky consistently at every panel width.
        // The two observatory paintings have tighter source framing.
        constexpr std::array headX{.46f,.49f,.49f,.46f,.47f,.49f};
        constexpr std::array midX{.49f,.44f,.53f,.54f,.48f,.50f};
        const float fraction=(district==5?(take.midboss()?.304f:.265f):.218f)*(tab?.82f:1.f)*
                             (1.f+.16f*std::clamp((230.f-w)/60.f,0.f,1.f));
        const float available=std::min(width*.56f,172.f);
        const int sw=face.area.right;
        const int sh=std::max(1,int(face.area.bottom*fraction));
        const float scale=(h-5.f)/float(sh);
        const int pixels=std::min(sw,int(available/scale));
        const int centre=int(sw*(take.midboss()?midX:headX)[district]);
        const int u=std::clamp(centre-pixels/2,0,sw-pixels);
        face.area={u,0,u+pixels,sh};
        image(face,port+width-available*.5f,top+h*.5f+2.5f,pixels*scale,h-5.f);
    }
    shape(art::FadeX,port+width*.34f,top+h*.5f,width*.68f,h,Ink,.96f);
    if(tab) {
        const auto districtCode=take.sector==ExtraSector?"EX":digits(take.sector,2);
        code(districtCode+(take.midboss()?"  /  MID":"  /  BOSS"),port+10,top+19,12,target.accent);
        fitted(target.pilot(language),port+10,top+48,width*.52f,23,Ivory,Type::Display);
        return;
    }
    code(take.sector==ExtraSector?"EXTRA":std::string(width<212.f?"D / ":"DISTRICT  /  ")+digits(take.sector,2),port+7,top+23,11,target.accent);
    fitted(target.pilot(language),port+7,top+63,width*.46f,22,Ivory,Type::Display);
    fitted(target.hull(language),port+7,top+88,width*.46f,14,Ice);
}

void Presentation::Impl::drillCard(const Game& g,float x,float w) {
    const auto& take=g.practiceJournal()[g.drillIndex];
    const auto& target=take.midboss()?midbossFor(take.sector):bossFor(take.sector);
    code("PATTERN",x,206,13,Champagne);
    code((take.midboss()?"MID  P":"BOSS  P")+digits(take.phase,2),x+w,206,14,target.accent,1);
    studyPilot(take,x,218,w);
    fitted(take.name(language),x,367,w,22,Ivory,Type::Display);
    const float r=std::min(8.f,w/24.f);
    const float cx=x+w-4.4f*r;
    const float blink=g.drillStreak?std::sin(Pi*ease(1.f-g.drillResetIn/.85f)):0.f;
    fitted(tr("連続回避","Clean streak"),x,404,w-r*9.5f,17,Teal);
    drillMarks(cx,398,r,g.drillStreak,blink);
    fitted(tr("最高記録","Best streak"),x,438,w-r*9.5f,16,g.drillRecord?Gold:Ice);
    drillMarks(cx,432,r,take.perfectRun,g.drillRecord?blink:0.f);
    brassRule(x+2,x+w-2,454);
}

// Reuse the exact field geometry. Scissor the miniature before restoring
// the menu so departing bullets never pass through the row being selected.
void Presentation::Impl::patternSample(const Game& menu,const TechniqueTake& take,const MenuButton& b,float dt) {
    const bool slow=menu.studyingTechnique;
    const auto& g=techniquePreview.update(take,dt,slow,menu.studyPaused,menu.studyStep,menu.studySeek);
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

    consolePlate(Finish::Case,{left-17,top-59,b.width+34,b.height+(slow?70.f:134.f)},1,0xffffff,11);
    fitted(take.name(language),left,top-15,b.width-102,26,Paper,Type::Display);
    const int mark=techniquePreview.lastMark();
    if(slow && mark>=0 && !studyViewport(context->window->GetWidth(),context->window->GetHeight()).compact) {
        const int cues=take.cueCount();
        const bool shot=mark>=cues;
        const auto caption=std::string(shot?tr("発射 ","Fire "):tr("予兆 ","Cue "))+digits(mark-(shot?cues:0)+1,2);
        fitted(caption,right,top-15,91,17,shot?Gold:Teal,Type::Japanese,1.f);
    } else if(menu.studyPaused) code(digits(techniquePreview.frame(),3)+"  F",right,top-17,14,Gold,1.f);
    else code(slow?"1/2  SPEED":"PREVIEW",right,top-17,14,accent,1.f);
    cover(scenery[g.sector-1].floor,left,top,b.width,b.height,.5f,.5f);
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

    stroke(left,top,b.width,b.height,Champagne,hot?.91f:.62f);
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
    const auto layout=patternStudyLayout(compact,context->window->GetWidth()/zoom);
    const auto& entry=g.practiceJournal()[g.techniqueAt(g.techniqueCursor)];
    patternSample(g,entry,layout.field,dt);
    const int frame=techniquePreview.frame();
    const int winding=techniquePreview.pendingMark();
    const int current=techniquePreview.lastMark();
    const int cues=entry.cueCount();
    for(bool shots:{false,true}) {
        const auto box=layout.cabinet(shots);
        const float x=box.x+18,w=box.width-36,mid=box.x+box.width*.5f;
        const int ink=shots?Gold:Teal;
        const auto lens=shots?Fitting::Amber:Fitting::Turquoise;
        const int count=shots?entry.beats:cues;
        consolePlate(Finish::Case,box,1,0xffffff,compact?7.f:16.f);
        if(!compact) {
            if(!shots) studyPilot(entry,x,103,w);
            else {
                // Both the reel and the stopwatch follow simulation time.
                // A paused frame (including a rewind) must be completely still.
                consolePlate(Finish::Glass,{x,103,w,119},1,0xffffff,9);
                fitting(Fitting::Spool,x+w*.245f,162,w*.37f,1,Pi*frame/60.f);
                const float cx=x+w*.72f;
                code(winding>=0?"SEEK":g.studyPaused?"HOLD":"1/2 SPEED",cx,137,13,
                     winding>=0?Gold:g.studyPaused?Champagne:Teal,.5f);
                const int cs=(frame*100+30)/60;
                code(digits(cs/100,2)+"."+digits(cs%100,2)+"s",cx,173,w*.106f,Ivory,.5f);
                code(digits(frame,3)+"  F",cx,199,15,Ice,.5f);
            }
            fitted(shots?tr("発射","Salvos"):tr("予兆","Cues"),x+5,251,129,23,Ivory,Type::Display);
            code(shots?(entry.midboss()?"MID  ":"BOSS  ")+digits(entry.phase,2):std::string(entry.rankName()),
                 x+w-4,250,15,ink,1.f);
            brassRule(x,x+w,262);
        } else {
            fitted(shots?tr("発射","Fire"):tr("予兆","Cue"),mid,98,53,18,ink,Type::Display,.5f);
        }
        // A brass key is one cue or one volley, not a subdivision of elapsed
        // time. Its exact frame is stamped on the first trip through the reel.
        for(int i=0;i<count;++i) {
            const auto key=layout.key(shots,i,count);
            const int mark=(shots?cues:0)+i;
            const int stamp=techniquePreview.frameOf(mark);
            const bool live=current==mark,hot=hover==studyCommand(mark);
            const bool target=winding==mark;
            const float cy=key.y+key.height*.5f;
            consolePlate(target || live?Finish::Lacquer:hot?Finish::Blue:Finish::Glass,key,1,0xffffff,7);
            const bool lit=stamp>=0 && stamp<=frame;
            const bool numbered=key.width>=145;
            const float sx=numbered?key.x:mid-23;
            pilotLamp(lit?lens:Fitting::Off,sx+(compact?14:24),cy,compact?13:21,live?.94f:.28f);
            code(digits(i+1,2),sx+(compact?37:56),cy+6.5f,compact?16:20,
                 live || hot || target?Ivory:lit?ink:Champagne,.5f);
            if(!numbered) continue;
            if(stamp>=0) code(digits(stamp,3)+" F",x+w-18,cy+6,16,live?Ivory:Ice,1);
            else brassRule(x+w-63,x+w-19,cy);
        }
        if(!shots && count==1) {
            // Single-cue patterns leave space for a stopwatch. Follow the
            // real tell, then latch the measured delay until the reel wraps.
            const int start=techniquePreview.frameOf(0),end=techniquePreview.frameOf(1);
            const bool started=start>=0 && frame>=start;
            const bool fired=end>=0 && frame>=end;
            const int elapsed=started?(fired?end:frame)-start:0;
            const auto& tell=techniquePreview.flight()->enemies.front().tell;
            const float reading=fired?1.f:started?tell.progress:0.f;
            const float y=compact?251.f:406.f;
            if(!compact) {
                for(int dir:{-1,1}) {
                    const float ax=mid+w*.303f*dir;
                    fitting(Fitting::Gear,ax,y,w*.32f,.86f,-reading*Pi);
                    fitting(Fitting::Knob,ax,y,17);
                }
                fitted(tr("予兆から初弾","Cue to fire"),x+8,505,w-95,18,Champagne);
            }
            pressureDial(mid,y,compact?std::min(box.width-20,90.f):w*.526f,reading,0x931b0d,started);
            code(started?digits(elapsed,3)+" F":"--- F",compact?mid:x+w-9,compact?309:505,
                 compact?13:18,fired?Gold:started?Teal:Muted,compact?.5f:1.f);
        }
        const auto movement=shots?MenuCommand::StudyLater:MenuCommand::StudyEarlier;
        const auto shortcut=shots?KeyLegend{"X","RT"}:KeyLegend{"Z","LT"};
        const auto lever=layout.jump(shots);
        if(!compact || box.width>=160) {
            consoleSwitch(lever,movement,shots?tr("次の拍","Next beat"):tr("前の拍","Prev beat"),shortcut,false,compact?16.f:20.f);
        } else {
            const bool hot=hover==movement;
            consolePlate(hot?Finish::Lacquer:Finish::Blue,lever,1,0xffffff,7);
            const float dir=shots?1.f:-1.f;
            for(int i:{-1,1}) for(int v:{-1,1}) {
                const float px=mid+i*6.f;
                line(px-4.f*dir,lever.y+29+v*8,px+4.f*dir,lever.y+29,2.2f,hot?Gold:Ivory);
            }
            controlKey(mid-22,lever.y+52,44,shortcut.label(device),hot);
        }
    }
    const auto arrow=[&](const MenuButton& b,MenuCommand action,float side,bool enabled) {
        const bool hot=enabled && hover==action;
        consolePlate(hot?Finish::Lacquer:Finish::Blue,b,enabled?1.f:.6f,0xffffff,7);
        const float center=b.x+b.width*.5f,cy=b.y+b.height*.5f;
        fitted(g.studyPaused?"1 F":tr("技","Art"),center,cy+38,43,14,enabled?Gold:Muted,
               g.studyPaused?Type::Mono:Type::Japanese,.5f);
        for(float dir:{-1.f,1.f})
            line(center-side*5,cy+dir*11,center+side*5,cy,2.f,hot?Teal:Ice,enabled?1.f:.22f);
    };
    if(layout.showSteps(g.techniqueCount()>1,g.studyPaused)) {
        arrow(layout.previous,MenuCommand::StudyPrevious,-1.f,g.studyPaused?techniquePreview.frame()>0:g.techniqueCursor>0);
        arrow(layout.next,MenuCommand::StudyNext,1.f,g.studyPaused?!techniquePreview.atEnd():g.techniqueCursor+1<g.techniqueCount());
    }
    const auto action=[&](const MenuButton& b,MenuCommand command,KeyLegend keys,std::string_view label) {
        consoleSwitch(b,command,label,keys,command==MenuCommand::Launch,18);
    };
    action(layout.back,MenuCommand::StudyTechnique,{"H","LB"},tr("一覧へ","List"));
    action(layout.play,MenuCommand::StudyPlay,{"T","Y"},g.studyPaused?tr("再生","Play"):tr("一時停止","Pause"));
    action(layout.start,MenuCommand::Launch,ConfirmKey,tr("練習開始","Practice"));
}
