void Presentation::Impl::supplyBadge(PickupKind kind,float x,float y,float u,float flare,bool charged) {
    const bool power=kind==PickupKind::Power,bomb=kind==PickupKind::Bomb;
    const int ink=power?PowerGreen:bomb?Gold:charged?Teal:ArcBlue;
    shape(art::Halo,x,y,33*u,33*u,ink,.17f+.13f*flare);
    // Register the inset, not the terminal, on the pickup's centre.
    const auto cut=power?TexelRect{100,4,540,580}:bomb?TexelRect{620,104,1224,524}:
               charged?TexelRect{632,612,1224,1204}:TexelRect{28,612,620,1204};
    const auto plate=enamelCell(artwork(SupplyCaps),cut);
    const float w=(power?18.5f:bomb?23.f:22.f)*u;
    const float h=(power?23.f:bomb?18.5f:22.f)*u;
    const float cy=power?y-.9f*u:y;
    image(plate,x,cy+.65f*u,w+1.8f*u,h+1.8f*u,Ink,.92f);
    image(plate,x,cy,w,h);
    if(power || bomb) {
        const float size=(power?14.6f:13.f)*u;
        text(power?"P":"B",x,y+.39f*size,size,Paper,Type::Japanese,.5f);
    } else {
        rect(x-3.5f*u,y-u,7*u,2*u,Paper);
        rect(x-u,y-3.5f*u,2*u,7*u,Paper);
    }
}

// Two small marks, not a beam across a possible dodge. The chevrons settle
// as an approach becomes a catch. Only loose supplies call the pilot up.
void Presentation::Impl::supplyMarkers(const Game& g) {
    const auto& pilot=g.player;
    if(!pilot.lives || pilot.deathbombTime>0.f || g.pickups.empty()) return;
    float open=0.f,locked=0.f;
    for(const auto& item:g.pickups) {
        if(!item.visible(g.fieldWidth)) continue;
        if(item.swept) {
            const float remaining=std::hypot(item.pos.x-pilot.pos.x,item.pos.y-pilot.pos.y);
            locked=std::max(locked,ease(item.age/.12f)*ease((remaining-18.f)/119.f));
        } else if(!item.attracted)
            open=std::max(open,ease(item.age/.18f)*ease((FieldHeight-item.pos.y)/28.f));
    }
    const float alpha=std::max(open,locked);
    if(alpha<=.01f) return;
    const float y=Pickup::Front;
    const float near=ease((y+148.f-pilot.pos.y)/148.f);
    const float intensity=std::max(near,locked);
    const float strength=alpha*(.70f+.30f*intensity);
    const int color=locked>0?Paper:Teal;
    for(int side:{1,-1}) {
        const float x=side>0?4.f:g.fieldWidth-4.f;
        const float inward=x+side*5.f;
        const float end=x+side*(14.f+5.f*intensity);
        shape(art::Halo,inward,y,44.f,30.f,Teal,alpha*(.21f+.34f*intensity)*g.settings.glow());
        line(x,y,end,y,4.2f,Ink,strength);
        line(x,y,end,y,1.8f,color,strength);
        const float offset=2.f*wave(g.elapsed*6.f)*(1.f-locked);
        for(int i=0;i<2;++i) {
            const float a=y+4.f+5.f*i+offset;
            const float fade=strength*(1.f-.32f*i);
            for(int s:{-1,1}) {
                const float b=inward+4.f*s;
                line(inward,a,b,a+3.f,3.7f,Ink,fade);
                line(inward,a,b,a+3.f,1.7f,Teal,fade);
            }
        }
    }
}

// Keep scoring feedback underneath the hostile shells. The paired wing lights
// sit outside the collision core, leaving the firing lane and focus ring clear.
void Presentation::Impl::collectionWisps(const Game& game) {
    const auto& p=game.player;
    const auto tier=p.collectionTier();
    const auto& sweep=game.collection;
    if((tier<2 && sweep.remaining<=0.f) || !p.lives || p.deathbombTime>0.f ||
       game.arrival>0.f || game.departure>0.f || game.finale>0.f) return;
    const float glow=game.settings.glow();
    if(tier>=2) {
        const float fade=ease(p.chainTime/.32f);
        const int ink=tier==4?Teal:ArcBlue;
        for(int side:{-1,1}) {
            for(int wing=1;wing<tier;++wing) {
                const float x=p.pos.x+side*(15.f+wing*3.8f),y=p.pos.y+9.f+wing*2.f;
                const float pulse=.60f+.33f*wave(game.elapsed*10.f-wing*.83f);
                line(x,y,x+side*1.4f,y+4.4f,3.4f,Ink,fade*.80f);
                line(x,y,x+side*1.4f,y+4.4f,1.7f,ink,fade*pulse);
            }
            if(tier==4) shape(art::Halo,p.pos.x+side*22.f,p.pos.y+14,22,18,ink,.27f*glow*fade);
        }
    }
    if(sweep.remaining<=0.f) return;
    const float t=(RainCollection::Lifetime-sweep.remaining)/RainCollection::TrailTime;
    if(t>=1.f) return;
    // The withdrawal opens at the enemy. Cool, tapering curves then peel off
    // into the two wing tips. No luminous head can be mistaken for a round.
    for(int i=0;i<sweep.count;++i) {
        const Vec2 from=sweep.traces[i].pos;
        const float side=from.x<sweep.center.x?-1.f:1.f;
        const float u=(t-.12f-i*.018f)/.60f;
        if(u<=0.f || u>=1.f) continue;
        const Vec2 to{p.pos.x+side*21.f,p.pos.y+12.f};
        const Vec2 bend{std::lerp(from.x,to.x,.60f)+side*22.f,std::lerp(from.y,to.y,.66f)+10.f};
        const float alpha=glow*std::sin(u*Pi);
        auto point=[&](float s) {
            const float a=1.f-s;
            return Vec2{a*a*from.x+2*a*s*bend.x+s*s*to.x,a*a*from.y+2*a*s*bend.y+s*s*to.y};
        };
        const float head=ease(u);
        const float tail=std::max(0.f,head-.23f);
        auto start=point(tail);
        for(int k=1;k<=5;++k) {
            const auto end=point(std::lerp(tail,head,k*.2f));
            line(start.x,start.y,end.x,end.y,1.f+.11f*k,ArcBlue,alpha*(.07f+.064f*k));
            start=end;
        }
    }
}
