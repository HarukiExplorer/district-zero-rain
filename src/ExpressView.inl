int Presentation::Impl::fareTint(int tier) {
    return tier>=3?Gold:tier==2?Teal:tier==1?Paper:Muted;
}

// A punched rectangular ticket stays distinct from every hostile silhouette.
// Its notches and bars still give the fare when the tints look alike.
void Presentation::Impl::ticket(float x,float y,float scale,int tier,float alpha) {
    const float w=16.f*scale,h=10.f*scale;
    const int paint=fareTint(tier);
    rect(x-w,y-h,2*w,2*h,Ink,alpha*.95f);
    for(int side:{-1,1}) {
        rect(x-w,y+side*h-scale,w*2,scale*2,paint,alpha);
        line(x+side*w,y-h,x+side*w,y-3*scale,scale*2,paint,alpha);
        line(x+side*w,y+h,x+side*w,y+3*scale,scale*2,paint,alpha);
        shape(art::Disc,x+side*w,y,5*scale,5*scale,Ink,alpha);
    }
    for(int i=0;i<tier;++i) {
        const float u=x+(i-(tier-1)*.5f)*6*scale;
        line(u-1.5f*scale,y+5*scale,u+1.5f*scale,y-5*scale,2.7f*scale,paint,alpha);
    }
}

void Presentation::Impl::expressGhost(const Game& g) {
    const auto& r=g.express;
    const auto& trace=r.record.line;
    Vec2 p;
    if(!g.bests.express.showGhost || !r.flying() || !trace.position(r.clock,p)) return;
    // Vanish near the live cockpit. All art belongs below the player's
    // shots, tickets, enemy ships and warnings. Never draw a second hit core.
    const float separation=std::hypot(p.x-g.player.pos.x,p.y-g.player.pos.y);
    const float opacity=ease((separation-34.f)/38.f)*ease(r.remaining()/.28f);
    if(opacity<.01f) return;
    Vec2 end=p;
    for(int i=1;i<=6;++i) {
        Vec2 previous;
        if(!trace.position(r.clock-i*.063,previous)) break;
        const float distance=std::hypot(previous.x-g.player.pos.x,previous.y-g.player.pos.y);
        if(distance<36.f) break;
        if(std::abs(end.x-previous.x)+std::abs(end.y-previous.y)>1.f)
            line(end.x,end.y,previous.x,previous.y,2.f,Teal,(7-i)*.064f*opacity);
        end=previous;
    }
    const float angle=std::clamp((p.x-end.x)*.003f,-.19f,.19f);
    fighter(g.pilot,p.x,p.y,.86f,.58f*opacity,angle,1.f,0x83f5e4);
    // A double-chevron behind the jet matches the small instrument legend.
    for(int direction:{-1,1}) {
        for(int i=0;i<2;++i) {
            const float y=p.y+15.f+i*4.5f;
            line(p.x,y,p.x+direction*7.f,y+3.f,1.5f,Teal,(i?.46f:.78f)*opacity);
        }
    }
}

void Presentation::Impl::expressRoute(const Game& g) {
    const auto& r=g.express;
    if(!r.visible()) return;
    const float u=r.progress(), width=g.fieldWidth;
    const float open=ease(r.age()/ExpressRun::Entry);
    const float alpha=r.recovery>0.f?.38f:1.f;
    // Short route sleepers show the turn and where the next fare begins.
    // The track stays under enemies. The ticket is punched above supply drops.
    for(int i=1;i<=24;++i) {
        const float t=float(i)/24.f;
        if(t<=u || t>open) continue;
        const auto p=r.path(t,width);
        const float v=alpha*(.29f-.10f*(t-u));
        rect(p.x-2,p.y-1,4,2,fareTint(ExpressRun::band(t)),v);
    }
    for(float at:{.33f,.66f}) {
        if(at<=u || at>open) continue;
        const auto p=r.path(at,width);
        for(int side:{-1,1}) rect(p.x+side*10-6,p.y-1,12,2,fareTint(ExpressRun::band(at)),alpha*.67f);
    }
}

