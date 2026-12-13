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
    insignia(l+1,34,29,Red);
    code("DISTRICT ZERO  /  SOUND ARCHIVE",l+40,55,14,Paper);
    text(tr("音楽室","Music room"),l-2,119,english()?(view.compact?40.f:46.f):49.f,Paper,Type::Display);
    const float countRight=view.compact?l+159:r-3;
    const float countY=view.compact?173.f:116.f;
    code("TRACKS",countRight-93,countY-1,13,Ice,1);
    code(digits(room.records.count(),2)+" / "+digits(music::TrackCount),countRight,countY,19,Teal,1);
    for(int i=0;i<music::ListeningRoom::tabs;++i) {
        const auto b=layout.tab(i);
        const bool chosen=room.tab()==i,hot=hover==musicTab(i);
        rect(b.x,b.y,b.width,b.height,chosen?0x264449:hot?0x142d34:Ink,.91f);
        rect(b.x,b.y+b.height-2,b.width,chosen?2:1,chosen||hot?Teal:Ice,chosen?.96f:hot?.7f:.29f);
        text(sides[i].in(language),b.x+b.width*.5f,b.y+25,17,chosen?Paper:Ice,Type::Japanese,.5f);
        if(chosen) {
            for(int sign:{-1,1}) {
                const float cx=b.x+b.width*.5f+sign*(b.width*.5f-10.f);
                for(int a:{-1,1}) line(cx,b.y+19,cx-sign*4,b.y+19+a*4,1.4f,Teal);
            }
        }
    }
    const int rows=music::ListeningRoom::rows(room.tab());
    for(int i=0;i<rows;++i) {
        const auto track=music::Track(music::ListeningRoom::first(room.tab())+i);
        const bool known=room.records.owns(track);
        const bool selected=room.cursor==track,hot=hover==musicRow(i);
        const auto b=layout.row(i);
        const float cy=b.y+b.height*.5f;
        const int accent=known?Teal:Gold;
        rect(l,b.y,w,b.height,selected?0x18383f:hot?Navy:Ink,selected?.93f:hot?.98f:.79f);
        rect(l,b.y+b.height-1,w,1,Ice,selected?.29f:.11f);
        if(selected || hot) {
            rect(l,b.y,3,b.height,accent,selected?1.f:.55f);
            stroke(l,b.y,w,b.height,accent,selected?.59f:.31f);
        }
        code(digits(int(track)+1,2),l+18,cy+5,15,track==room.playing?Teal:selected?Paper:Muted);
        if(known) {
            fitted(titles[track].in(language),l+60,cy+6,w-154,18,selected?Paper:Ice);
            if(track==room.playing) {
                for(int sign:{-1,1}) line(r-26,cy,r-36,cy+sign*6,1.9f,Teal);
                line(r-36,cy-6,r-36,cy+6,1.9f,Teal);
            } else if(selected || hot) key(r-81,cy-11,68,"ENTER/A",Teal);
        } else {
            const int district=room.tab()==1 ? i+1 : i;
            const auto name=district==ExtraSector ? std::string("Extra") :
                (english() ? "District "+digits(district,2) : "第"+digits(district,1)+"区");
            const std::string hint=room.tab()==2 ? tr("本編でこの結末を迎える","Reach this ending in the story") :
                room.tab()==1 ? (english()?"Face the "+name+" boss":name+"のボスと交戦する") :
                (english()?"Enter "+name:name+"を飛行する");
            fitted(hint,l+60,cy+6,w-122,16,selected?Ice:Muted);
            const float cx=r-31;
            const int tint=selected?Gold:Muted;
            shape(art::Ring,cx,cy-3,12,12,tint);
            rect(cx-7,cy-2,14,10,tint);
            rect(cx-1,cy+1,2,4,Ink);
        }
    }
    const auto& head=room.head;
    const bool ready=head.track==room.playing && head.end>0.0;
    const float time=ready ? float(head.seconds) : 0.f;
    const float progress=ready ? std::clamp(float(head.seconds/head.end),0.f,1.f) : 0.f;
    const bool silent=muted || g.settings.music()==0;
    const int lamp=silent?Gold:Teal;
    rect(l,550,w,84,Ink,.89f);
    rect(l,550,w,1,Ice,.45f);
    code(silent?"MUTED":ready?"NOW PLAYING":"LOADING",l+96,575,14,lamp);
    if(ready) code(clockText(time)+" / "+clockText(float(head.end)),r-17,575,15,Ice,1);
    fitted(titles[room.playing].in(language),l+96,609,w-112,21);
    // A take-up reel fills as the other empties. The two spindles turn
    // with the selected voice, including a repeat across its loop seam.
    const float tape=l+15;
    stroke(tape,570,64,39,Ice,.69f);
    rect(tape+1,571,62,4,lamp,.85f);
    rect(tape+7,603,50,2,Ice,.57f);
    for(int spool=0;spool<2;++spool) {
        const float cx=tape+17+30*spool,cy=589;
        const float size=12+12*std::sqrt(spool?progress:1.f-progress);
        shape(art::Disc,cx,cy,size,size,Ice,.36f);
        shape(art::Disc,cx,cy,11,11,Ink);
        shape(art::Ring,cx,cy,10,10,lamp);
        for(int j=0;j<3;++j) {
            const float a=time*1.5f+2*Pi*j/3;
            line(cx+1.7f*std::cos(a),cy+1.7f*std::sin(a),cx+4.1f*std::cos(a),cy+4.1f*std::sin(a),1.45f,lamp);
        }
    }
    rect(l,631,w,3,Ice,.34f);
    if(ready) rect(l,631,w*progress,3,lamp);
    const auto button=[&](int index,MenuCommand id,std::string_view hint,std::string_view caption) {
        const auto b=layout.footer(index);
        const bool hot=hover==id;
        rect(b.x,b.y,b.width,b.height,hot?0x173841:Ink,.87f);
        stroke(b.x,b.y,b.width,b.height,hot?Teal:Ice,hot?.88f:.33f);
        key(b.x+9,b.y+9,51,hint,hot?Teal:Ice);
        fitted(caption,b.x+65+(b.width-72)*.5f,b.y+26,b.width-73,16,hot?Teal:Paper,Type::Japanese,.5f);
    };
    button(0,MenuCommand::RepeatMode,"T / Y",room.records.sequence?tr("連続再生","Play all"):tr("一曲リピート","Repeat one"));
    button(1,MenuCommand::CoverArt,"H / LB",tr("絵を見る","View art"));
    button(2,MenuCommand::ReturnToTitle,"ESC/B",tr("戻る","Back"));
}
