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
    if(!layout.shortLabels) {
        fitting(Fitting::Wing,left+177,93,77);
        code("COMMS",left+233,100,14,Champagne);
        const auto name=g.screen==Screen::Prologue?(g.extra?tr("翌朝・堤防駅","Levee Station at Dawn"):tr("堤防駅","Levee Station")):
            g.epilogue?(g.extra?tr("暁の観測環","Dawn Observatory"):tr("夜明けの零番街","Sunrise in District Zero")):districts[g.sector-1].name.in(language);
        fitted(name,left+314,101,right-left-413,18,Ice);
    }
    code(digits(cursor+1,2)+" / "+digits(latest+1,2),right,101,16,Ice,1.f);
    brassRule(left,right,127);

    // Pack the received lines from the cursor backwards. The newest line
    // includes only the characters already on the radio when the log opened.
    const float body=layout.width<440.f?17.f:layout.shortLabels?18.f:21.f;
    const float leading=body+8.f;
    const float bodyWidth=right-left-2.f*body;
    const auto message=[&](int i) {
        auto text=pilotDialogueLine(g.scene(),g.story,g.pilot,i,language).text;
        if(i==latest) {
            const int visible=revealedCharacters(text,g.dialogueAge,language);
            if(visible<characterCount(text)) return firstCharacters(text,visible);
        }
        return text;
    };
    int start=cursor;
    float room=450.f;
    for(int i=cursor;i>=0;--i) {
        const float needed=91.f+wrapped(message(i),0,0,bodyWidth,body,leading,0);
        if(needed>room) break;
        room-=needed;
        start=i;
    }
    float y=134.f;
    for(int i=start;i<=cursor;++i) {
        const auto script=pilotDialogueLine(g.scene(),g.story,g.pilot,i,language);
        const auto ink=speakerInk(script.speaker);
        const auto line=message(i);
        const bool current=i==cursor;
        pilotLamp(current?Fitting::Amber:Fitting::Off,left+11,y+20,14,g.settings.glow());
        code(digits(i+1,2),left+25,y+25,13,current?Champagne:Ice);
        text(speakerName(script.speaker,language),left+52,y+27,19,ink,Type::Display);
        if(i==latest && line.size()<script.text.size()) code("RX ...",right,y+26,13,Teal,1.f);
        const float last=wrapped(line.empty()?"…":line,left+10,y+59,bodyWidth,body,leading,1,current?Paper:Ice);
        if(!current) rect(left,last+17,right-left,1,Ice,.2f);
        y=last+32;
    }
    brassRule(left,right,583);
    const auto button=[&](MenuButton b,MenuCommand command,std::string_view caption,bool enabled) {
        const bool hot=enabled && hover==command;
        consolePlate(hot?Finish::Lacquer:enabled?Finish::Blue:Finish::Glass,b,enabled?1.f:.67f,0xffffff,6);
        text(caption,b.x+b.width*.5f,b.y+27,layout.shortLabels?15.f:17.f,enabled?Ivory:Muted,Type::Japanese,.5f);
    };
    button(layout.older,MenuCommand::OlderLine,tr("↑  前へ","↑  Older"),cursor>0);
    button(layout.newer,MenuCommand::NewerLine,tr("↓  次へ","↓  Newer"),cursor<latest);
    button(layout.close,MenuCommand::History,layout.shortLabels?tr("閉じる","Close"):device==PromptDevice::Gamepad?tr("B  閉じる","B  Close"):tr("Esc  閉じる","Esc  Close"),true);
}