void Presentation::Impl::expressTicket(const Game& g) {
    const auto& r=g.express;
    if(r.receipt>.52f) {
        // Open the two punched edges around the pickup while the pilot
        // flies on. The gap stays empty so no dot reads as an enemy round.
        const auto p=r.stampedAt;
        const int trim=fareTint(r.stamps[r.lastIndex]);
        const float t=std::clamp((.86f-r.receipt)/.34f,0.f,1.f);
        const float spread=1.f-(1.f-t)*(1.f-t);
        for(int side:{-1,1}) {
            const float edge=p.x+side*(17.f+19.f*spread), y=p.y-13.f*t;
            const float dy=10.f-6.f*t;
            line(edge,y-dy,edge,y+dy,1.8f,trim,1.f-t);
            for(int sign:{-1,1})
                line(edge-side*8.f,y+dy*sign,edge,y+dy*sign,1.7f,trim,1.f-t);
        }
    }
    if(!r.visible()) return;
    const auto p=r.path(r.progress(),g.fieldWidth);
    const float open=ease(r.age()/ExpressRun::Entry);
    // Keep a patrol's actual muzzle visible through a passing ticket.
    const bool occupied=std::any_of(g.enemies.begin(),g.enemies.end(),[&](const Enemy& e) {
        return std::abs(e.pos.x-p.x)<e.radius+16 && std::abs(e.pos.y-p.y)<e.radius+14;
    });
    const float gain=ease(r.age()/.18f)*(r.recovery>0.f?.38f:1.f);
    const int ink=fareTint(r.tier());
    const float radius=ExpressRun::Radius+9.f*(1.f-open);
    shape(art::Halo,p.x,p.y,88,65,ink,gain*.45f);
    for(int side:{-1,1}) {
        const float edge=p.x+side*radius;
        line(edge,p.y-7,edge,p.y+7,2,ink,gain);
        line(edge,p.y-7,edge-side*4,p.y-11,2,ink,gain);
        line(edge,p.y+7,edge-side*4,p.y+11,2,ink,gain);
    }
    ticket(p.x,p.y,.76f+.24f*open,r.tier(),occupied?.43f*gain:gain);
}

void Presentation::Impl::expressPanel(const Game& g,float x,float w) {
    const auto& r=g.express;
    code(w>=186.f?"EXPRESS  /  90":"EXPRESS",x,208,14,Champagne);
    code(digits(r.lap()+1,2)+" / 03",x+w,208,13,Ice,1);
    const float left=r.remaining();
    const int ink=left<=10?Red:left<=30?Gold:Paper;
    consolePlate(Finish::Glass,{x,217,w,67},1.f,0xffffff,8);
    const float face=std::min(48.f,(w-22.f)*.31f);
    code(clockText(std::ceil(left)),x+w*.5f,250+face*.35f,face,ink,.5f);
    for(int i=0;i<3;++i) {
        const float len=(w-12.f)/3.f;
        const float step=std::clamp((left-30.f*i)/30.f,0.f,1.f);
        rect(x+i*(len+6.f),291,len,3,Ice,.23f);
        rect(x+i*(len+6.f),291,len*step,3,ink,.85f);
    }
    const float unit=w/5.f;
    for(int i=0;i<15;++i) {
        const float cx=x+unit*(i%5+.5f), cy=320.f+32.f*(i/5);
        const int tier=r.stamps[i];
        if(i==r.index() && r.flying())
            rect(cx-unit*.46f,cy-14,unit*.92f,28,Teal,.17f);
        if(tier<0) {
            line(cx-4,cy-4,cx+4,cy+4,1.5f,Red,.74f);
            line(cx+4,cy-4,cx-4,cy+4,1.5f,Red,.74f);
        } else ticket(cx,cy,std::min(.78f,unit/45.f),tier,tier?.98f:i==r.index()?.94f:.37f);
    }
    fitted(tr("切符","Tickets"),x,421,w*.42f,17,Ice);
    code(digits(r.result.collected,2)+" / 15",x+w,421,19,Paper,1);
    fitted(tr("連続倍率","Ticket combo"),x,452,w*.68f,16,Ice);
    code("x"+digits(std::max(1,r.chain)),x+w,453,21,r.chain>=4?Gold:Teal,1);
    brassRule(x+2,x+w-2,464,.52f);
    fitted(tr("高架環状線","The Viaduct"),x,483,w,14,Muted);
}

