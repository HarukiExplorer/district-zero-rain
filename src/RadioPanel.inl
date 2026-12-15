void Presentation::Impl::radioControls(const Game& g,const RadioLayout& layout,bool finalLine,bool revealed,int tint) {
    const bool tiny=layout.width<440.f;
    const auto button=[&](const MenuButton& b,MenuCommand item,KeyLegend keys,std::string_view label) {
        const bool held=item==MenuCommand::HoldSkip && g.radio.held>0.f;
        const bool lit=hover==item || held;
        const float keyWidth=layout.shortLabels?33.f:49.f;
        consolePlate(lit?Finish::Blue:Finish::Glass,b,1,0xffffff,5);
        const float x=b.x+(layout.shortLabels?6.f:9.f);
        controlKey(x,b.y+6,keyWidth,keys.label(device),lit);
        const float delta=x+keyWidth+(layout.shortLabels?4.f:8.f);
        fitted(label,delta,b.y+24,b.x+b.width-delta-7,layout.shortLabels?14.f:15.f,lit?Ivory:Paper);
        if(held) {
            const float x1=b.x+9;
            const float x2=x1+(b.width-18)*g.radio.held/RadioPlayback::HoldTime;
            rect(x1,b.y+31,x2-x1,2,Gold);
            pilotLamp(Fitting::Amber,x2,b.y+32,9,g.settings.glow());
        }
    };
    button(layout.history,MenuCommand::History,{"L","Y"},layout.shortLabels?tr("履歴","Log"):tr("通信履歴","Radio log"));
    button(layout.skip,MenuCommand::HoldSkip,{"E","X"},tiny?tr("長押し送り","Hold skip"):tr("長押しでスキップ","Hold to skip"));

    const auto action=!revealed?tr("全文","Reveal"):!finalLine?tr("次へ","Next"):
                      g.screen==Screen::Prologue?tr("出撃","Fly"):g.epilogue?tr("戦績へ","Results"):tr("交戦へ","Engage");
    const auto keys=device==PromptDevice::Gamepad?"A   ":layout.shortLabels?"Enter  ":
                    tr("クリック / Enter   ","Click / Enter   ");
    const float right=layout.width-layout.margin-layout.pad;
    const float y=layout.bottom-29;
    const float arrow=right-9+(revealed?2*wave(3*clock):0.f);
    fitted(std::string(keys)+action,right-19,y+5,right-layout.skip.x-layout.skip.width-24,15,
           revealed?Ivory:Ice,Type::Japanese,1);
    if(revealed) {
        for(int sign:{-1,1}) line(arrow-3,y+sign*6,arrow+3,y,1.9f,tint);
    } else pilotLamp(Fitting::Amber,arrow,y,11,g.settings.glow());
}

auto Presentation::Impl::speakerArt(Speaker speaker) const -> Art {
    if (const int sector=bossSpeakerSector(speaker)) return enemyPilots[sector-1];
    if (const int sector=midbossSpeakerSector(speaker)) return midbossPilots[sector-1];
    switch (speaker) {
    case Speaker::Nagi:   return NagiStanding;
    case Speaker::Kohaku: return KohakuStanding;
    case Speaker::Shion:  return ShionStanding;
    case Speaker::Iori:   return IoriStanding;
    default:              return RitsuStanding;
    }
}

// Use the same outfit and aircraft as the call itself. A relief pilot can
// hear the navigator on a separate channel, so use the script's speaker.
void Presentation::Impl::radioPhoto(const Game& g,Speaker who,MenuButton b,bool compact) {
    const int boss=bossSpeakerSector(who),mid=midbossSpeakerSector(who);
    const bool inbound=boss || mid;
    const int d=std::clamp(g.sector,1,ExtraSector)-1;
    const Art skyline=g.screen==Screen::Prologue?(g.extra?ObservatoryHorizon:LeveeStation):
                      g.epilogue?(g.extra?ObservatoryHorizon:Dawn):scenery[d].horizon;
    const float border=compact?4.f:9.f;
    const float x=b.x+border,y=b.y+border,w=b.width-2.f*border;
    const float h=b.height-2.f*border-(compact?0.f:91.f);
    const float cx=x+.5f*w;
    consolePlate(Finish::Glass,b,1,0xffffff,border+2.f);
    cover(skyline,x,y,w,h,.52f,.47f,1.2f,.68f);
    auto face=artwork(speakerArt(who));
    if(face.texture.IsValid()) {
        const float depth=(who==Speaker::Sae || who==Speaker::Rikka)?1.19f:1.f;
        const int sw=face.area.right,sh=std::max(1,int(face.area.bottom*(compact?.193f:.412f)*depth));
        const float k=h/sh;
        const int pixels=std::min(sw,int(w/k));
        const int start=(sw-pixels)/2;
        face.area={start,0,start+pixels,sh};
        image(face,cx,y+h*.5f,pixels*k,h);
    }
    stroke(x,y,w,h,Brass,.78f);
    if(compact) return;
    const float line=y+h;
    fitting(Fitting::Speaker,cx,line,36.f);
    pilotLamp(inbound?Fitting::Amber:Fitting::Turquoise,cx+17,line-10,11,g.settings.glow());
    fitted(speakerName(who,language),cx,line+47,w-12.f,24,Ivory,Type::Display,.5f);
    const auto role=[&]() -> std::string_view {
        if(boss) return bossFor(boss).hull(language);
        if(mid) return midbossFor(mid).hull(language);
        if(who==Speaker::Iori) return "CONTROL";
        if(who==Speaker::Ritsu) return "SECURITY";
        if(who==Speaker::Nagi && g.pilot!=Pilot::Nagi) return tr("航路誘導","Navigation");
        return pilotInfo(who==Speaker::Kohaku?Pilot::Kohaku:who==Speaker::Shion?Pilot::Shion:Pilot::Nagi).callsign;
    };
    fitted(role(),cx,line+76,w-10,17,speakerInk(who),Type::Japanese,.5f);
}

