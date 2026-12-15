namespace {
std::string scoreChange(int delta) {
    return (delta>0?"+":"")+std::to_string(delta);
}
}

void Presentation::Impl::recordFlare(float x,float y,float width,float glow) {
    // The score is readable on the first frame. Only the accent moves.
    const float u=std::clamp(reportAge/.68f,0.f,1.f);
    const float head=width*ease(u);
    const float light=std::sin(u*Pi)*glow;
    rect(x,y,head,1.5f,Gold,.42f+.42f*light);
    if(light>.001f) {
        shape(art::Halo,x+head,y,93.f,17.f,Gold,.58f*light);
        shape(art::Needle,x+head,y,31,2.8f,Paper,.88f*light);
    }
}

// Story and Extra use the same logical canvas as their input targets.
// The smaller layout keeps all five district splits above the buttons.
void Presentation::Impl::modal(const Game& g,int best) {
    const int w=context->window->GetWidth(),h=context->window->GetHeight();
    const auto view=practiceViewport(w,h);
    zoom=view.scale; originX=view.x; originY=view.y;
    const float x0=-originX/zoom,y0=-originY/zoom,fillW=w/zoom,fillH=h/zoom;
    const bool compact=view.compact;
    const bool victory=g.screen==Screen::Victory;
    const float x=compact?44.f:74.f;
    const float panel=compact?552.f:536.f;
    const auto& pilot=pilotInfo(g.pilot,language);
    const int accent=!victory?Red:g.extra?Gold:g.story.gateLink?(g.story.carriageVoice?Teal:ArcBlue):
                                g.story.carriageVoice?Gold:Ice;
    const auto& district=districts[std::clamp(g.sector,1,ExtraSector)-1];
    rect(x0,y0,fillW,fillH,Ink);
    if(victory) {
        const Art sky=g.extra?scenery[ExtraSector-1].horizon:artImages[Dawn].texture.IsValid()?Dawn:Key;
        cover(sky,x0,y0,fillW,fillH,compact?.76f:.5f,.51f);
    } else {
        const float at=compact?x0:504.f;
        const Art art=g.pilot==Pilot::Nagi?Key:g.pilot==Pilot::Kohaku?KohakuPortrait:ShionPortrait;
        cover(art,at,y0,x0+fillW-at,fillH,g.pilot==Pilot::Nagi?.85f:.51f,
              g.pilot==Pilot::Nagi?.40f:.10f,1.f,compact?.52f:.90f);
        if(!compact) shape(art::FadeX,677,360,348,fillH,Ink);
        rain(x0,y0,fillW,fillH,compact?28:66,clock,.13f);
    }
    if(compact) {
        shape(art::FadeY,320,68,fillW,388,Ink,.68f);
        rect(x0,216,fillW,fillH+y0-216,Ink,.91f);
        rect(x0,y0,fillW,216-y0,Ink,victory?.66f:.46f);
    } else {
        shape(art::FadeX,459,360,918,fillH,Ink,.98f);
        const float shade=victory?.71f:.27f;
        rect(x0,y0,x-x0+408.f,fillH,Ink,shade);
        shape(art::FadeX,x+570,360,324,fillH,Ink,shade);
        shape(art::FadeY,640,649,fillW,350,Ink,.85f,Pi);
    }
    insignia(x-4,compact?20.f:42.f,compact?23.f:28.f,accent);
    code(victory?"MISSION CLEAR":"SIGNAL LOST",x+34,compact?39.f:64.f,15,accent);
    const auto location=g.extra?std::string("EXTRA"):digits(g.sector,2)+"  /  "+digits(FinalSector,2);
    code(location,x+panel,compact?39.f:64.f,15,Ice,1);
    if(victory) {
        const auto ending=g.extra?(english()?observatoryDawn:observatoryEnding):endingFor(g.story,language);
        auto* face=display?display.get():japanese.get();
        float size=compact?37.f:56.f;
        if(face) size=std::min(size,panel*32.f/std::max(1.f,float(face->MeasureString(ending.title).x)));
        text(ending.title,x-3,compact?91.f:153.f,size,Paper,Type::Display);
        const float baseline=compact?122.f:205.f;
        const auto rows=[&](float font,float alpha) {
            const float y=wrapped(ending.first,x,baseline,panel,font,font+5.f,alpha);
            return wrapped(ending.second,x,y+font+8.f,panel,font,font+5.f,alpha,Ice);
        };
        float font=compact?17.f:20.f;
        while(font>13.f && rows(font,0.f)>(compact?204.f:313.f))font-=.5f;
        rows(font,1);
    } else {
        fitted(tr("通信途絶","Out of Reach"),x-4,compact?105.f:176.f,panel,compact?49.f:77.f,Paper,Type::Display);
        text(district.name.in(language),x,compact?142.f:218.f,compact?18.f:23.f,accent);
        const bool retry=g.canContinueDistrict();
        const float lineY=compact?(retry?163.f:172.f):(retry?253.f:262.f);
        fitted(lostSignal[std::clamp(g.sector,1,ExtraSector)-1].in(language),x,lineY,panel,compact?16.f:19.f,Paper);
        if(retry) {
            const auto b=districtRetryButton(compact);
            const bool hot=hover==MenuCommand::ContinueDistrict;
            rect(b.x,b.y,b.width,b.height,hot?0x214542:Navy,.96f);
            stroke(b.x,b.y,b.width,b.height,Teal,hot?.94f:.57f);
            key(b.x+13,b.y+(b.height-22.f)*.5f,66,"R / X",Teal);
            const float baseline=b.y+b.height*.5f+7;
            fitted(tr("この地区から再開","Retry this district"),b.x+96,baseline,236,20,hot?Teal:Paper);
            fitted(tr("記録対象外","Unranked"),b.x+b.width-16,baseline-1,164,16,Ice,Type::Japanese,1);
        } else text(tr("まだ間に合う。もう一度、雨の中へ。","There’s still time. Back into the rain."),x,compact?198.f:295.f,compact?16.f:18.f,Ice);
    }

    const bool chart=!g.extra && (victory || g.sector>1);
    const float y=compact?241.f:361.f;
    rect(x,y-26,panel,1,Ice,.38f);
    code("SCORE  /  "+std::string(g.extra?"EXTRA":difficultyName(g.difficulty)),x,y,15,Ice);
    code(pilot.callsign,x+panel,y,15,pilot.accent,1);
    if(g.ranked()) {
        const auto& prior=g.bests.personal(g.pilot,g.difficulty,g.extra);
        if(victory) {
            const bool all=g.phaseSeal.taken==PilotRecord::total(g.extra);
            pilotWing(x+panel*.5f-42,y-6,1.12f,all,ease(reportAge/.56f));
            code(all?"ALL SEALS":"1CC",x+panel*.5f-9,y,15,all?Gold:Ice);
        } else if(g.player.score>prior.score && g.player.score<=g.report.previousBest) {
            code("PILOT BEST",x+panel*.52f,y,15,Gold,.5f);
        }
    }
    code(digits(g.player.score,8),x-2,y+(compact?49.f:67.f),compact?47.f:64.f,Paper);
    const int old=g.report.previousBest;
    const bool improved=old>=0 && g.player.score>old;
    const float labelY=y+(compact?24.f:36.f);
    if(g.report.restarts) {
        code("CONTINUE  "+digits(g.report.restarts),x+panel,labelY,15,Gold,1);
        fitted(tr("参考スコア","Unranked"),x+panel,labelY+24,150,17,Ice,Type::Japanese,1);
    } else if(improved) {
        if(old) code("NEW BEST",x+panel,labelY,15,Gold,1);
        else text(tr("初記録","First run"),x+panel,labelY+9,18,Gold,Type::Japanese,1);
        recordFlare(x,y+(compact?56.f:79.f),panel,g.settings.glow());
        if(old>0) code("+"+digits(g.player.score-old),x+panel,labelY+(compact?23.f:29.f),compact?22.f:28.f,Gold,1);
    } else if(old>0) {
        code("BEST",x+panel,labelY,14,Ice,1);
        code(digits(old,8),x+panel,labelY+(compact?23.f:29.f),compact?21.f:25.f,Paper,1);
    } else code("BEST   "+digits(std::max(best,g.player.score),8),x+panel,labelY,16,Ice,1);

    if(chart) {
        const float left=compact?x:701.f,wide=compact?panel:510.f;
        const float top=compact?305.f:420.f,lineH=compact?24.f:34.f;
        if(!compact) {
            rect(left-24,top-16,wide+48,244,Ink,.89f);
            stroke(left-24,top-16,wide+48,244,Ice,.35f);
        }
        const float right=left+wide,scoreEnd=right-148;
        text(tr("地区","District"),left,top+19,15,Ice);
        text(tr("獲得スコア","Score"),scoreEnd,top+19,15,Ice,Type::Japanese,1);
        text(tr("ベスト差","vs Best"),right,top+19,15,Ice,Type::Japanese,1);
        rect(left,top+28,wide,1,Ice,.25f);
        for(int i=0;i<FinalSector;++i) {
            const auto row=g.report.districts[i];
            const float baseline=top+(compact?49.f:57.f)+i*lineH;
            const bool missed=!victory && i==g.sector-1;
            const bool visible=row.points>0 || missed;
            const int tint=visible?districts[i].accent:Muted;
            const auto delta=row.points-row.previous;
            code(digits(i+1,2),left,baseline,14,tint);
            fitted(districts[i].name.in(language),left+37,baseline,scoreEnd-left-147,compact?16.f:18.f,visible?Paper:Muted);
            if(!visible) {
                code("--",scoreEnd,baseline,16,Muted,1);
                continue;
            }
            code(digits(missed?g.sectorScore():row.points,8),scoreEnd,baseline,compact?17.f:19.f,Paper,1);
            if(g.report.restarts && !missed && !row.previous) code("--",right,baseline,15,Muted,1);
            else if(missed || !row.previous)
                text(missed?tr("未完","Lost"):tr("初記録","First run"),right,baseline,15,missed?Ice:Gold,Type::Japanese,1);
            else if(!delta) text(tr("同点","Tied"),right,baseline,15,Ice,Type::Japanese,1);
            else code(scoreChange(delta),right,baseline,compact?17.f:19.f,delta>0?Gold:Ice,1);
        }
    }
    const float stats=compact?(chart?468.f:410.f):455.f;
    rect(x,stats,panel,1,Ice,.36f);
    const float half=x+panel*.51f;
    const auto stat=[&](std::string_view name,std::string value,float left,float at) {
        code(name,left,at,14,Ice);
        code(value,left+panel*.44f,at,18,Paper,1);
    };
    stat("GRAZE",digits(g.player.grazes,4),x,stats+25);
    stat("MAX CHAIN",digits(g.player.bestGrazeChain),half,stats+25);
    stat("BEST LINK",digits(g.player.link.best),x,stats+53);
    stat("SEALS",digits(g.phaseSeal.taken)+"/"+digits(g.phaseSeal.attempted),half,stats+53);
    stat("TIME",clockText(g.elapsed),x,stats+81);
    if(g.phaseSeal.newDecodes>0) {
        sealMark(half+6,stats+75,6,true,Gold);
        text(tr("新たに解読  ","Decoded  +")+digits(g.phaseSeal.newDecodes)+tr(" 本",""),half+26,stats+81,16,Gold);
    }
    const auto& retry=RetryButton;
    rect(retry.x,retry.y,retry.width,retry.height,hover==MenuCommand::Launch?0x273d43:Navy,.94f);
    stroke(retry.x,retry.y,retry.width,retry.height,accent,.74f);
    rect(retry.x,retry.y,3,retry.height,accent);
    key(retry.x+16,retry.y+15,78,"ENTER / A");
    fitted(g.canContinueDistrict()?tr("最初から","New run"):tr("再出撃","Fly again"),retry.x+115,retry.y+34,136,21,Paper);
    text(tr("ESC  タイトルへ","ESC  Title"),ResultReturnButton.x+7,ResultReturnButton.y+27,16,
         hover==MenuCommand::ReturnToTitle?Teal:Ice);
    if(g.canReview()) reviewButton(g);
    if(g.canRevisitHit()) techniqueButton(HitPracticeButton,practiceLabel(g.practiceJournal()[g.hitTechnique]));
}
