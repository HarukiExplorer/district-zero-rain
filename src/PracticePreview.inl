void Presentation::Impl::practiceReel(const Game& g) {
    constexpr auto b=JournalButton;
    constexpr float cy=b.y+b.height*.5f,x=b.x+47;
    const auto* take=g.journalCover();
    const bool hot=take && hover==MenuCommand::OpenTechniques;
    consolePlate(take?Finish::Blue:Finish::Glass,b,1,hot?0xffffff:0xc7c5c3,7);
    fitted(tr("弾幕練習","Pattern drills"),x,cy-4,b.width-103,18,hot?Ivory:Paper);
    if(!take) {
        // The empty spool is behind glass, with no keycap or pointer action.
        fitting(Fitting::Spool,b.x+25,cy,29,.8f);
        fitted(tr("中ボス・ボスの技を自動で記録","Records boss signatures in battle"),
               x,cy+15,b.width-60,14,Ice);
        return;
    }
    stationBadge(take->sector,b.x+25,cy,31);
    const auto district=take->sector==ExtraSector?"EX":digits(take->sector,2);
    const auto part=take->midboss()?tr("中ボス","MID"):tr("ボス","BOSS");
    fitted(district+"  "+part+" P"+digits(take->phase)+"  /  "+std::string(take->rankName()),
           x,cy+15,b.width-99,14,Champagne);
    controlKey(b.x+b.width-44,cy-12.5f,30,KeyLegend{"T","Y"}.label(device),hot);
}

void Presentation::Impl::practicePortrait(const Game& g,bool cleared) {
    auto figure=artwork(standingFor(g.pilot));
    if(!figure.texture.IsValid()) return;
    const auto& pilot=pilotInfo(g.pilot,language);
    const float x=928.f,y=302.f;
    const bool complete=cleared && g.phaseSeal.taken==g.practiceSealGoal();
    const int ink=!cleared?Red:complete?Gold:pilot.accent;
    shape(art::Halo,x,y,762,762,Ink,.70f);
    shape(art::Halo,x,y,641,641,ink,cleared?.42f:.19f);
    // A quarter turn into the detent. The completed course is engraved on
    // paper once; the bezel frames the pilot without a second row of seals.
    const float lock=ease(reportAge/.84f);
    const float angle=(lock-1.f)*Pi*.5f;
    const auto bezel=artwork(NavigationBezel);
    image(bezel,x+2,y+5,518,518,Ink,.63f,angle);
    image(bezel,x,y,518,518,complete?0xfdecdc:0xb7ad9f,cleared?.91f:.71f,angle);
    const float scale=std::min(593.f/figure.area.right,1230.f/figure.area.bottom);
    const float h=figure.area.bottom*scale,w=figure.area.right*scale;
    image(figure,x+4,59+h*.5f,w,h,Ink,.54f,0,g.pilot!=Pilot::Nagi);
    image(figure,x,51+h*.5f,w,h,cleared?0xffffff:0xc9ccdc,cleared?1.f:.87f,0,g.pilot!=Pilot::Nagi);
    const float bottom=360.f+context->window->GetHeight()*.5f/zoom;
    shape(art::FadeY,640,(bottom+486)*.5f,context->window->GetWidth()/zoom,bottom-486,Ink,.96f,Pi);
    consolePlate(Finish::Glass,{684,598,174,83},1,0xffffff,10);
    pilotLamp(complete?Fitting::Amber:cleared?Fitting::Turquoise:Fitting::Ruby,710,639,22,g.settings.glow());
    code(pilot.callsign,733,627,13,ink);
    fitted(pilot.name,731,661,110,30,Ivory,Type::Display);
    if(complete) {
        const bool partial=g.practicePlan.firstBar>1;
        consolePlate(Finish::Glass,{981,598,226,83},1,0xffffff,10);
        sealMark(1006,639,10,true,Gold);
        code(partial?"NO MISS / NO BOMB":"ALL SEALS",1189,627,15,Gold,1);
        text(partial?tr("無傷で突破","Untouched"):tr("全バー解読","All seals"),1189,661,24,Ivory,Type::Japanese,1);
    }
}