void Presentation::Impl::expressResult(const Game& g) {
    const auto& r=g.express;
    const auto& pilot=pilotInfo(g.pilot,language);
    const auto view=practiceViewport(context->window->GetWidth(),context->window->GetHeight());
    zoom=view.scale; originX=view.x; originY=view.y;
    const float x=-originX/zoom,y=-originY/zoom;
    const float w=context->window->GetWidth()/zoom,h=context->window->GetHeight()/zoom;
    rect(x,y,w,h,Ink);
    cover(districtArt(1).horizon,x,y,w,h,.54f,.51f,1.02f,.91f);
    shape(art::FadeX,320,360,1020,h,Ink,.97f);
    if(!view.compact) {
        auto hero=artwork(standingFor(g.pilot));
        if(hero.texture.IsValid()) {
            const float scale=std::min(705.f/hero.area.right,1040.f/hero.area.bottom);
            image(hero,950,16+scale*hero.area.bottom*.5f,hero.area.right*scale,hero.area.bottom*scale,
                  0xffffff,.99f,0,g.pilot==Pilot::Nagi);
        }
        fighter(g.pilot,753,567,2.9f,.92f);
        code("DISTRICT ZERO  /  "+std::string(pilot.callsign),700,678,16,Paper);
    }
    rain(x,y,w,h,view.compact?23:42,clock,.14f);
    consolePlate(Finish::Case,{36,25,591,212},1,0xffffff,17);
    stationBadge(2,109,97,77);
    code("THE VIADUCT  /  EXPRESS 90",166,73,15,Champagne);
    fitted(tr("90秒特急","Express 90"),164,131,316,47,Ivory,Type::Display);
    code(pilot.callsign,584,73,15,pilot.accent,1);
    fitted(pilot.name,584,126,107,24,Ice,Type::Display,1);
    scoreCounter(70,150,314,r.result.score());
    const bool pb=r.newRecord();
    fitted(pb?tr("自己ベスト更新","New personal best"):tr("最高得点","Personal best"),584,170,190,18,pb?Gold:Ice,Type::Japanese,1);
    code(digits(pb?r.result.score():r.record.score(),8),584,201,23,pb?Gold:Ivory,1);
    if(pb) recordFlare(399,211,185,g.settings.glow());

    // Each row owns exactly the five tickets that were available in its
    // thirty-second section. Dashes preserve the positions of the misses.
    const auto page=flightLedger({6,246,627,251});
    const float left=page.x,top=page.y,end=page.x+page.width;
    const int trim=Sepia;
    text(tr("時刻","Time"),left,top+16,15,trim);
    fitted(tr("切符","Tickets"),left+130,top+16,104,15,trim,Type::Japanese,.5f);
    fitted(tr("無傷加点","Clean"),left+263,top+16,68,15,trim,Type::Japanese,1);
    fitted(tr("累計","Total"),end-111,top+16,89,15,trim,Type::Japanese,1);
    fitted(tr("前記録との差","vs best"),end,top+16,102,15,trim,Type::Japanese,1);
    rect(left,top+30,page.width,1,trim,.60f);
    for(int i=0;i<3;++i) {
        const float v=top+62+42*i;
        const int delta=r.result.splits[i]-r.record.splits[i];
        code(clockText(30.f*(i+1)),left,v,17,Letterpress);
        for(int j=0;j<5;++j) {
            const float at=left+78+25*j;
            const int tier=r.stamps[i*5+j];
            if(tier>0) ticket(at,v-6,.63f,tier);
            else line(at-5,v-6,at+5,v-6,2,trim,.62f);
        }
        code(r.hits[i]?"--":"+"+digits(ExpressRun::CleanBonus),left+263,v,17,r.hits[i]?trim:JadeInk,1);
        code(digits(r.result.splits[i],8),end-111,v,18,Letterpress,1);
        fitted(!r.record.score()?"--":scoreChange(delta),end,v,104,18,
               !r.record.score()?trim:delta>=0?JadeInk:LacquerInk,Type::Mono,1);
        if(i<2) rect(left,v+13,page.width,1,trim,.24f);
    }
    const std::array<std::string_view,4> keys{tr("切符","Tickets"),tr("金の切符","Gold"),tr("被弾","Hits"),tr("グレイズ","Graze")};
    const std::array<int,4> counters{r.result.collected,r.result.gold,r.result.misses,r.result.grazes};
    for(int i=0;i<4;++i) {
        const float l=78.f+137.f*i;
        text(keys[i],l,521,16,i==1?Gold:Ice);
        code(digits(counters[i],2),l,558,26,Ivory);
    }
    consoleSwitch(RetryButton,MenuCommand::Launch,tr("もう一度","Retry"),ConfirmKey,true);
    consoleSwitch(HitPracticeButton,MenuCommand::OpenExpress,tr("機体を変更","Change pilot"),{"T","Y"});
    consoleSwitch(ResultReturnButton,MenuCommand::ReturnToTitle,tr("タイトルへ","Title"),ReportBackKey,false,17);
    if(g.canReview()) reviewButton(g);
}