void Presentation::Impl::radioTape(const Game& g,const RadioLayout& layout,int cursor,int latest) {
    const auto tape=layout.tape(),lane=layout.channel();
    const float reel=lane.x-tape.x;
    const float cy=tape.y+tape.height*.5f;
    const int count=latest+1;
    const float pitch=lane.width/count;
    const int preview=hover==MenuCommand::SeekRadio?hoverMark:-1;
    consolePlate(Finish::Glass,tape,1,0xffffff,7);
    for(int side:{0,1}) {
        const float cx=side?tape.x+tape.width-reel*.5f:tape.x+reel*.5f;
        fitting(Fitting::Spool,cx,cy,reel-10.f,.98f,tapePosition*(side?-1.26f:-.92f));
    }
    const float left=lane.x;
    rect(left,cy-16,lane.width,32,0x563625);
    rect(left,cy-15,lane.width,30,0x271c16);
    const int perforations=std::max(1,int(lane.width/9.f));
    for(int i=0;i<perforations;++i) {
        const float px=left+(i+.5f)*lane.width/perforations;
        for(int side:{-1,1}) rect(px-1.5f,cy+side*12.f-1.f,3,2,Ink,.83f);
    }
    for(int i=0;i<count;++i) {
        const float cx=layout.mark(i,count);
        const bool active=i==cursor,hot=i==preview;
        if(hot && !active) {
            rect(cx-pitch*.5f+1,cy-15,pitch-2,30,Teal,.14f);
            stroke(cx-pitch*.5f+1,cy-15,pitch-2,30,Teal,.76f);
        }
        const auto from=pilotDialogueLine(g.scene(),g.story,g.pilot,i,language).speaker;
        const float hole=std::clamp(pitch*.19f,3.f,7.f);
        for(int side:{-1,1}) {
            const float y=cy+side*12.f;
            rect(cx-hole*.5f,y-1,hole,2,active?Gold:speakerInk(from),active?.97f:.55f);
        }
        if(i) rect(left+i*pitch,cy-12,1,24,Champagne,.27f);
        if(active) {
            const float cap=std::min(pitch-1.f,46.f);
            if(cap<32.f) {
                rect(cx-cap*.5f,cy-14,cap,28,Ivory);
                rect(cx-cap*.5f,cy-14,cap,2,Gold);
                rect(cx-cap*.5f,cy+12,cap,2,Gold);
            } else consolePlate(Finish::Ceramic,{cx-cap*.5f,cy-15.f,cap,30},1,0xffffff,4);
        }
        fitted(digits(i+1,pitch<25.f?1:2),cx,cy+5,pitch-3.f,15,
               active?Ink:hot?Ivory:Champagne,Type::Mono,.5f);
    }
    const float caption=layout.newer.x+layout.newer.width+20.f;
    if(preview>=0 && preview<count && preview!=cursor && layout.close.x-caption>167.f) {
        const auto from=pilotDialogueLine(g.scene(),g.story,g.pilot,preview,language).speaker;
        fitted(digits(preview+1,2)+"   "+std::string(speakerName(from,language)),caption,628,
               layout.close.x-caption-16.f,17,speakerInk(from));
    }
    const float target=layout.mark(cursor,count);
    for(int sign:{-1,1})
        line(target+sign*4,cy-22,target,cy-17,2.f,Gold);
    pilotLamp(Fitting::Amber,target,cy+20,8,g.settings.glow());
}

