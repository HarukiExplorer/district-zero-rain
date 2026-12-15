// The scene continues on the other end of the radio after the player's
// ship leaves the frame. Result buttons remain live throughout the dissolve.
void Presentation::Impl::sectorResult(const Game& g) {
    const int w=context->window->GetWidth(),h=context->window->GetHeight();
    const auto view=practiceViewport(w,h);
    zoom=view.scale; originX=view.x; originY=view.y;
    const bool narrow=view.compact;
    const float x=-originX/zoom,y=-originY/zoom,width=w/zoom,height=h/zoom;
    const int index=g.sector-1;
    const auto& district=districts[index];
    const float opacity=ease(reportAge/.46f);
    const float left=narrow?42.f:64.f, right=narrow?598.f:564.f;
    const int ink=district.accent;

    static_assert(std::size(dialogue::reports)==ExtraSector);
    static constexpr std::array<Art,ExtraSector> stills{
        SidingClear,ViaductClear,ReceiverClear,BootsClear,GateClear,ChartClear
    };
    struct Focus { float x,y; };
    static constexpr std::array<Focus,ExtraSector> subject{{
        {.60f,.40f},{.80f,.37f},{.82f,.72f},{.78f,.88f},{.81f,.56f},{.82f,.48f}
    }};
    const auto frame=stills[index];
    const auto focus=subject[index];
    const float lens=1.f+.034f*ease(reportAge/10.f);
    // Preserve the phone on the sill, the bridge and the train's wheels
    // even on very wide displays. Blend the still into the text margin.
    const float frameWidth=narrow ? width : std::min(width,height*1.96f);
    const float frameX=x+width-frameWidth;
    const float frameHeight=narrow?367.f-y:std::min(height,width/1.47f);
    const float frameY=narrow?y:360.f-frameHeight*.5f;
    const auto plate=artwork(frame).texture.IsValid()?frame:Key;
    rect(x,y,width,height,Ink,opacity);
    if(plate==frame && stationPipeline && stationConstants.IsValid() && rainQuad) {
        const auto sheet=artImages[plate];
        const auto crop=coverCrop(sheet,frameWidth,frameHeight,focus.x,focus.y,lens).area;
        const float sw=static_cast<float>(sheet.area.right),sh=static_cast<float>(sheet.area.bottom);
        std::array<float,RainConstants> values{
            -1.f+2.f*(frameX-x)/width,1.f-2.f*(frameY-y)/height,2.f*frameWidth/width,-2.f*frameHeight/height,
            crop.left/sw,crop.top/sh,(crop.right-crop.left)/sw,(crop.bottom-crop.top)/sh,
            0.f,0.f,opacity,0.f,
            static_cast<float>(g.sector),reportAge,g.settings.glow(),narrow?1.f:0.f,
            frameX,frameY,frameWidth,frameHeight
        };
        drawIllustration(sheet,stationPipeline.get(),stationConstants,values);
    } else {
        cover(plate,frameX,frameY,frameWidth,frameHeight,focus.x,focus.y,lens,opacity);
    }
    const auto first=quads.size();
    if(g.sector==1 || g.sector==2 || g.sector==5)
        rain(frameX,frameY,frameWidth,frameHeight,42,clock,.17f);
    if(narrow) {
        shape(art::FadeY,320,367.f-88.f,width,176,Ink,1.f,Pi);
        shape(art::FadeY,320,y+(165.f-y)*.5f,width,165.f-y,Ink,.70f);
    } else {
        const float dark=std::max(g.extra?504.f:439.f,frameX);
        rect(x,y,dark-x,height,Ink,.89f);
        shape(art::FadeX,dark+159.f,360,318,height,Ink,.89f);
        const float edge=std::min(92.f,(frameY-y)*2.f);
        if(edge>0.f) {
            shape(art::FadeY,640,frameY+edge*.5f,width,edge,Ink);
            shape(art::FadeY,640,frameY+frameHeight-edge*.5f,width,edge,Ink,1.f,Pi);
        }
        shape(art::FadeY,640,600-y*.5f,width,240-y,Ink,.34f,Pi);
    }
    const float label=narrow?37.f:73.f;
    fitting(Fitting::Wing,left+37,label-4,74);
    code(g.extra?"EXTRA  /  CLEAR":"DISTRICT "+digits(g.sector,2)+"  /  CLEAR",left+89,label,16,Champagne);
    fitted(district.name.in(language),left-2,narrow?91.f:159.f,right-left,narrow?41.f:57.f,Ivory,Type::Display);

    const float separator=narrow?300.f:194.f;
    brassRule(left,right,separator);
    consolePlate(Finish::Glass,{left-10,separator+13,right-left+20,134},.91f,0xffffff,7);
    const float body=left+(english()?105.f:83.f);
    int i=0;
    for(const auto& line:dialogue::reports[index].afterBoss) {
        const float age=reportAge-(.18f+i*.66f);
        const float alpha=ease(age/.34f);
        const float beat=ease(age/.15f)*(1.f-ease((age-.23f)/.45f));
        const float baseline=separator+(narrow?40.f:43.f)+i*40.f;
        const float slip=(1.f-alpha)*8.f;
        const auto call=line.in(language);
        const auto start=quads.size();
        rect(left,baseline-15.f,3,15,ink,.33f+.66f*beat);
        fitted(call.name,left+13,baseline+slip,body-left-22,16,ink);
        fitted(call.text,body,baseline+slip,right-body,narrow?21.f:20.f,Paper);
        fadeSpritesFrom(start,alpha);
        ++i;
    }
    // The score and its perforated stub share the same piece of paper.
    // Only the badge seats against it, leaving all figures stable.
    const float top=narrow?463.f:382.f;
    const MenuButton ticket{left-4,top,right-left+8,112};
    paperTicket(ticket);
    const float tear=ticket.x+ticket.width*.778f;
    const int dark=0x382118,stamp=0x852c1c;
    code("STAGE SCORE",left+23,top+34,15,stamp);
    fitted(digits(g.sectorScore(),8),left+20,top+85,tear-left-191,45,dark,Type::Mono);
    const int previous=g.extra?std::max(0,g.report.previousBest):g.report.districts[index].previous;
    const int delta=g.sectorScore()-previous;
    const float edge=tear-16.f;
    if(g.report.restarts) {
        fitted(tr("再開後の参考スコア","Continued  /  Unranked"),edge,top+32,195,16,stamp,Type::Japanese,1.f);
    } else if(previous>0) {
        const auto comparison=delta>0?"NEW BEST  "+scoreChange(delta):delta?"DIFF  "+scoreChange(delta):"TIE";
        fitted(comparison,edge,top+79,137,16,delta>0?stamp:dark,Type::Mono,1);
        code("BEST  "+digits(previous,8),edge,top+47,15,dark,1);
        if(delta>0) {
            rect(edge-130,top+87,130*ease(reportAge/.56f),1.4f,stamp,.81f);
        }
    } else text(tr("初記録","First run"),edge,top+71,20,stamp,Type::Display,1);
    const float seat=ease((reportAge-.27f)/.26f);
    const float badge=(tear+ticket.x+ticket.width)*.5f;
    stationBadge(g.sector,badge,top+55-6.f*(1.f-seat),83+28*(1.f-seat),seat,(seat-1)*.45f);
    const float flash=ease((reportAge-.49f)/.065f)*(1.f-ease((reportAge-.57f)/.35f));
    shape(art::Halo,badge,top+55,114,114,Gold,flash*g.settings.glow()*.38f);
    const auto action=[&](MenuButton b,bool next) {
        const auto caption=next?(g.extra || g.sector==FinalSector ? tr("通信を開く","Open radio") : tr("次の地区へ","Next district"))
                               :tr("中断して戻る","Save & quit");
        consoleSwitch(b,next?MenuCommand::Launch:MenuCommand::SuspendFlight,caption,
                      next?ConfirmKey:KeyLegend{"Q","BACK"},next,next?20.f:18.f);
    };
    action(sectorContinueButton(narrow),true);
    if(g.canSuspend()) {
        action(sectorSuspendButton(narrow),false);
        if(g.intermission.failed)
            fitted(tr("保存できませんでした。空き容量や保存先をご確認ください。","Save failed. Check free space and write access."),
                   left,narrow?680.f:653.f,right-left,16,Red);
    }
    fadeSpritesFrom(first,opacity);
}
