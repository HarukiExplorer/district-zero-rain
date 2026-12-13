void Presentation::Impl::reviewButton(const Game& g) {
    const bool paused=g.screen==Screen::Paused;
    const auto& b=paused?PauseReviewButton:ResultReviewButton;
    const bool hot=hover==MenuCommand::OpenReview;
    const int tint=g.review.outcome()==ContactResult::Saved ? Teal : Gold;
    rect(b.x,b.y,b.width,b.height,hot?0x263847:Ink,.95f);
    stroke(b.x,b.y,b.width,b.height,tint,hot?.95f:.44f);
    key(b.x+9,b.y+(b.height-21)*.5f,62,"H / LB",tint);
    text(paused?tr("接触を確認","Review"):tr("接触リプレイ","Hit replay"),b.x+84,b.y+b.height*.5f+7,paused?17.f:19.f,hot?tint:Paper);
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
    rect(chart.x,chart.y,chart.width,chart.height,0x06101b);
    const auto edge=screen({0,0});
    const float w=g.fieldWidth*scale,h=FieldHeight*scale;
    rect(edge.x,edge.y,w,h,0x10222c);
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
    stroke(chart.x,chart.y,chart.width,chart.height,Ice,.45f);
    for(float x:{chart.x,chart.x+chart.width}) for(float y:{chart.y,chart.y+chart.height}) {
        rect(x==chart.x?x:x-23,y,23,2,Teal);
        rect(x,y==chart.y?y:y-23,2,23,Teal);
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
    const auto cause=kind==ContactKind::Hull?tr("敵機との接触","Collision"):kind==ContactKind::Funnel?tr("子機との接触","Drone"):
                     kind==ContactKind::Needle?tr("針弾","Needle"):kind==ContactKind::Diamond?tr("菱形弾","Diamond"):tr("丸弾","Orb");
    const auto& pilot=pilotInfo(g.pilot,language);
    const auto sector=std::clamp(g.sector,1,ExtraSector);
    rect(-originX/zoom,-originY/zoom,width/zoom,height/zoom,Ink);
    cover(backgrounds[sector-1],0,0,canvas,720,.5f,.55f,1.f,.14f);
    rect(0,0,canvas,720,Ink,.61f);
    const auto button=[&](MenuButton b,MenuCommand action,std::string_view label,bool enabled=true) {
        const bool hot=hover==action && enabled;
        const int accent=action==MenuCommand::PlayReview?Teal:Ice;
        rect(b.x,b.y,b.width,b.height,hot?0x24414a:Navy,.96f);
        stroke(b.x,b.y,b.width,b.height,accent,hot?.95f:enabled?.49f:.17f);
        fitted(label,b.x+b.width*.5f,b.y+b.height*.5f+6,b.width-14.f,small?17.f:16.f,
             !enabled?Muted:hot?Paper:accent,Type::Japanese,.5f);
    };
    button(area.close,MenuCommand::CloseReview,tr("H / LB   戻る","H / LB   Back"));
    const auto& track=area.track;
    const float x=track.x,end=x+track.width;
    const int ticks=static_cast<int>(std::round(1000.f*reel.timeLeft()));
    const auto clock=digits(ticks/1000)+"."+digits(ticks%1000,3)+" s";
    const int allowed=reel.rescueFrames();
    const int used=reel.rescueInput();
    const auto timing=saved?tr("喰らいボム　","Saved  ")+digits(used)+" / "+digits(allowed)+tr(" コマ"," f"):
        allowed?tr("被弾　ボム猶予 ","Bomb window  ")+digits(allowed)+tr(" コマ"," f"):std::string(tr("被弾　ボムなし","No bombs"));
    if(!small) {
        code("F L I G H T   R E C O R D E R",123,77,15,Teal);
        text(tr("接触リプレイ","Hit replay"),x,141,35,Paper,Type::Display);
        text(districts[sector-1].name.in(language),x,180,19,Ice);
        code(g.extra?"EXTRA":difficultyName(g.difficulty),end,180,18,pilot.accent,1);
        pilotPortrait(g.pilot,x,203,track.width,105,.92f);
        shape(art::FadeX,x+130,255.5f,260,105,Ink,.93f);
        code(pilot.callsign,x+20,240,14,pilot.accent);
        text(pilot.name,x+19,282,27,Paper,Type::Display);
        shape(art::Disc,x+9,348,12,12,Teal);
        text(tr("自機の判定","Hitbox"),x+28,355,18,Ice);
        shape(art::Disc,x+9,388,12,12,Red);
        text(cause,x+28,395,18,Paper);
        code("1 / 4   S P E E D",end,355,14,Muted,1);
        text(timing,end,395,16,saved?Teal:Gold,Type::Japanese,1);
        rect(x,414,track.width,1,Ice,.24f);
        text(ticks?tr("接触まで","To impact"):tr("接触の瞬間","Impact"),x,451,16,Ice);
        code(clock,end,454,25,Paper,1);
        code("REC   /   "+digits(reel.index()+1,2)+"   OF   "+digits(reel.lastIndex()+1,2),123,648,15,Muted);
    } else {
        text(tr("接触リプレイ","Hit replay"),32,57,25,Paper,Type::Display);
        code(clock,440,57,20,Ice,1);
        shape(art::Disc,42,84,9,9,Teal);
        text(tr("自機","You"),55,90,15,Ice);
        shape(art::Disc,120,84,9,9,Red);
        text(cause,134,90,15,Paper);
        text(timing,472,90,14,saved?Teal:Gold,Type::Japanese,1);
        code("1/4 SPEED",606,90,13,Muted,1);
    }
    contactChart(g,area.chart);
    const float at=track.y+track.height*.5f;
    const float length=track.width-14.f;
    const float progress=reel.lastIndex()>0?float(reel.index())/reel.lastIndex():1.f;
    rect(x+7,at-1,length,2,Ice,.3f);
    rect(x+7,at-1,length*progress,2,Teal);
    for(int i=0;i<reel.lastIndex();++i) {
        if(!reel.frame(i).shield) continue;
        const float step=length/reel.lastIndex();
        rect(x+7+step*i,at-10,step+.3f,3,ArcBlue,.80f);
    }
    for(int i=0;i<reel.lastIndex();i+=6)
        rect(x+7+length*i/reel.lastIndex(),at-5,1,11,Ice,.7f);
    rect(end-9,at-9,3,18,Gold);
    shape(art::Disc,x+7+progress*length,at,14,14,Paper);
    button(area.previous,MenuCommand::StepBack,tr("←   1コマ","←   1 f"),reel.index()>0);
    button(area.play,MenuCommand::PlayReview,reel.playing()?tr("Enter / A  停止","Enter / A  Pause"):
           reel.index()==reel.lastIndex()?tr("Enter / A  再生","Enter / A  Play"):tr("Enter / A  続き","Enter / A  Resume"),reel.lastIndex()>0);
    button(area.next,MenuCommand::StepForward,tr("1コマ   →","1 f   →"),reel.index()<reel.lastIndex());
    const bool study=g.canStudyDefeat();
    if(study || g.canRetryContact()) {
        const auto b=reviewReturnButton(small);
        const bool hot=hover==MenuCommand::RetryContact;
        const int tenths=std::max(1,int(std::round(10.f*g.contactLead())));
        const auto offset=digits(tenths/10)+"."+digits(tenths%10);
        rect(b.x,b.y,b.width,b.height,hot?0x24414a:Navy,.98f);
        rect(b.x,b.y,3,b.height,Teal);
        stroke(b.x,b.y,b.width,b.height,Teal,hot?.99f:.71f);
        key(b.x+15,b.y+(b.height-22)*.5f,61,study?"T / Y":"R / X",Teal);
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
