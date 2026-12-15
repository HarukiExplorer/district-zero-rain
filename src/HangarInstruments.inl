// The same eight unarmed hulls, strike geometry and time of impact are
// used on every pass. The ledger retains the path after the flash fades.
void bombRange(const Game& g,const MenuButton& b) {
    const auto& trial=g.bombTrial;
    const auto& attack=trial.attack;
    const auto& pilot=pilotInfo(attack.pilot,language);
    const auto [x,y,w,h]=b;
    const float mix=std::clamp((w-423.f)/329.f,0.f,1.f);
    const float cx=x+w*.29f, split=x+w*.575f;
    const float t=attack.age;
    const float fade=1.f-ease((t-.78f)/.105f);
    const int ink=pilot.accent;
    consolePlate(Finish::Glass,b,1.f,0xd3d3cb,8.f);
    rect(x+7,y+7,split-x-8,h-14,0x081922,.90f);
    const float scale=std::min((split-x-22)/608.f,(h-22)/580.f);
    const float oldX=originX,oldY=originY,oldZoom=zoom;
    originX+=zoom*(cx-scale*BombTrial::Origin.x);
    originY+=zoom*(y+h*.5f-scale*184.f);
    zoom*=scale;
    const float pixel=1.f/zoom;
    const auto origin=attack.origin;
    const auto centre=origin.x;
    const float half=(split-x-44.f)*.5f/scale;
    for(int i=-3;i<=3;++i)
        line(centre+i*72.f,-57,centre+i*72.f,437,pixel,ink,i==0?.19f:.052f);
    for(int i=0;i<8;++i) {
        const float yy=-47.f+i*66.f;
        line(centre-half,yy,centre+half,yy,pixel,ink,.066f);
        for(int side:{-1,1}) line(centre+side*half,yy,centre+side*(half-14),yy,2*pixel,Brass,.65f);
    }

    // Preserve the firing corridor on the plate as each fuse closes.
    for(int i=0;i<attack.fired;++i) {
        const auto& s=attack.strikes[i];
        line(s.from.x,s.from.y,s.to.x,s.to.y,s.trailRadius*2,ink,.15f*fade);
        line(s.from.x,s.from.y,s.to.x,s.to.y,pixel,ink,.77f*fade);
        if(s.radius>0.f) {
            shape(art::Disc,s.to.x,s.to.y,2*s.radius,2*s.radius,ink,.10f*fade);
            arc(s.to.x,s.to.y,s.radius,s.radius,0,Pi*2.f,pixel,ink,.50f*fade);
        }
    }
    auto target=formationArt(EnemyKind::Lancer,0.f,1);
    target.span=46.f;
    for(const auto p:BombTrial::Targets) {
        const int i=trial.hitAt(p,BombTrial::TargetRadius);
        const float age=i<0?0.f:t-attack.strikes[i].delay;
        const float live=i<0?1.f:1.f-fade;
        const float flash=i<0?0.f:(1.f-ease(age/.12f))*g.settings.glow();
        if(live>0.f) {
            drawFormation(target,p.x,p.y,0xffffff,live);
            shape(art::Ring,p.x,p.y,53,53,Paper,.48f*live);
            for(int side:{-1,1}) line(p.x+side*20,p.y,p.x+side*30,p.y,2*pixel,Paper,.65f*live);
        }
        if(i<0) continue;
        if(flash>0.f) {
            const float d=98.f-49.f*flash;
            shape(art::Halo,p.x,p.y,d,d,ink,.82f*flash);
            shape(art::Ring,p.x,p.y,d,d,Paper,.85f*flash);
        }
        shape(art::Ring,p.x,p.y,36,36,ink,.95f*fade);
        shape(art::Disc,p.x,p.y,14+18*flash,14+18*flash,Paper,.9f*fade);
    }
    const auto firstLight=quads.size();
    if(t>=0.f) pilotBomb(attack);
    shape(art::Halo,origin.x,origin.y,97,87,ink,.48f);
    fadeSpritesFrom(firstLight,g.settings.glow());
    fighter(attack.pilot,origin.x,origin.y,1.4f);
    originX=oldX; originY=oldY; zoom=oldZoom;

    // One lamp per impact, not per target. Kohaku's two mirrored
    // launches share a beat. The hand sweeps the actual flight clock.
    const float right=x+w,mid=(split+right)*.5f,room=right-split-28-17*mix;
    const float pad=(right-split-room)*.5f;
    line(split,y+10,split,y+h-10,1.4f,Brass,.58f);
    for(float cy:{y+18,y+h-18}) fitting(Fitting::Off,split,cy,12);
    fitted(tr("ボム試射","Bomb test"),mid,y+36,room,21+5*mix,Ivory,Type::Display,.5f);
    brassRule(split+pad,right-pad,y+49,.57f);
    const float dialY=y+h*.435f;
    const float dialSize=75.f+16*mix;
    const float remaining=1.f-ease((t-.69f)/.18f);
    const float progress=std::clamp(t/.6f,0.f,1.f)*remaining;
    fitting(Fitting::Gear,mid-dialSize*.49f,dialY+4,dialSize*.68f,.8f,-progress*.85f);
    fitting(Fitting::Gear,mid+dialSize*.49f,dialY+4,dialSize*.68f,.8f,-progress*.85f);
    pressureDial(mid,dialY,dialSize,progress,0x952509,true);
    const float gap=25.f+9*mix;
    const float rowY=y+h-74.f;
    for(int i=0;i<attack.count;++i) {
        // A fan lights from the middle out. A chain is read in lock order.
        int socket=i;
        if(attack.pilot==Pilot::Kohaku) {
            socket=0;
            for(int j=0;j<attack.count;++j)
                if(attack.strikes[j].to.x<attack.strikes[i].to.x) ++socket;
        }
        const float xx=mid+(socket-(attack.count-1)*.5f)*gap;
        const float size=21.f+mix*3;
        fitting(Fitting::Off,xx,rowY,size);
        if(i<attack.fired) pilotLamp(Fitting::Amber,xx,rowY,size,g.settings.glow(),fade);
    }
    const auto tip=attack.pilot==Pilot::Nagi?tr("縦に並ぶ敵を貫く","Pierce a column"):
                   attack.pilot==Pilot::Kohaku?tr("中央から両翼へ","Center to wings"):
                   tr("次に近い敵へ","Link nearby targets");
    fitted(tip,mid,y+h-38,room,16+4*mix,Paper,Type::Japanese,.5f);
    code("1/3  SPEED",mid,y+h-16,12+mix,Champagne,.5f);
}

