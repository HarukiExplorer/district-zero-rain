void Presentation::Impl::reviewButton(const Game& g) {
    const bool paused=g.screen==Screen::Paused;
    const auto& b=paused?PauseReviewButton:ResultReviewButton;
    consoleSwitch(b,MenuCommand::OpenReview,paused?tr("接触を確認","Review"):tr("接触リプレイ","Hit replay"),
                  {"H","LB"},false,paused?17.f:19.f);
}

void Presentation::Impl::contactChart(const Game& g,const MenuButton& chart) {
    const auto& reel=g.review;
    const int cursor=reel.index();
    const auto& frame=reel.frame(cursor);
    const float half=ContactReview::HalfWidth;
    const float scale=chart.width/(2.f*half);
    const auto centre=reel.viewCentre(g.fieldWidth,FieldHeight);
    const float left=centre.x-half,top=centre.y-half;
    const auto screen=[&](Vec2 p){return Vec2{chart.x+(p.x-left)*scale,chart.y+(p.y-top)*scale};};
    const auto [cx,cy]=screen(frame.player);
    const FlightRect crop{originX+chart.x*zoom,originY+chart.y*zoom,chart.width*zoom,chart.height*zoom};
    flush();
    rect(chart.x,chart.y,chart.width,chart.height,0x050e12);
    const auto edge=screen({0,0});
    const float w=g.fieldWidth*scale,h=FieldHeight*scale;
    rect(edge.x,edge.y,w,h,0x0b252a);
    shape(art::Halo,chart.x+chart.width*.5f,chart.y+chart.height*.5f,chart.width*1.75f,chart.height*1.75f,0x2f645d,.36f);
    for(float x=std::max(0.f,std::ceil(left/24.f)*24.f);x<left+2*half && x<g.fieldWidth;x+=24.f)
        rect(edge.x+x*scale,edge.y,1,h,Ice,.085f);
    for(float y=std::max(0.f,std::ceil(top/24.f)*24.f);y<top+2*half && y<FieldHeight;y+=24.f)
        rect(edge.x,edge.y+y*scale,w,1,Ice,.085f);
    stroke(edge.x,edge.y,w,h,Ice,.65f);
    // Show only the two observed paths up to the selected frame. A dash in
    // the recording (off-screen, held or not yet fired) breaks the polyline.
    const int start=std::max(0,cursor-23);
    for(int i=start+1;i<=cursor;++i) {
        const float fade=float(i-start)/float(cursor-start);
        const auto& older=reel.frame(i-1);
        const auto& newer=reel.frame(i);
        const auto a=screen(older.player), b=screen(newer.player);
        line(a.x,a.y,b.x,b.y,3.1f,Teal,.86f*fade);
        const auto* from=older.find(reel.source());
        const auto* to=newer.find(reel.source());
        if(!from || !to) continue;
        const auto p=screen(from->centre),q=screen(to->centre);
        line(p.x,p.y,q.x,q.y,3.1f,Gold,.86f*fade);
    }
    const auto hazard=[&](const ContactMark& mark,bool source) {
        const auto p=screen(mark.centre);
        const float d=2.f*scale*mark.radius;
        const bool body=mark.kind==ContactKind::Hull || mark.kind==ContactKind::Funnel;
        if(source) shape(art::Halo,p.x,p.y,d+51,d+51,Vermilion,.71f);
        shape(art::Disc,p.x,p.y,d,d,source?Red:body?0x7690a3:0x83aabd,source?1.f:body?.27f:.67f);
        shape(art::Ring,p.x,p.y,d,d,source?Gold:Ice,source?.96f:.58f);
        if(source) {
            shape(art::Disc,p.x,p.y,d*.40f,d*.40f,Paper,.95f);
            const float r=d*.5f+7.f;
            for(int hand:{-1,1}) {
                rect(p.x+hand*r-1,p.y-3,2,6,Gold);
                rect(p.x-3,p.y+hand*r-1,6,2,Gold);
            }
        }
    };
    for(const auto& mark:frame.marks) if(mark.id!=reel.source()) hazard(mark,false);
    fighter(g.pilot,cx,cy,scale,.34f);
    if(frame.shield) {
        shape(art::Halo,cx,cy,49*scale,49*scale,ArcBlue,.28f);
        shieldClock({cx,cy},21.f*scale,frame.shield,1.f);
    }
    if(const auto* source=frame.find(reel.source())) hazard(*source,true);
    const float d=2.f*PlayerHitRadius*scale;
    shape(art::Disc,cx,cy,d+2.f,d+2.f,Ink);
    shape(art::Disc,cx,cy,d,d,Teal);
    shape(art::Disc,cx,cy,d*.46f,d*.46f,Paper);
    flush(&crop);
    if(frame.shield) {
        rect(chart.x+9,chart.y+9,88,29,Navy,.94f);
        rect(chart.x+9,chart.y+9,3,29,ArcBlue);
        text(tr("無敵中","Invincible"),chart.x+26,chart.y+30,16,ArcBlue);
    }
    stroke(chart.x,chart.y,chart.width,chart.height,Brass,.79f);
    // Engraving goes on the bezel, outside the recorded hit shapes.
    for(int i=1;i<40;++i) {
        const float px=chart.x+chart.width*i/40.f,py=chart.y+chart.height*i/40.f;
        const float length=i%5?3.f:7.f;
        rect(px,chart.y-length,1,length,Champagne,.68f);
        rect(px,chart.y+chart.height,1,length,Champagne,.68f);
        rect(chart.x-length,py,length,1,Champagne,.68f);
        rect(chart.x+chart.width,py,length,1,Champagne,.68f);
    }
}

