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
    const float label=narrow?40.f:83.f;
    insignia(left,label-19,31,ink);
    code(g.extra?"EXTRA  /  CLEAR":"DISTRICT "+digits(g.sector,2)+"  /  CLEAR",left+45,label,16,ink);
    fitted(district.name.in(language),left-2,narrow?91.f:167.f,right-left,narrow?41.f:57.f,Paper,Type::Display);

    const float separator=narrow?317.f:209.f;
    rect(left,separator,right-left,1,Ice,.36f);
    rect(left,separator-1,46,3,ink);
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
    rect(left,separator+150,right-left,1,Ice,.36f);
    const float scoreRow=narrow?549.f:486.f;
    code("STAGE SCORE",left,scoreRow-(narrow?53.f:65.f),14,Ice);
    code(digits(g.sectorScore(),8),left-2,scoreRow,narrow?50.f:63.f,Paper);
    const int previous=g.extra?std::max(0,g.report.previousBest):g.report.districts[index].previous;
    const int delta=g.sectorScore()-previous;
    if(g.report.restarts) {
        fitted(tr("再開後の参考スコア","Continued flight  /  unranked"),right,scoreRow-8,175,16,Ice,Type::Japanese,1);
    } else if(previous>0) {
        const auto comparison=delta>0?"NEW BEST  "+scoreChange(delta):delta?"DIFF  "+scoreChange(delta):"TIE";
        code(comparison,right,scoreRow-10,16,delta>0?Gold:Ice,1);
        code("BEST  "+digits(previous,8),right,scoreRow-38,14,Ice,1);
        if(delta>0) recordFlare(right-168,scoreRow,168,g.settings.glow());
    } else text(tr("初記録","First run"),right,scoreRow-8,18,Gold,Type::Japanese,1);

    const auto action=[&](MenuButton b,bool next) {
        const bool active=hover==(next?MenuCommand::Launch:MenuCommand::SuspendFlight);
        const int accent=next?ink:Ice;
        const auto caption=next?(g.extra || g.sector==FinalSector ? tr("通信を開く","Open radio") : tr("次の地区へ","Next district"))
                               :tr("中断して戻る","Save & quit");
        const float mid=b.y+b.height*.5f;
        rect(b.x,b.y,b.width,b.height,active?0x234149:Ink,.90f);
        stroke(b.x,b.y,b.width,b.height,active?Paper:accent,next?.84f:active?.9f:.42f);
        if(next || active) rect(b.x,b.y,4,b.height,accent);
        key(b.x+16,mid-11,65,next?"ENTER / A":"Q / BACK");
        fitted(caption,b.x+95,mid+7,b.width-108,next?20.f:18.f,active || next?Paper:Ice);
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
