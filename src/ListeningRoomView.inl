// Drawn on the same logical canvas as the title and its pointer targets.
// Cover mode fits the whole illustration, even on a portrait monitor.
void Presentation::Impl::listeningRoom(const Game& g,bool muted) {
    const auto& room=g.listening;
    const float windowWidth=float(context->window->GetWidth()),windowHeight=float(context->window->GetHeight());
    const auto view=practiceViewport(int(windowWidth),int(windowHeight));
    zoom=view.scale; originX=view.x; originY=view.y;
    const TapeLayout layout{view.compact};
    const float left=-originX/zoom,top=-originY/zoom,span=windowWidth/zoom,height=windowHeight/zoom;
    const auto sleeve=artwork(TapeSleeve);
    rect(left,top,span,height,Ink);
    if(sleeve.texture.IsValid()) {
        const float sw=float(sleeve.area.right),sh=float(sleeve.area.bottom);
        float x=left,y=top,w=span,h=height;
        if(room.cover) {
            const float fit=std::min(span/sw,height/sh);
            w=sw*fit; h=sh*fit;
            x+=(span-w)*.5f; y+=(height-h)*.5f;
        } else if(view.compact) {
            // Keep the face in the clear above the track list, including
            // very tall windows whose logical canvas has a large top inset.
            h=span*sh/sw;
            y=std::max(top,184.f-h*.66f);
        }
        const float fx=.41f,fy=.23f;
        if(canopyPipeline && rainConstants.IsValid() && rainQuad) {
            const float scale=std::max(w/sw,h/sh);
            const float rx=w/(sw*scale),ry=h/(sh*scale);
            const std::array<float,RainConstants> values{
                -1.f+2.f*(x-left)/span,1.f-2.f*(y-top)/height,2.f*w/span,-2.f*h/height,
                fx*(1.f-rx),fy*(1.f-ry),rx,ry,
                clock,g.settings.glow(),1.f
            };
            drawIllustration(sleeve,canopyPipeline.get(),rainConstants,values);
        } else cover(TapeSleeve,x,y,w,h,fx,fy);
        if(!room.cover && view.compact) {
            shape(art::FadeY,320,y+39,span,80,Ink,.96f);
            shape(art::FadeY,320,y+h-83,span,168,Ink,1.f,Pi);
            rect(left,y+h-1,span,top+height-y-h+1,Ink);
        }
    }
    if(room.cover) return;
    const auto l=layout.left(),w=layout.width(),r=l+w;
    const float fade=(view.compact?401.f:r+125)-left;
    shape(art::FadeX,left+fade*.5f,360,fade,height,Ink,.79f);
    if(!view.compact) shape(art::FadeY,left+span*.5f,649-top*.5f,span,144-top,Ink,.6f,Pi);

    constexpr std::array<Phrase,music::TrackCount> titles{{
        {"ケルトの弾幕","Celtic Danmaku"},
        {"終電を探して","Looking for the Last Train"},
        {"雨を切って避難列車と並走","Racing the Evacuation Train Through Rain"},
        {"雨雲の中の通信塔","A Relay Tower in the Clouds"},
        {"潮門のレバー","The Floodgate Lever"},
        {"二重螺旋","Double Helix"},
        {"晴れた朝の雨量計","A Rain Gauge on a Clear Morning"},
        {"遮断機はまだ上がらない","The Crossing Gate Is Still Down"},
        {"架線を渡る黒い翼","Black Wings Over the Wires"},
        {"塔が返した三つの音","Three Notes Echo from the Tower"},
        {"水圧の向こうに一歩","One Step Against the Current"},
        {"最後の署名","The Last Signature"},
        {"十枚の鏡に、ひとつの空","Ten Mirrors, One Sky"},
        {"朝、名前を書く","Morning, Write Your Name"},
        {"七両目の声","Voices in Car Seven"},
        {"二度のノック","Two Knocks"},
        {"折り返しの始発","The First Train Back"}
    }};
    constexpr std::array<Phrase,3> sides{{
        {"道中","Districts"},{"ボス","Bosses"},{"エンディング","Endings"}
    }};
    const bool compact=view.compact;
    const float glow=g.settings.glow();
    fitting(Fitting::Wing,l+43,34,86);
    code("SOUND ARCHIVE",l+101,39,15,Champagne);
    text(tr("音楽室","Music room"),l,compact?97:94,compact?38:46,Ivory,Type::Display);
    const float countX=compact?l:r-157, countY=compact?113:61;
    consolePlate(Finish::Glass,{countX,countY,157,40},1,0xffffff,6);
    code("TRACKS",countX+12,countY+24,13,Champagne);
    code(digits(room.records.count(),2)+" / "+digits(music::TrackCount),countX+142,countY+25,17,Paper,1);
    const float y=layout.tab(0).y;
    consolePlate(Finish::Case,{l-18,y-17,w+36,662-y},1.f,0xffffff,12);
    for(int i=0;i<music::ListeningRoom::tabs;++i) {
        const auto b=layout.tab(i);
        const bool chosen=room.tab()==i,hot=hover==musicTab(i);
        consolePlate(chosen?Finish::Lacquer:Finish::Blue,b,1,chosen||hot?0xffffff:0xc7cfcd,6);
        pilotLamp(chosen?Fitting::Amber:hot?Fitting::Turquoise:Fitting::Off,b.x+19,b.y+20,15,glow);
        fitted(sides[i].in(language),b.x+b.width*.5f+9,b.y+26,b.width-44,17,chosen?Ivory:Paper,Type::Japanese,.5f);
    }
    const int rows=music::ListeningRoom::rows(room.tab());
    for(int i=0;i<rows;++i) {
        const auto track=music::Track(music::ListeningRoom::first(room.tab())+i);
        const bool known=room.records.owns(track),playing=track==room.playing;
        const bool selected=room.cursor==track,hot=hover==musicRow(i);
        const auto b=layout.row(i);
        const float cy=b.y+b.height*.5f;
        if(selected || hot) consolePlate(selected?Finish::Ceramic:Finish::Blue,b,1,0xffffff,5);
        else if(i>0) rect(l+14,b.y-1,w-28,1,Brass,.23f);
        const int ink=selected?0x34180e:playing?Ivory:known?Paper:Ice;
        code(digits(int(track)+1,2),l+17,cy+5,15,selected?0x884123:Champagne);
        if(known) {
            const bool cue=(selected || hot) && !playing;
            fitted(titles[track].in(language),l+54,cy+6,w-(cue?143.f:111.f),18,ink);
            if(playing) {
                fitting(Fitting::Speaker,r-27,cy,29);
                if(!muted && g.settings.music()>0)
                    pilotLamp(Fitting::Turquoise,r-45,cy,11,glow);
            } else if(cue) controlKey(r-77,cy-12,65,ConfirmKey.label(device),!selected);
        } else {
            const int district=room.tab()==1 ? i+1 : i;
            const auto name=district==ExtraSector ? std::string("Extra") :
                (english() ? "District "+digits(district,2) : "第"+digits(district,1)+"区");
            const std::string hint=room.tab()==2 ? tr("本編でこの結末を迎える","Reach this ending in the story") :
                room.tab()==1 ? (english()?"Face the "+name+" boss":name+"のボスと交戦する") :
                (english()?"Enter "+name:name+"を飛行する");
            fitted(hint,l+54,cy+6,w-106,16,ink);
            const float cx=r-27;
            const int tint=selected?0x67311a:Brass;
            shape(art::Ring,cx,cy-3,12,12,tint);
            rect(cx-7,cy-2,14,10,tint);
            rect(cx-1,cy+1,2,4,selected?Ivory:Ink);
        }
    }
    if(rows<7) panelEmblem(l+55,(layout.row(rows).y+503.f)*.5f,w-110.f,.73f);
    const auto& head=room.head;
    const bool ready=head.track==room.playing && head.end>0.0;
    const float time=ready ? float(head.seconds) : 0.f;
    const float progress=ready ? std::clamp(float(head.seconds/head.end),0.f,1.f) : 0.f;
    const bool silent=muted || !g.settings.music();
    const int lamp=silent?Gold:Teal;
    brassRule(l+4,r-4,506);
    consolePlate(Finish::Glass,{l+2,513,156,80},1,0xffffff,7);
    consolePlate(Finish::Glass,{l+163,513,w-164,121},1,0xffffff,7);
    // Tape has a fixed thickness, so wound area (not radius) follows
    // elapsed audio. Integrate inverse radius for constant tape speed.
    const float hub=8.f,full=27.f;
    for(int spool=0;spool<2;++spool) {
        const float cx=l+45+70*spool,cy=549;
        const float radius=std::sqrt(hub*hub+(full*full-hub*hub)*(spool?progress:1.f-progress));
        const float angle=37.f*time/(radius+(spool?hub:full));
        const float edge=cx+(spool?radius:-radius);
        const float roller=cx+(spool?21.f:-21.f);
        shape(art::Disc,cx,cy,59,59,Ink);
        shape(art::Disc,cx,cy,2*radius,2*radius,0x905139);
        shape(art::Disc,cx,cy,2*radius-2,2*radius-2,0x402126);
        line(edge,cy,roller,580,1.8f,0xb77a51);
        fitting(Fitting::Spool,cx,cy,56,1,angle);
        shape(art::Disc,roller,580,7,7,Champagne);
    }
    line(l+24,580,l+136,580,1.8f,0xb77a51);
    rect(l+68,578,24,6,Brass);
    const bool several=room.records.count()>1;
    for(bool next:{false,true}) {
        const auto b=layout.wind(next);
        const bool hot=hover==(next?MenuCommand::NextTape:MenuCommand::PreviousTape);
        consolePlate(hot?Finish::Lacquer:Finish::Blue,b,1,several?0xffffff:0x8a8a84,6);
        const int ink=several?Ivory:Muted;
        const float cx=b.x+(next?55.f:20.f);
        const float sign=next?1.f:-1.f;
        for(int i=0;i<8;++i) rect(cx+sign*(i-4),b.y+12+.7f*i,1.2f,12-1.4f*i,ink);
        rect(cx+sign*7-1,b.y+12,2,12,ink);
        code((next?KeyLegend{"X","RT"}:KeyLegend{"Z","LT"}).label(device),b.x+(next?26:49),b.y+22,13,ink,.5f);
    }
    const float x=l+179;
    pilotLamp(silent?Fitting::Amber:ready?Fitting::Turquoise:Fitting::Off,x+6,537,14,glow);
    code(silent?"MUTED":ready?"NOW PLAYING":"LOADING",x+21,542,13,lamp);
    if(ready) code(clockText(time)+" / "+clockText(float(head.end)),r-17,542,14,Ice,1);
    fitted(titles[room.playing].in(language),x,578,r-x-15,23,Ivory,Type::Display);
    const float tapeWidth=r-18-x;
    for(int k=0;k<=40;++k) {
        const float tick=k%5?3.f:7.f;
        rect(x+k*tapeWidth/40,598-tick,1,tick,Brass,.8f);
    }
    rect(x,603,tapeWidth,4,Ink);
    if(ready) {
        rect(x,604,tapeWidth*progress,2,lamp);
        const float pointer=x+progress*tapeWidth;
        rect(pointer-1,590,2,21,Red);
        shape(art::Solid,pointer,611,6,6,Champagne,1,Pi*.25f);
    }
    consoleSwitch(layout.footer(0),MenuCommand::RepeatMode,
                  room.records.sequence?tr("連続再生","Play all"):tr("一曲リピート","Repeat one"),{"T","Y"},false,16);
    consoleSwitch(layout.footer(1),MenuCommand::CoverArt,tr("絵を見る","View art"),{"H","LB"},false,16);
    consoleSwitch(layout.footer(2),MenuCommand::ReturnToTitle,tr("戻る","Back"),CancelKey,false,16);
}