// A paper chart of the observed approach. Its horizontal axis is the
// existing frame transport. One horizontal ruling is one 24-unit square
// of the plotting glass. Blank paper means no continuous sighting.
void Presentation::Impl::contactStrip(const Game& g,const MenuButton& track) {
    const auto& reel=g.review;
    const int last=reel.lastIndex();
    const int first=reel.traceStart();
    const float a=track.x+7,b=track.x+track.width-7;
    const float top=track.y+14,base=track.y+track.height-10;
    const auto at=[&](int i){return last>0?std::lerp(a,b,float(i)/last):b;};
    const float head=at(reel.index());
    consolePlate(Finish::Case,{track.x-6,track.y,track.width+12,track.height},1,0xffffff,5);
    auto paper=artwork(ConsoleWireless);
    paper.area={118,435,1610,643};
    if(paper.texture.IsValid())
        image(paper,(a+b)*.5f,track.y+track.height*.5f,track.width+1.f,track.height-12.f);
    else rect(a-7,track.y+6,track.width,track.height-12.f,Ivory);
    std::array<float,ContactReview::Frames> gap{};
    float peak=0;
    for(int i=first;i<=last;++i) {
        gap[i]=reel.clearance(i,PlayerHitRadius).value_or(-1.f);
        peak=std::max(peak,gap[i]);
    }
    const int lines=std::max(2,int(std::ceil(peak/24.f)));
    const auto ordinate=[&](int i){return std::lerp(base,top,gap[i]/(24.f*lines));};
    for(int i=0;i<=lines;++i)
        rect(a,std::lerp(base,top,float(i)/lines),b-a,1,Sepia,i?.25f:.6f);
    for(int i=0;i<=last;++i) {
        if(i%3==0)rect(at(i),top,1,base-top,Sepia,i%12?.15f:.36f);
        if(i<last && reel.frame(i).shield)
            rect(at(i),top-5,at(i+1)-at(i)+.4f,3,0x155484,.88f);
    }
    const float start=at(first);
    rect(start,top-2,1,base-top+5,Sepia,.8f);
    for(int i=first;i<=last;++i) {
        if(gap[i]<0)continue;
        const float x=at(i),y=ordinate(i);
        if(i>first && gap[i-1]>=0)
            line(at(i-1),ordinate(i-1),x,y,2.1f,LacquerInk,.96f);
        if(i==first || i==last || i%6==0)
            shape(art::Disc,x,y,i==last?7.f:4.f,i==last?7.f:4.f,LacquerInk);
    }
    if(hover==MenuCommand::SeekReview && hoverMark>=0 && hoverMark<=last && hoverMark!=reel.index()) {
        const float x=at(hoverMark);
        for(float y=top-3;y<base;y+=6.f) rect(x-.8f,y,1.6f,4,JadeInk);
        if(hoverMark>=first && gap[hoverMark]>=0) shape(art::Ring,x,ordinate(hoverMark),10,10,JadeInk);
    }
    rect(head-1.f,top-6,2,base-top+11,Ink,.88f);
    fitting(Fitting::Knob,head,track.y+6,16,1.f,.12f*reel.index());
    if(reel.index()>=first && gap[reel.index()]>=0.f) {
        const auto y=ordinate(reel.index());
        shape(art::Disc,head,y,10,10,Ink);
        shape(art::Disc,head,y,6,6,reel.index()==last?Vermilion:Teal);
    }
}