void bombSwitch(const Game& g,const HangarLayout& layout) {
    const auto b=layout.bomb();
    const auto& pilot=pilotInfo(g.pilot,language);
    const bool open=g.bombTrial.open();
    const bool hot=hover==MenuCommand::PreviewBomb;
    const float right=b.x+b.width;
    const float switchW=layout.fit(104,144);
    const float end=right-switchW-8.f;
    const bool stacked=end-b.x<547.f;
    consolePlate(Finish::Blue,b,1.f,hot?0xfff6ee:0xd5d8da,7);
    const float bombText=b.x+layout.fit(62,78);
    code("BOMB",b.x+16,stacked?499.f:510.f,layout.fit(12,15),pilot.accent);
    fitted(pilot.bombName,bombText,stacked?501.f:512.f,stacked?end-bombText:131.f,layout.fit(18,22),Paper);
    const float actionX=stacked?b.x+16.f:bombText+143.f;
    fitted(pilot.bombAction,actionX,stacked?522.f:511.f,end-actionX,layout.fit(15,18),Ice);
    const float start=right-switchW;
    consolePlate(hot || open?Finish::Lacquer:Finish::Glass,{start,b.y+7,switchW-8,42},1.f,0xffffff,6);
    controlKey(start+6,b.y+15.5f,34,"X");
    fitted(open?tr("射撃へ","Shots"):tr("試射","Try it"),start+42+(switchW-57)*.5f,b.y+34,switchW-57,
           layout.fit(16,18),open||hot?Ivory:Champagne,Type::Japanese,.5f);
}
