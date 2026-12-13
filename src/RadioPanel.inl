void Presentation::Impl::radioControls(const Game& g,const RadioLayout& layout,bool takeoff,bool revealed,int tint) {
    const auto button=[&](const MenuButton& b,MenuCommand item,std::string_view keys,std::string_view label) {
        const bool lit=hover==item || (item==MenuCommand::HoldSkip && g.radio.held>0.f);
        const float keyWidth=layout.shortLabels?32.f:49.f;
        if(lit) rect(b.x,b.y,b.width,b.height,Teal,.11f);
        stroke(b.x,b.y+8,keyWidth,21,lit?Teal:Ice,.55f);
        code(keys,b.x+keyWidth*.5f,b.y+23,layout.shortLabels?11.f:12.f,lit?Teal:Ice,.5f);
        const float start=keyWidth+(layout.shortLabels?6.f:10.f);
        fitted(label,b.x+start,b.y+24,b.width-start,layout.shortLabels?14.f:15.f,lit?Paper:Ice);
    };
    button(layout.history,MenuCommand::History,layout.shortLabels?"L/Y":"L / Y",layout.shortLabels?tr("履歴","Log"):tr("通信履歴","Radio log"));
    button(layout.skip,MenuCommand::HoldSkip,layout.shortLabels?"E/X":"E / X",layout.width<440.f?tr("長押し送り","Hold skip"):tr("長押しでスキップ","Hold to skip"));
    if(g.radio.held>0.f) {
        const auto& b=layout.skip;
        rect(b.x,b.y+b.height-3,b.width,3,Ice,.24f);
        rect(b.x,b.y+b.height-3,b.width*g.radio.held/RadioPlayback::HoldTime,3,Teal);
    }
    const float hintY=layout.bottom-24;
    const float hintX=layout.width-layout.margin-layout.pad-13;
    const auto action=takeoff?tr("出撃","Fly"):tr("次へ","Next");
    const auto keys=layout.width<480.f?"A  ":layout.shortLabels?"Enter / A　":tr("クリック / Enter / A　","Click / Enter / A  ");
    text(std::string(keys)+action,hintX,hintY,15,Ice,Type::Japanese,1,revealed?1.f:.42f);
    if (revealed) {
        const float chevron=hintX+9+2*wave(clock*3.f);
        line(chevron,hintY-11,chevron+6,hintY-6,1.4f,tint);
        line(chevron+6,hintY-6,chevron,hintY-1,1.4f,tint);
    }
}

void Presentation::Impl::transmissionLog(const Game& g,const RadioLayout& layout) {
    const auto& panel=layout.panel;
    const float left=panel.x+layout.pad,right=panel.x+panel.width-layout.pad;
    const int count=int(dialogueFor(g.scene(),g.story).size());
    if(!count) return;
    const int latest=std::clamp(g.dialogueLine,0,count-1);
    const int cursor=std::clamp(g.radio.cursor,0,latest);
    rect(0,0,layout.width,720,Ink,.64f);
    rect(panel.x,panel.y,panel.width,panel.height,Ink,.98f);
    stroke(panel.x,panel.y,panel.width,panel.height,Ice,.4f);
    rect(panel.x,panel.y,4,74,Teal);
    text(tr("通信履歴","Radio log"),left,103,layout.shortLabels?24.f:28.f,Paper);
    if(!layout.shortLabels) {
        code("FLIGHT  /  COMMS",left+138,100,14,Teal);
        const auto name=g.screen==Screen::Prologue?(g.extra?tr("翌朝・堤防駅","Levee Station at Dawn"):tr("堤防駅","Levee Station")):
            g.epilogue?(g.extra?tr("暁の観測環","Dawn Observatory"):tr("夜明けの零番街","Sunrise in District Zero")):districts[g.sector-1].name.in(language);
        fitted(name,left+314,101,right-left-413,18,Ice);
    }
    code(digits(cursor+1,2)+" / "+digits(latest+1,2),right,101,16,Ice,1.f);
    rect(left,127,right-left,1,Ice,.31f);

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
        if(current) rect(left,y+10,3,18,ink);
        code(digits(i+1,2),left+10,y+26,13,current?Paper:Muted);
        text(speakerName(script.speaker,language),left+42,y+27,18,ink);
        if(i==latest && line.size()<script.text.size()) code("RX ...",right,y+26,13,Teal,1.f);
        const float last=wrapped(line.empty()?"…":line,left+10,y+59,bodyWidth,body,leading,1,current?Paper:Ice);
        if(!current) rect(left,last+17,right-left,1,Ice,.2f);
        y=last+32;
    }
    rect(left,583,right-left,1,Ice,.31f);
    const auto button=[&](MenuButton b,MenuCommand command,std::string_view caption,bool enabled) {
        const bool hot=enabled && hover==command;
        rect(b.x,b.y,b.width,b.height,hot?0x1e434c:Navy,enabled?.95f:.38f);
        stroke(b.x,b.y,b.width,b.height,hot?Teal:Ice,enabled?.65f:.18f);
        text(caption,b.x+b.width*.5f,b.y+27,layout.shortLabels?15.f:17.f,enabled?Paper:Muted,Type::Japanese,.5f);
    };
    button(layout.older,MenuCommand::OlderLine,tr("↑  前へ","↑  Older"),cursor>0);
    button(layout.newer,MenuCommand::NewerLine,tr("↓  次へ","↓  Newer"),cursor<latest);
    button(layout.close,MenuCommand::History,layout.shortLabels?tr("閉じる","Close"):tr("Esc  閉じる","Esc  Close"),true);
}
