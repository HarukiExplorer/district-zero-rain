// The pilot and live rounds must stay visible between the two jaws. Keep the
// same centre and extent as the original opening, with a dark key line so that
// a reflection or a white lamp in the district cannot erase one side.
void Presentation::Impl::openingNotch(Vec2 gap,float alpha,bool numbered) {
    const float edge=std::clamp(1.08f/zoom,1.f,1.65f);
    const float half=numbered ? 6.f : 5.f;
    for(float side:{-1.f,1.f}) {
        const float x=gap.x+side*(numbered?11.f:10.f);
        const float y=numbered?gap.y-half:gap.y;
        const float end=x+side*(numbered?-4.f:6.f);
        const float left=std::min(x,end), span=std::abs(end-x);
        rect(x-1-edge,gap.y-half-edge,2+2*edge,2*(half+edge),Ink,.90f*alpha);
        rect(left-edge,y-1-edge,span+2*edge,2+2*edge,Ink,.90f*alpha);
        rect(x-1,gap.y-half,2,half*2,Teal,alpha);
        rect(left,y-1,span,2,numbered?Ivory:Teal,alpha);
    }
}

// Narrow enamel rails have an open brass lip and two end stops. The wells
// stay rectangular to avoid looking like another live round in the spread.
void Presentation::Impl::signalRail(Vec2 center,float extent,float light) {
    const float l=center.x-extent, y=center.y, w=extent*2.f;
    rect(l-1,y-6,w+2,12,Ink,.92f*light);
    rect(l+1,y-7,w-2,14,Ink,.88f*light);
    rect(l+1,y-6,w-2,1,Brass,.83f*light);
    rect(l+1,y+5,w-2,1,0x8c623d,light);
    for(float x:{l,l+w-1}) rect(x,y-3,1,6,Champagne,light);
}

void Presentation::Impl::orderCard(const SignaturePlan& plan,int beat,float progress,const InstrumentSet* devices,bool fired) {
    // Only this exposure's emitter, live paths and refuge may be read. Static
    // strokes distinguish a stored observation from a moving launch arrow.
    const int tint=signatureInk(plan.kind);
    const float alpha=.60f+.40f*std::sin(Pi*progress);
    const auto source=plan.anchor(beat);
    const auto gap=plan.refugePoint(beat);
    if(isObservatoryArt(plan.kind)) {
        observatoryGuide(plan,beat,.5f,devices);
    } else {
        const int count=plan.count(beat),samples=std::min(12,count);
        for(int i=0;i<samples;++i) {
            const int ray=(2*i+1)*count/(2*samples);
            if(!InstrumentSet::rayActive(devices,beat,ray)) continue;
            const auto path=plan.path(beat,ray);
            guideTrace(path,path.hold,path.hold+.36f,6,tint,.71f*alpha);
        }
    }
    if(InstrumentSet::rayActive(devices,beat,0)) shape(art::Rim,source.x,source.y,21.f,21.f,tint,alpha);
    // Count on a separate plate. The aperture never moves and the full
    // indication vanishes during the unlit part of the memory sequence.
    const float light=.82f+.18f*alpha;
    openingNotch(gap,light,true);
    const auto plate=orderTagAnchor(gap,plan.focus,plan.width);
    if(plate.y==gap.y) {
        const float side=plate.x<gap.x?-1.f:1.f;
        const float a=gap.x+11.f*side,b=plate.x-13.f*side;
        line(a,gap.y,b,gap.y,3.f,Ink,.74f*light);
        line(a,gap.y,b,gap.y,1.3f,Brass,light);
    }
    signalRail(plate,13.f,light);
    for(int n=0;n<=beat;++n) {
        const float x=plate.x+6.f*(n-beat*.5f);
        rect(x-1.5f,plate.y-3.5f,3,7,fired?Gold:Teal,light);
        rect(x-1.5f,plate.y-3.5f,3,1.5f,Paper,light);
    }
    if(fired) rect(plate.x-10.f,plate.y+5.f,20,1.5f,Gold);
}

void Presentation::Impl::beatLights(Vec2 hull,const SignaturePlan& plan,int beat,float charge,bool preview) {
    if(plan.beats<2) return;
    const float pitch=11.f, x=hull.x-.5f*pitch*(plan.beats-1), y=hull.y+37.f;
    signalRail({hull.x,y},hull.x-x+8.f,.94f);
    for(int i=0;i<plan.beats;++i) {
        const float cx=x+i*pitch;
        if(i==beat) {
            // The shutter fills from the foot. Shape as well as colour
            // separates the live beat, unopened slots and spent dashes.
            rect(cx-3.5f,y-3.5f,7,7,preview?Teal:Gold,.37f);
            const float height=std::lerp(2.f,7.f,std::clamp(charge,0.f,1.f));
            rect(cx-3.5f,y+3.5f-height,7,height,preview?Teal:Gold);
            rect(cx-3.5f,y+3.5f-height,7,1.5f,Ivory);
        } else if(i>beat) {
            rect(cx-3,y-3,6,6,Ice,.65f);
            rect(cx-2,y-2,4,4,Navy,.95f);
        } else rect(cx-2.5f,y-.8f,5,1.6f,Muted,.68f);
    }
}
