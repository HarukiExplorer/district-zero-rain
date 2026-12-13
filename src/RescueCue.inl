void Presentation::Impl::rescueCue(const Game& g) {
    const auto pos=g.player.pos;
    const float remaining=g.rescueRemaining();
    const float width=g.fieldWidth;
    // A continuous sweep closes on a fixed gold bomb symbol. Keep the actual
    // core, the incoming bullet and the gap directly ahead unobstructed.
    const float r=33.f;
    for(int side:{-1,1}) {
        const float edge=side>0 ? width-19.f : 19.f;
        shape(art::FadeX,edge,FieldHeight*.5f,38.f,FieldHeight,Gold,
              (.085f+.15f*remaining)*g.settings.glow(),side>0?Pi:0.f);
        const float base=side>0?0.f:Pi;
        for(int dir:{-1,1}) {
            const float span=1.07f*dir;
            const float start=base+dir*.25f;
            arc(pos.x,pos.y,r,r,start,span,4.9f,Ink,.90f);
            arc(pos.x,pos.y,r,r,start,span*remaining,2.6f,Gold,1.f);
            const float a=start+remaining*span;
            shape(art::Disc,pos.x+r*std::cos(a),pos.y+r*std::sin(a),3.7f,3.7f,Paper);
        }
        const float tip=pos.x+side*(11.f+11.f*remaining);
        for(int up:{-1,1}) {
            line(tip,pos.y,tip+side*5,pos.y+up*6,4.6f,Ink);
            line(tip,pos.y,tip+side*5,pos.y+up*6,2.1f,Gold);
        }
        const float x=pos.x+side*r;
        // The incoming curtain can itself be gold diamonds. A dark,
        // hollow diamond anchored to the timer cannot be mistaken for one.
        shape(art::Disc,x,pos.y,18,22,Ink);
        shape(art::Gem,x,pos.y,13,17,Gold);
        shape(art::Gem,x,pos.y,7,10,Ink);
    }
    if(g.training.active()) {
        const auto label=g.settings.controls.hint(FlightControls::Bomb);
        const float half=11.f+label.size()*5.3f;
        const float x=std::clamp(pos.x,half+6.f,width-half-6.f);
        const float y=pos.y>106.f?pos.y-70:pos.y+70;
        rect(x-half,y-15,2*half,30,Ink,.95f);
        stroke(x-half,y-15,2*half,30,Gold);
        code(label,x,y+6,17,Gold,.5f);
    }
}

void Presentation::Impl::rescueRelease(Vec2 pos,float u,float opacity) {
    // Leave the inner guard clear for the cyan shield clock. Six folded
    // gold petals break open at the edge of the area cleared on contact.
    const float unfold=ease(std::min(1.f,u*1.35f));
    const float r=33.f+(BombGuardRadius-33.f)*unfold;
    const float gap=.09f+.21f*unfold;
    for(int i=0;i<6;++i) {
        const float a=Pi*i/3.f;
        const float co=std::cos(a),si=std::sin(a);
        const float extent=Pi/6.f-gap;
        arc(pos.x,pos.y,r,r,a-extent,2*extent,2.3f,Gold,opacity*.86f);
        const float tip=r+3.f+7.f*unfold;
        for(int j:{-1,1}) {
            const float a2=a+j*(.21f-.15f*unfold);
            line(pos.x+(r-4)*std::cos(a2),pos.y+(r-4)*std::sin(a2),
                 pos.x+tip*co,pos.y+tip*si,1.45f,Paper,opacity);
        }
        line(pos.x+(r-18.f*unfold)*co,pos.y+(r-18.f*unfold)*si,
             pos.x+(r-4)*co,pos.y+(r-4)*si,1.8f,Gold,opacity);
    }
}