void Presentation::Impl::barRecord(const Game& g,int district,int bar,float right,float y,bool showRank) {
    const auto& marks=g.encounters.marks(district,g.difficulty,g.practicePlan.interceptor());
    const auto grade=marks.grade(bar);
    const bool gold=grade==BarGrade::InFlight;
    const bool blue=grade==BarGrade::Rehearsed;
    const int ink=gold?Gold:blue?ArcBlue:grade==BarGrade::Cleared?Paper:Ice;
    const std::string_view label=gold?(district==ExtraSector?tr("実戦で解読","Extra"):tr("本編で解読","Campaign")):
                                 blue?tr("練習で解読","Practice"):grade==BarGrade::Cleared?tr("突破済み","Clear"):tr("未突破","Uncleared");
    const float x=right-194;
    consolePlate(Finish::Glass,{x,y-19,194,38},1,0xffffff,5);
    if(showRank) code(district==ExtraSector?"EXTRA":difficultyName(g.difficulty),x+11,y+6,15,Ice);
    else code("P"+digits(bar),x+11,y+6,16,Ice);
    if(gold || blue) sealMark(x+88,y,6.5f,true,ink);
    else if(grade==BarGrade::Cleared) {
        line(x+83,y,x+87,y+4,1.8f,Paper);
        line(x+87,y+4,x+94,y-5,1.8f,Paper);
    }
    fitted(label,right-11,y+6,82,15,ink,Type::Japanese,1);
}

