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
        const Art sky=g.extra?scenery[ExtraSector-1].horizon:artwork(Dawn).texture.IsValid()?Dawn:Key;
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
        // Fade over the entire crop. On tall windows the top of the
        // backdrop extends far above the first line of the report.
        rect(x0,y0,fillW,fillH,Ink,victory?.56f:.39f);
        shape(art::FadeY,320,y0+(221.f-y0)*.5f,fillW,221.f-y0,Ink,.60f);
        shape(art::FadeY,320,177,fillW,182,Ink,.77f,Pi);
        rect(x0,268,fillW,fillH+y0-268,Ink,.77f);
    } else {
        shape(art::FadeX,459,360,918,fillH,Ink,.98f);
        const float shade=victory?.71f:.27f;
        rect(x0,y0,x-x0+408.f,fillH,Ink,shade);
        shape(art::FadeX,x+570,360,324,fillH,Ink,shade);
        shape(art::FadeY,640,649,fillW,350,Ink,.85f,Pi);
    }
    const float lead=compact?35.f:60.f;
    fitting(Fitting::Wing,x+32,lead,compact?62.f:76.f);
    code(victory?"MISSION CLEAR":"SIGNAL LOST",x+82,lead+5,15,victory?Champagne:accent);
    const auto location=g.extra?std::string("EXTRA"):digits(g.sector,2)+"  /  "+digits(FinalSector,2);
    brassRule(x+233,x+panel-108,lead);
    code(location,x+panel,lead+5,15,Champagne,1);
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
            const bool selected=resultSelection==MenuCommand::ContinueDistrict;
            const bool hot=hover==MenuCommand::ContinueDistrict;
            consolePlate(selected?Finish::Lacquer:Finish::Blue,b,1,hot||selected?0xffffff:0xd8d5d0,7);
            controlKey(b.x+14,b.y+(b.height-25.f)*.5f,74,(selected?ConfirmKey:KeyLegend{"R","X"}).label(device),hot || selected);
            const float baseline=b.y+b.height*.5f+7;
            fitted(tr("この地区から再開","Retry this district"),b.x+104,baseline,236,20,selected?Ivory:hot?Teal:Paper);
            fitted(tr("記録対象外","Unranked"),b.x+b.width-16,baseline-1,164,16,Ice,Type::Japanese,1);
        } else text(tr("まだ間に合う。もう一度、雨の中へ。","There’s still time. Back into the rain."),x,compact?198.f:295.f,compact?16.f:18.f,Ice);
    }

    const bool chart=victory || g.phaseSeal.attempted>0 || (!g.extra && g.sector>1);
    const float y=compact?236.f:361.f;
    brassRule(x,x+panel,y-(compact?19.f:26.f));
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
    fitted(digits(g.player.score,8),x-2,y+(compact?49.f:67.f),panel-174,compact?47.f:64.f,Ivory,Type::Mono);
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
        // The compact page sits above the controls. A wider page keeps
        // the rain and the pilot in view above the district entries.
        const auto page=flightLedger(compact?MenuButton{2,294,631,193}:MenuButton{624,411,636,274});
        const float left=page.x,wide=page.width,right=left+wide;
        const float top=page.y,head=top+(compact?13.f:17.f);
        const float lineH=(page.height-(compact?20.f:34.f))/5.f;
        const float scoreEnd=right-102;
        const float seals=left+wide*.335f;
        const float midSpace=wide*.102f;
        const float height=compact?14.f:16.f;
        const auto header=[&](std::string_view caption,float column,float align=0.f) {
            text(caption,column,head,height,Sepia,Type::Japanese,align);
        };
        if(g.extra) {
            header(district.name.in(language),left);
            header(tr("弾幕解読","Seals"),right,1);
            rect(left,head+5,wide,1,Sepia,.57f);
            const float pitch=(wide-130)/10.f;
            for(int i=0;i<2;++i) {
                const bool mid=i==0;
                const int count=(mid?midbossFor(ExtraSector):bossFor(ExtraSector)).phases;
                const float row=top+page.height*(mid?.41f:.79f);
                text(mid?tr("中ボス","Midboss"):tr("ボス","Guardian"),left,row,height+2,Letterpress);
                for(int n=1;n<=count;++n)
                    code(digits(n),left+128+(n-1)*pitch,row-5,14,Sepia,.5f);
                printBars(g,ExtraSector,mid,left+128,row+11,pitch,compact?5.f:7.f);
            }
        } else {
            header(tr("地区","District"),left);
            header(tr("中","Mid"),seals+midSpace*.4f,.5f);
            header(tr("ボス","Boss"),seals+midSpace+44,.5f);
            header(tr("得点","Score"),scoreEnd,1);
            header(tr("ベスト差","vs Best"),right,1);
            rect(left,head+5,wide,1,Sepia,.56f);
            for(int i=0;i<FinalSector;++i) {
                const auto row=g.report.districts[i];
                const float baseline=head+6.f+lineH*(i+.82f);
                const bool missed=!victory && i==g.sector-1;
                const bool visible=row.points>0 || missed;
                const auto delta=row.points-row.previous;
                const float fade=visible?1.f:.56f;
                stationBadge(i+1,left+10,baseline-5,compact?18.f:26.f,fade);
                fitted(districts[i].name.in(language),left+28,baseline,seals-left-40,
                       compact?15.f:17.f,Letterpress,Type::Japanese,0,fade);
                if(!visible) {
                    code("--",scoreEnd,baseline,16,Sepia,1);
                    continue;
                }
                const float pitch=wide*.021f;
                printBars(g,i+1,true,seals,baseline-5,pitch,4.f);
                printBars(g,i+1,false,seals+midSpace,baseline-5,pitch,4.f);
                fitted(digits(missed?g.sectorScore():row.points,8),scoreEnd,baseline,87,
                       compact?16.f:17.f,Letterpress,Type::Mono,1);
                if(g.report.restarts && !missed && !row.previous) code("--",right,baseline,15,Sepia,1);
                else if(missed || !row.previous)
                    text(missed?tr("未完","Lost"):tr("初記録","First run"),right,baseline,height,
                         missed?Sepia:JadeInk,Type::Japanese,1);
                else if(!delta) text(tr("同点","Tied"),right,baseline,height,Sepia,Type::Japanese,1);
                else fitted(scoreChange(delta),right,baseline,97,compact?16.f:17.f,delta>0?JadeInk:LacquerInk,Type::Mono,1);
            }
        }
    }
    const float stats=compact?(chart?484.f:406.f):455.f;
    if(!compact || !chart) brassRule(x,x+panel,stats);
    const float half=x+panel*.51f;
    const auto stat=[&](std::string_view name,std::string value,float left,float at) {
        code(name,left,at,14,Ice);
        code(value,left+panel*.44f,at,18,Paper,1);
    };
    stat("GRAZE",digits(g.player.grazes,4),x,stats+25);
    stat("MAX CHAIN",digits(g.player.bestGrazeChain),half,stats+25);
    stat("BEST LINK",digits(g.player.link.best),x,stats+53);
    stat("SEALS",g.phaseSeal.attempted?digits(g.phaseSeal.taken)+"/"+digits(g.phaseSeal.attempted):"--",half,stats+53);
    stat("TIME",clockText(g.elapsed),x,stats+81);
    if(g.phaseSeal.newDecodes>0) {
        sealMark(half+6,stats+75,6,true,Gold);
        text(tr("新たに解読  ","Decoded  +")+digits(g.phaseSeal.newDecodes)+tr(" 本",""),half+26,stats+81,16,Gold);
    }
    consoleSwitch(RetryButton,MenuCommand::Launch,g.canContinueDistrict()?tr("最初から","New run"):tr("再出撃","Fly again"),ConfirmKey,true);
    consoleSwitch(ResultReturnButton,MenuCommand::ReturnToTitle,tr("タイトルへ","Title"),ReportBackKey,false,17);
    if(g.canReview()) reviewButton(g);
    if(g.canRevisitHit()) techniqueButton(HitPracticeButton,practiceLabel(g.practiceJournal()[g.hitTechnique]));
}