void Presentation::Impl::contactReview(const Game& g) {
    const int width=context->window->GetWidth(),height=context->window->GetHeight();
    const auto area=reviewLayout(width,height);
    const bool small=area.view.compact;
    zoom=area.view.scale; originX=area.view.x; originY=area.view.y;
    const float canvas=small?640.f:1280.f;
    const auto& reel=g.review;
    const bool saved=reel.outcome()==ContactResult::Saved;
    const auto* source=reel.frame(reel.lastIndex()).find(reel.source());
    const auto kind=source?source->kind:ContactKind::Orb;
    const auto cause=kind==ContactKind::Hull?(small?tr("敵機","Hull"):tr("敵機との接触","Collision")):
                     kind==ContactKind::Funnel?tr(small?"子機":"子機との接触","Drone"):
                     kind==ContactKind::Needle?tr("針弾","Needle"):kind==ContactKind::Diamond?tr("菱形弾","Diamond"):tr("丸弾","Orb");
    const auto& pilot=pilotInfo(g.pilot,language);
    const auto sector=std::clamp(g.sector,1,ExtraSector);
    rect(-originX/zoom,-originY/zoom,width/zoom,height/zoom,Ink);
    const float left=-originX/zoom,top=-originY/zoom;
    cover(backgrounds[sector-1],left,top,width/zoom,height/zoom,.5f,.55f,1.f,.39f);
    rect(left,top,width/zoom,height/zoom,Ink,.44f);
    if(!small) consolePlate(Finish::Case,{652,19,548,682},1,0xffffff,21);
    else consolePlate(Finish::Glass,{5,7,canvas-10,710},1,0xffffff,10);
    const auto& chart=area.chart;
    consolePlate(Finish::Case,{chart.x-23,chart.y-23,chart.width+46,chart.height+46},1,0xffffff,14);
    const auto button=[&](MenuButton b,MenuCommand action,std::string_view label,bool enabled=true) {
        const bool hot=hover==action && enabled;
        const bool main=action==MenuCommand::PlayReview && enabled;
        consolePlate(main?Finish::Lacquer:hot?Finish::Ceramic:enabled?Finish::Blue:Finish::Glass,
                     b,enabled?1.f:.82f,0xffffff,9);
        fitted(label,b.x+b.width*.5f,b.y+b.height*.5f+6,b.width-24.f,small?18.f:17.f,
               !enabled?Muted:hot && !main?Ink:Ivory,Type::Japanese,.5f);
    };
    consoleSwitch(area.close,MenuCommand::CloseReview,tr("戻る","Back"),{"H","LB"},false,17);
    const auto& track=area.track;
    const float x=track.x,end=x+track.width;
    // A swept contact can occur less than half a millisecond after the
    // preceding frame. Only the actual impact lights the red indicator.
    const int ticks=reel.index()==reel.lastIndex()?0:std::max(1,int(std::round(1000.f*reel.timeLeft())));
    const auto clock=digits(ticks/1000)+"."+digits(ticks%1000,3)+" s";
    const int allowed=reel.rescueFrames();
    const int used=reel.rescueInput();
    const auto timing=saved?tr("喰らいボム　","Saved  ")+digits(used)+" / "+digits(allowed)+tr(" コマ"," f"):
        allowed?tr("被弾　ボム猶予 ","Bomb window  ")+digits(allowed)+tr(" コマ"," f"):std::string(tr("被弾　ボムなし","No bombs"));
    if(!small) {
        fitting(Fitting::Spool,140,51,57,1.f,.115f*reel.index());
        code("F L I G H T   R E C O R D E R",188,57,16,Champagne);
        brassRule(474,580,51);
        pilotLamp(!ticks?Fitting::Ruby:reel.playing()?Fitting::Amber:Fitting::Turquoise,602,51,22,g.settings.glow());
        stationBadge(sector,x+30,80,62);
        text(tr("接触リプレイ","Hit replay"),x+78,92,33,Ivory,Type::Display);
        brassRule(x,end,128);
        fitted(districts[sector-1].name.in(language),x,171,293,23,Ivory,Type::Display);
        code(g.extra?"EXTRA":difficultyName(g.difficulty),end,171,18,pilot.accent,1);
        consolePlate(Finish::Glass,{x-6,197,track.width+12,117},1,0xffffff,7);
        pilotPortrait(g.pilot,x,203,track.width,105,.92f);
        shape(art::FadeX,x+130,255.5f,260,105,Ink,.93f);
        code(pilot.callsign,x+20,240,14,pilot.accent);
        text(pilot.name,x+19,282,27,Paper,Type::Display);
        shape(art::Disc,x+9,348,12,12,Teal);
        text(tr("自機の判定","Hitbox"),x+28,355,18,Ice);
        shape(art::Disc,x+9,388,12,12,Red);
        text(cause,x+28,395,18,Paper);
        code("1 / 4   S P E E D",end,355,14,Ice,1);
        text(timing,end,395,16,saved?Teal:Gold,Type::Japanese,1);
        brassRule(x,end,414);
        shape(art::Disc,x+8,440,9,9,Vermilion);
        text(tr("判定の間隔","Clearance"),x+23,447,17,Paper);
        text(ticks?tr("接触まで","To impact"):tr("接触の瞬間","Impact"),end-143,447,16,Ice,Type::Japanese,1);
        code(clock,end,449,23,Paper,1);
        code("REC    "+digits(reel.index()+1,2)+" / "+digits(reel.lastIndex()+1,2),123,671,17,Champagne);
    } else {
        fitting(Fitting::Spool,52,46,45,1.f,.115f*reel.index());
        text(tr("接触リプレイ","Hit replay"),90,55,25,Ivory,Type::Display);
        code(clock,440,57,20,Ice,1);
        shape(art::Disc,39,89,12,12,Teal);
        text(tr("自機","You"),54,95,16,Ice);
        shape(art::Disc,549,89,12,12,Red);
        fitted(cause,562,95,59,16,Ivory);
        fitted(timing,320,85,367,16,saved?Teal:Gold,Type::Japanese,.5f);
        fitted(tr("間隔","Gap"),54,520,60,16,Gold,Type::Japanese,.5f);
        code("1/4",54,480,20,Ice,.5f);
        code(digits(reel.index()+1,2),580,480,20,Champagne,.5f);
    }
    contactChart(g,area.chart);
    const auto cue=[&](MenuButton b,MenuCommand target,int frame,std::string_view label,bool before) {
        const bool here=frame==reel.index();
        const float mid=b.x+b.width*.5f,cy=b.y+b.height*.5f;
        const bool hot=hover==target;
        const int ink=here?Ink:hot?Ivory:Champagne;
        consolePlate(here?Finish::Ceramic:hot?Finish::Blue:Finish::Glass,b,1,0xffffff,7);
        const float dx=small?mid:b.x+22,dy=small?cy-13:cy;
        const float sign=before?-1.f:1.f;
        line(dx,dy-7*sign,dx,dy+7*sign,2,ink);
        for(float side:{-1.f,1.f}) line(dx,dy+7*sign,dx+side*6,dy+sign,2,ink);
        fitted(label,small?mid:mid+11,cy+(small?21:6),b.width-(small?19:46),17,ink,Type::Japanese,.5f);
    };
    cue(area.trace,MenuCommand::TraceStart,reel.traceStart(),tr("追跡","Trace"),true);
    cue(area.impact,MenuCommand::TraceImpact,reel.lastIndex(),tr("接触","Impact"),false);
    contactStrip(g,track);
    button(area.previous,MenuCommand::StepBack,tr("←   1コマ","←   1 f"),reel.index()>0);
    const auto action=reel.playing()?tr("停止","Pause"):reel.index()==reel.lastIndex()?tr("再生","Play"):tr("続き","Resume");
    button(area.play,MenuCommand::PlayReview,std::string(ConfirmKey.label(device))+"  "+action,reel.lastIndex()>0);
    button(area.next,MenuCommand::StepForward,tr("1コマ   →","1 f   →"),reel.index()<reel.lastIndex());
    const bool study=g.canStudyDefeat();
    if(study || g.canRetryContact()) {
        const auto b=reviewReturnButton(small);
        const bool hot=hover==MenuCommand::RetryContact;
        const int tenths=std::max(1,int(std::round(10.f*g.contactLead())));
        const auto offset=digits(tenths/10)+"."+digits(tenths%10);
        consolePlate(Finish::Blue,b,1,hot?0xffffff:0xd9d9d9,8);
        controlKey(b.x+15,b.y+(b.height-25)*.5f,61,(study?KeyLegend{"T","Y"}:KeyLegend{"R","X"}).label(device),hot);
        fitted((english() ? (study?"Practice from ":"Rewind to ")+offset+" s before impact" :
              "接触の "+offset+(study?" 秒前から練習する":" 秒前からやり直す")),
             b.x+97,b.y+b.height*.5f+7,b.width-145.f,19,hot?Teal:Paper);
        const float cy=b.y+b.height*.5f;
        for(int i=0;i<2;++i) {
            const float x=b.x+b.width-29-i*7;
            line(x,cy,x+5,cy-6,1.7f,Teal);
            line(x,cy,x+5,cy+6,1.7f,Teal);
        }
    }
}