void Presentation::Impl::transmissionLog(const Game& g,const RadioLayout& layout) {
    const auto& panel=layout.panel;
    const float left=panel.x+layout.pad,right=panel.x+panel.width-layout.pad;
    const int count=int(dialogueFor(g.scene(),g.story).size());
    if(!count) return;
    const int latest=std::clamp(g.dialogueLine,0,count-1);
    const int cursor=std::clamp(g.radio.cursor,0,latest);
    rect(0,0,layout.width,720,Ink,.64f);
    consolePlate(Finish::Case,panel,1,0xffffff,std::min(15.f,layout.pad*.71f));
    text(tr("通信履歴","Radio log"),left,103,layout.shortLabels?24.f:28.f,Ivory,Type::Display);
    const bool wide=right-left>=711.f;
    if(!layout.shortLabels) {
        if(wide) {
            fitting(Fitting::Wing,left+177,93,77);
            code("COMMS",left+233,100,14,Champagne);
        }
        const auto name=g.screen==Screen::Prologue?(g.extra?tr("翌朝・堤防駅","Levee Station at Dawn"):tr("堤防駅","Levee Station")):
            g.epilogue?(g.extra?tr("暁の観測環","Dawn Observatory"):tr("夜明けの零番街","Sunrise in District Zero")):districts[g.sector-1].name.in(language);
        fitted(name,left+314,101,right-left-413,18,Ice);
    }
    code(digits(cursor+1,2)+" / "+digits(latest+1,2),right,101,16,Ice,1.f);
    brassRule(left,right,127);

    // Keep nearby replies on the same page. The newest line
    // includes only the characters already on the radio when the log opened.
    const auto caller=pilotDialogueLine(g.scene(),g.story,g.pilot,cursor,language).speaker;
    const float photo=wide?std::min(233.f,(right-left)*.24f):0.f;
    if(wide) radioPhoto(g,caller,{left,141,photo,366},false);
    else
        radioPhoto(g,caller,{left+(layout.shortLabels?116.f:142.f),69,
                            layout.shortLabels?std::min(139.f,right-left-209.f):142.f,48},true);
    const float messages=wide?left+photo+22.f:left;
    float body=layout.width<440.f?17.f:layout.shortLabels?18.f:20.f;
    // A closing Japanese punctuation mark can hang past the wrap width.
    const float bodyWidth=right-messages-10.f-body;
    const auto message=[&](int i) {
        auto text=pilotDialogueLine(g.scene(),g.story,g.pilot,i,language).text;
        if(i==latest) {
            const int visible=revealedCharacters(text,g.dialogueAge,language);
            if(visible<characterCount(text)) return firstCharacters(text,visible);
        }
        return text;
    };
    // Reserve the reel and three keys even when an unusually long line
    // must fill the entire transcript. Never measure unrevealed words.
    constexpr float space=380.f;
    const auto required=[&](int i) {return 85.f+wrapped(message(i),0,0,bodyWidth,body,body+7.f,0);};
    while(body>15.f && required(cursor)>space) --body;
    const auto page=RadioPlayback::window(cursor,latest,space,required);
    float y=135.f;
    for(int i=page.first;i<=page.last;++i) {
        const auto script=pilotDialogueLine(g.scene(),g.story,g.pilot,i,language);
        const int ink=speakerInk(script.speaker);
        const auto line=message(i);
        const bool current=i==cursor;
        if(current) {
            const float block=required(i)-10.f;
            shape(art::FadeX,(messages+right)*.5f,y+block*.5f,right-messages,block,ink,.07f);
            rect(messages-3,y+5,2,block-10,ink,.81f);
        }
        pilotLamp(current?Fitting::Amber:Fitting::Off,messages+11,y+20,14,g.settings.glow());
        code(digits(i+1,2),messages+25,y+25,13,current?Champagne:Ice);
        fitted(speakerName(script.speaker,language),messages+52,y+27,right-messages-128,19,ink,Type::Display);
        if(i==latest && line.size()<script.text.size()) code("RX ...",right,y+26,13,Teal,1.f);
        const float last=wrapped(line.empty()?"…":line,messages+10,y+56,bodyWidth,body,body+7.f,1,current?Ivory:Ice);
        if(!current && i<page.last) rect(messages,last+13,right-messages,1,Ice,.2f);
        y=last+29;
    }
    radioTape(g,layout,cursor,latest);
    const auto button=[&](MenuButton b,MenuCommand command,std::string_view caption,bool enabled) {
        const bool hot=enabled && hover==command;
        consolePlate(hot?Finish::Lacquer:enabled?Finish::Blue:Finish::Glass,b,enabled?1.f:.67f,0xffffff,6);
        text(caption,b.x+b.width*.5f,b.y+27,layout.shortLabels?15.f:17.f,enabled?Ivory:Muted,Type::Japanese,.5f);
    };
    button(layout.older,MenuCommand::OlderLine,tr("↑  前へ","↑  Older"),cursor>0);
    button(layout.newer,MenuCommand::NewerLine,tr("↓  次へ","↓  Newer"),cursor<latest);
    button(layout.close,MenuCommand::History,layout.shortLabels?tr("閉じる","Close"):device==PromptDevice::Gamepad?tr("B  閉じる","B  Close"):tr("Esc  閉じる","Esc  Close"),true);
}
