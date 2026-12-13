void Presentation::Impl::practiceEncounter(const Game& g,int preview) {
    constexpr float x=598,y=100,w=610,h=376;
    const auto& area=districts[preview-1];
    const auto& plan=g.practicePlan;
    const auto& target=plan.opponent(preview);
    const int accent=plan.direct()?target.accent:area.accent;
    const int first=preview==g.practiceSector?plan.firstBar:1;
    const bool mid=plan.interceptor();
    rect(x,y,w,h+165,Ink,.96f);
    cover(backgrounds[preview-1],x,y,w,h,.53f,.43f,1.03f,plan.direct()?.74f:.92f);
    shape(art::FadeX,x+w*.5f,y+h*.5f,w,h,Ink,.88f);
    rain(x,y,w,h,29,clock,.16f);
    if(plan.direct()) {
        // Keep the pilot's face and the readable silhouette of their craft
        // together while switching between the two interception points.
        auto pilot=artwork(mid?midbossPilots[preview-1]:enemyPilots[preview-1]);
        if(pilot.texture.IsValid()) {
            const float scale=std::min(322.f/pilot.area.right,675.f/pilot.area.bottom);
            pilot.area.bottom=std::min(pilot.area.bottom,int((h-7.f)/scale));
            const float ph=pilot.area.bottom*scale;
            image(pilot,x+w-165,y+h-ph*.5f,pilot.area.right*scale,ph);
        }
        const float cx=x+154,cy=y+163;
        shape(art::Halo,cx,cy,265,228,accent,.21f);
        for(int i=0;i<4;++i) {
            const float angle=i*Pi*.5f;
            arc(cx,cy,109,109,angle+.14f+clock*.11f,Pi*.33f,1.2f,accent,.66f);
            arc(cx,cy,103,103,angle-.21f-clock*.18f,.19f,2.2f,Ice,.54f);
        }
        const auto hull=bossArtwork(mid?EnemyKind::Midboss:EnemyKind::Boss,preview);
        const int sw=hull.area.right-hull.area.left,sh=hull.area.bottom-hull.area.top;
        if(sw>0 && sh>0) {
            const float scale=std::min((mid?154.f:216.f)/sw,154.f/sh);
            const float up=cy+3.6f*std::sin(1.55f*clock);
            image(hull,cx+1,up+7,sw*scale,sh*scale,Ink,.60f);
            image(hull,cx,up,sw*scale,sh*scale,0xffffff);
        }
    } else {
        // Track the pilot's formation over this district without firing at
        // the player on a menu screen.
        const auto ship=artwork(Ship);
        for(int i:{-1,1,0}) {
            const float cx=x+145.f+i*67.f,cy=y+143.f+std::abs(i)*58.f+3.f*std::sin(clock*1.2f+i*.4f);
            const float scale=i?.63f:1.f;
            for(int wing:{-1,1}) {
                const float tail=cx+wing*10.f*scale;
                shape(art::Halo,tail,cy+41.f*scale,17*scale,83*scale,Teal,.48f);
                line(tail,cy+21*scale,tail,cy+60*scale,1.7f,Teal,.55f);
            }
            image(ship,cx,cy,80*scale,80*scale,0xffffff);
        }
    }
    shape(art::FadeY,x+w*.5f,y+h-59,w,118,Ink,.92f,Pi);
    stroke(x,y,w,h,Ice,.46f);
    code(preview==ExtraSector?"EXTRA":"SECTOR   "+digits(preview,2),x+24,y+33,16,accent);
    text(area.name,x+22,y+h-29,38,Paper,Type::Display);
    rect(x,y+h-3,w,3,accent);
    if(plan.direct()) {
        text(std::string(target.name)+"  /  "+std::string(target.pilotName),x+24,y+h+49,25,Paper);
        code(target.callsign,x+w-24,y+h+47,17,accent,1);
        const float pitch=(w-44)/target.phases;
        for(int i=1;i<=target.phases;++i) {
            const float left=x+24+(i-1)*pitch;
            rect(left,y+h+76,pitch-5,5,accent,i<first?.2f:i==first?1.f:.48f);
            if(i==first) shape(art::Gem,left+(pitch-5)*.5f,y+h+78,10,15,Paper);
        }
        text("残り "+digits(target.phases-first+1)+" 本",x+24,y+h+124,17,Ice);
        code("POWER   "+digits(preview==ExtraSector?4:mid?2:3)+" / 4",x+w-24,y+h+124,16,Teal,1);
    } else {
        const auto& firstContact=midbossFor(preview);
        code("MIDBOSS",x+24,y+h+43,15,firstContact.accent);
        code("BOSS",x+320,y+h+43,15,target.accent);
        text(std::string(firstContact.name)+"  /  "+std::string(firstContact.pilotName),x+24,y+h+91,23,Paper);
        text(std::string(target.name)+"  /  "+std::string(target.pilotName),x+320,y+h+91,23,Paper);
        rect(x+292,y+h+32,1,73,Ice,.36f);
    }
    stroke(x,y+h,w,164,Ice,.28f);
}
