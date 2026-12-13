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