void Presentation::Impl::practiceEncounter(const Game& g,int preview,bool photograph) {
    const auto [x,y,w,h]=PracticeWindow;
    const auto& area=districts[preview-1];
    const auto& plan=g.practicePlan;
    const auto& target=plan.opponent(preview);
    const int accent=plan.direct()?target.accent:area.accent;
    const int first=plan.firstBar;
    const bool mid=plan.interceptor();
    auto frame=PracticeGlass;
    if(!photograph) frame.height+=164.f;
    consolePlate(Finish::Case,frame,1,0xffffff,14);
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
        fitting(Fitting::Gear,cx,cy,239,.47f,clock*.105f,0xc6baae);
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
        for(int i:{-1,1,0}) {
            const auto who=static_cast<Pilot>((int(g.pilot)+i+int(pilots.size()))%int(pilots.size()));
            const auto deck=interceptorProfile(who);
            const auto tint=pilotInfo(who).accent;
            const float cx=x+145.f+i*67.f,cy=y+143.f+std::abs(i)*58.f+3.f*std::sin(clock*1.2f+i*.4f);
            const float scale=(i?.63f:1.f)*80.f/45.f;
            for(int wing:{-1,1}) {
                const float tail=cx+wing*deck.spacing*scale, aft=cy+deck.aft*scale;
                shape(art::Halo,tail,aft+10.f*scale,9*scale,46*scale,tint,.48f);
                line(tail,aft,tail,aft+21*scale,1.7f,tint,.55f);
            }
            fighter(who,cx,cy,scale);
        }
    }
    shape(art::FadeY,x+w*.5f,y+h-59,w,118,Ink,.92f,Pi);
    stroke(x,y,w,h,Brass,.78f);
    stationBadge(preview,x+49,y+42,61);
    code(preview==ExtraSector?"EXTRA":"SECTOR   "+digits(preview,2),x+90,y+35,16,accent);
    if(photograph) {
        if(plan.direct()) {
            // The pilot's coat or a platform lamp can be almost white here.
            // Set the caption on smoked glass inside the existing rim.
            rect(x+1,y+h-70,w-2,69,Ink,.76f);
            rect(x+1,y+h-71,w-2,1.5f,Brass,.67f);
            shape(art::Solid,x+w-178,y+h-36,6,6,Champagne,.84f,Pi*.25f);
            fitted(std::string(target.hull(language))+"  /  "+std::string(target.pilot(language)),
                   x+22,y+h-26,w-220,35,Paper,Type::Display);
            code("POWER  "+digits(preview==ExtraSector?4:mid?2:3)+" / 4",x+w-24,y+h-29,20,Teal,1);
        } else fitted(area.name.in(language),x+22,y+h-29,w-44,38,Paper,Type::Display);
        return;
    }
    text(area.name.in(language),x+22,y+h-29,38,Paper,Type::Display);
    rect(x,y+h-3,w,3,Brass);
    if(plan.direct()) {
        fitted(std::string(target.hull(language))+"  /  "+std::string(target.pilot(language)),x+24,y+h+49,w-240,25,Paper);
        code(english() ? (mid?"MIDBOSS":"BOSS") : target.callsign,x+w-24,y+h+47,17,accent,1);
        const auto& marks=g.encounters.marks(preview,g.difficulty,mid);
        for(int i=1;i<=target.phases;++i) {
            const auto lamp=practiceLamp(i,target.phases);
            const auto grade=marks.grade(i);
            const auto center=lamp.x+lamp.width*.5f;
            const bool hot=hover==practiceBarKey(i);
            consolePlate(i==first?Finish::Lacquer:Finish::Blue,{lamp.x+2,lamp.y,lamp.width-4,48},
                         1,hot || i==first?0xffffff:i<first?0x939995:0xc2ced1,5);
            const auto bulb=i==first?Fitting::Amber:hot?Fitting::Turquoise:Fitting::Off;
            pilotLamp(bulb,center-10,y+h+76,13,g.settings.glow());
            code(digits(i),center+7,y+h+81,14,i==first?Ivory:Ice,.5f);
            if(grade==BarGrade::InFlight || grade==BarGrade::Rehearsed)
                sealMark(center,y+h+94,6.f,true,grade==BarGrade::InFlight?Gold:ArcBlue);
            else if(grade==BarGrade::Cleared) {
                line(center-4,y+h+94,center,y+h+98,1.6f,Ice);
                line(center,y+h+98,center+6,y+h+90,1.6f,Ice);
            }
        }
        const auto goal=plan.sealGoal(preview);
        sealMark(x+30,y+h+126,6,true,Champagne);
        fitted(sealTarget(goal),x+45,y+h+132,142,17,Champagne);
        fitted(tr("解読済  ","On record  ")+digits(marks.decodedCount())+" / "+digits(target.phases),
               x+204,y+h+132,w-362,17,ArcBlue);
        code("POWER   "+digits(preview==ExtraSector?4:mid?2:3)+" / 4",x+w-24,y+h+132,16,Teal,1);
    } else {
        const auto& firstContact=midbossFor(preview);
        code("MIDBOSS",x+24,y+h+43,15,firstContact.accent);
        code("BOSS",x+320,y+h+43,15,target.accent);
        fitted(std::string(firstContact.hull(language))+"  /  "+std::string(firstContact.pilot(language)),x+24,y+h+91,272,23,Paper);
        fitted(std::string(target.hull(language))+"  /  "+std::string(target.pilot(language)),x+320,y+h+91,w-332,23,Paper);
        for(int slot=0;slot<2;++slot) {
            const int count=g.encounters.marks(preview,g.difficulty,!slot).decodedCount();
            const int phases=slot?target.phases:firstContact.phases;
            const float left=x+24+slot*296;
            fitted(tr("解読済  ","On record  ")+digits(count)+" / "+digits(phases),left,y+h+131,157,16,count?ArcBlue:Ice);
            code(preview==ExtraSector?"EXTRA":difficultyName(g.difficulty),left+238,y+h+131,14,Ice,1);
        }
        rect(x+292,y+h+32,1,102,Ice,.36f);
    }
    stroke(x,y+h,w,164,Brass,.43f);
}
