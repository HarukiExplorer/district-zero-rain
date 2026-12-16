#pragma once

#include "BossBarrage.hpp"

#include <array>

namespace neon {

// Positions are designed on the 480-wide plate. Keeping the observations on
// that plate also preserves an already captured bearing during a viewport resize.
struct OpticalNormal {
    enum class Figure { None, Scales, Parallax, Transit, Prism, Vernier,
                        Relay, Occulted, Sextant, Wind, Balance, Distance, Rotor, Alignment, Hourglass, Horizon };
    Figure figure{};
    int volley{};
    float width{480.f};
    Vec2 first{}, second{};
    static constexpr float capture=.48f;

    static Figure chart(bool surveyor,int bar) {
        using enum Figure;
        constexpr std::array survey{Scales,Parallax,Transit,Prism,Vernier};
        constexpr std::array mirrors{Relay,Occulted,Sextant,Wind,Balance,Distance,Rotor,Alignment,Hourglass,Horizon};
        return surveyor ? survey[std::clamp(bar,1,5)-1] : mirrors[std::clamp(bar,1,10)-1];
    }
    bool active() const { return figure!=Figure::None; }
    bool surveyor() const { return active() && figure<=Figure::Vernier; }
    bool twoSources() const { return figure==Figure::Parallax || figure==Figure::Distance || figure==Figure::Sextant; }
    bool rulers() const { return figure==Figure::Scales || figure==Figure::Vernier; }
    bool graduated() const { return rulers() || figure==Figure::Transit; }
    static constexpr float tickLag=.024f;
    static constexpr int ticks=5;
    float hand() const { return volley%2 ? -1.f : 1.f; }
    Vec2 field(Vec2 p) const { return {p.x*(width/480.f),p.y}; }
    Vec2 plate(Vec2 p) const { return {p.x*(480.f/width),p.y}; }
    static float smooth(float x) {
        x=std::clamp(x,0.f,1.f);
        return x*x*(3.f-2.f*x);
    }
    float row(float y) const { return first.y<320.f ? 640.f-y : y; }
    int nodes() const {
        using enum Figure;
        switch(figure) {
        case Distance: case Balance: case Rotor: case Alignment: case Sextant: return 3;
        case Hourglass: return 5;
        case Wind: return 4;
        case Horizon: return 6;
        default: return 2;
        }
    }
    Vec2 pivot() const {
        const float x=std::clamp(first.x<240.f ? first.x+99.f : first.x-99.f,25.f,455.f);
        return {x,first.y+(first.y<320.f ? 56.f : -56.f)};
    }
    Vec2 prismSeam() const {
        return {first.x+(first.x<240.f ? 40.f : -40.f),first.y};
    }
    // These are the moving objects rendered in the warning. Outgoing rounds
    // always use the same function at contact, when an instrument stops.
    Vec2 node(int i,float progress=1.f) const {
        using enum Figure;
        const float h=hand(), rest=1.f-smooth(progress/.85f);
        auto station=[&](float x,float y){return Vec2{240.f+h*x,row(y)};};
        if(rulers()) {
            const float open=first.y<320.f ? 1.f : -1.f;
            const float travel=figure==Vernier ? (i ? 84.f : 0.f) : (i ? 32.f : 66.f);
            return {i ? 466.f : 14.f,std::clamp(first.y+open*rest*travel*(i ? 1.f : -1.f),8.f,632.f)};
        }
        switch(figure) {
        case Parallax: return station(i ? 155.f : -155.f,i ? 225.f : 143.f);
        case Transit: {
            const Vec2 hub=pivot();
            if(!i) return hub;
            const float angle=(first.y<320.f ? -1.f : 1.f)*1.5707963f+h*rest*1.6f;
            return {hub.x+56.f*std::cos(angle),hub.y+56.f*std::sin(angle)};
        }
        case Prism: {
            const Vec2 prism{std::clamp(first.x-h*30.f,20.f,460.f),first.y+(first.y<320.f ? 153.f : -153.f)};
            return i ? prism : Vec2{std::clamp(prism.x-56.f*h,12.f,468.f),prism.y+(first.y<320.f ? 65.f : -65.f)};
        }
        case Occulted: return station(i ? 95.f : 95.f-110.f*(1.f-rest),i ? 110.f : 136.f);
        case Sextant: {
            const float opening=armOpening(progress);
            if(i==1) return station(0.f,90.f);
            return station((i-1)*armLength*std::sin(opening),90.f+armLength*std::cos(opening));
        }
        case Hourglass: {
            if(i==2) return station(0.f,164.f);
            const float wing=(i<2 ? -1.f : 1.f)*(148.f-69.f*rest);
            return station(wing,i==1 || i==4 ? 224.f-42.f*rest : 104.f+42.f*rest);
        }
        case Wind: return station(-156.f+104.f*i,103.f+34.f*i);
        case Balance:
            if(i==0) return station(0.f,155.f);
            return station(i==1 ? -107.f : 107.f,155.f+(i==1 ? -1.f : 1.f)*(31.f-51.f*rest));
        case Distance:
            if(i==0) return station(-44.f,132.f);
            return i==1 ? station(16.f,170.f) : station(161.f,107.f);
        case Rotor: {
            const float a=(i+volley%3)*2.0943951f+h*(.48f-1.6f*rest);
            return {240.f+139.f*std::cos(a),row(176.f+66.f*std::sin(a))};
        }
        case Alignment: return station(-129.f+129.f*i,116.f+25.f*i+(i==2 ? 78.f*rest : 0.f));
        case Horizon: {
            // The relay traces a semicircle, then bounces to the antipodal mirror.
            const float a=i==5 ? .08f : 3.14159265f*i*.25f+.08f;
            return station(169.f*std::cos(a),167.f-85.f*std::sin(a)+(i==5 ? 12.f : 0.f));
        }
        default: return station(i ? 115.f : -96.f,i ? 184.f : 120.f);
        }
    }
    int emitter(bool echo) const {
        if(rulers()) {
            // The scales sit three units inside the pilot limits. Near an
            // edge, arm the far scale so the pilot cannot stand behind the
            // gun, or have a burst start on top of the cockpit.
            if(first.x<86.f) return 1;
            if(first.x>394.f) return 0;
            return volley%2;
        }
        if(figure==Figure::Parallax) return int(echo);
        if(figure==Figure::Distance) return echo ? 2 : 1;
        if(figure==Figure::Sextant) return echo ? 2 : 0;
        if(figure==Figure::Hourglass) return 2;
        if(figure==Figure::Rotor) return (volley+1)%3;
        if(figure==Figure::Balance) return first.y<320.f ? 1 : 2;
        return nodes()-1;
    }
    float facetAngle(int i,float progress) const {
        // At the lock the facet bisects the incident and outgoing travel
        // vectors. It therefore points at the next relay (or the actual shot).
        const int source=emitter(false);
        const bool terminal=i==source || (twoSources() && i==emitter(true));
        const int previous=figure==Figure::Sextant ? 1 : figure==Figure::Distance || figure==Figure::Balance ? 0 :
                           figure==Figure::Rotor ? (i+2)%3 : std::max(0,i-1);
        const auto center=field(node(i)), before=field(node(previous));
        const auto sight=figure==Figure::Sextant ? reading(i==2,0.f) : first;
        const auto after=field(terminal ? sight : node((i+1)%nodes()));
        const float a=std::atan2(center.y-before.y,center.x-before.x);
        const float b=std::atan2(after.y-center.y,after.x-center.x);
        const float tangent=a+.5f*std::remainder(b-a,6.2831853f);
        const float turn=figure==Figure::Alignment ? .91f*(i+1) : figure==Figure::Rotor ? 1.52f : .32f;
        return tangent+hand()*turn*(1.f-smooth(progress/.85f));
    }
    float echoDelay() const {
        if(figure==Figure::Distance) {
            const auto lamp=node(0), nearNode=node(1), farNode=node(2);
            return (std::hypot(farNode.x-lamp.x,farNode.y-lamp.y)-std::hypot(nearNode.x-lamp.x,nearNode.y-lamp.y))/360.f;
        }
        if(figure==Figure::Sextant) return 1.f/3.f;
        return figure==Figure::Parallax ? .25f : 0.f;
    }
    // Both the pre-fire tell and the live discharge use seconds relative
    // to the first flash. A delayed facet reaches the tip on its own beat.
    float guideProgress(bool echo,float duration,float clock,float hold) const {
        const float reveal=figure==Figure::Parallax && echo ? capture : .40f;
        const float lead=(1.f-reveal)*duration;
        return std::clamp((clock+lead)/std::max(.001f,hold+lead),0.f,1.f);
    }
    static float warningLength(bool surveyor,int phase) {
        if(surveyor) return phase==2 || phase==5 ? 1.32f : 1.10f;
        return phase==10 ? 1.43f : phase==4 || phase==8 ? 1.27f : phase==3 || phase==9 ? 1.20f : 1.05f;
    }
    // Every joint in the optical feed carries a real gun. Odd addresses
    // are the small splices between mirrors, even addresses the instruments.
    int portCount() const { return 2*nodes()-1; }
    Vec2 port(int id,float progress=1.f) const {
        if(id%2==0) return node(id/2,progress);
        const int from=(figure==Figure::Distance || figure==Figure::Balance) ? 0 : id/2;
        const auto a=node(from,progress),b=node(id/2+1,progress);
        return {(a.x+b.x)*.5f,(a.y+b.y)*.5f};
    }
    int relayBeats() const { return twoSources() || figure==Figure::Hourglass ? 4 : std::max(2,(portCount()-1+2)/3); }
    float relayDelay(int beat) const {
        if(figure==Figure::Hourglass) return .20f+.225f*beat;
        if(twoSources()) return beat==0 ? .105f : echoDelay()+.18f+.245f*(beat-1);
        return .32f+beat*(relayBeats()==2 ? .40f : .27f);
    }
    float releaseTail() const { return relayDelay(relayBeats()-1)+.18f; }
    int relayPorts(int beat) const {
        // On the outer semicircle adjacent facets can fire in unison, but all
        // the independent nodes participate before the circuit resets.
        const int visits=std::max(relayBeats(),portCount()-1);
        return (beat+1)*visits/relayBeats()-beat*visits/relayBeats();
    }
    int relayPort(int beat,int station) const {
        if(figure==Figure::Sextant) return beat+1;
        if(figure==Figure::Hourglass) return 4+(station ? 1 : -1)*(beat+1);
        const int ports=portCount(),visits=std::max(relayBeats(),ports-1);
        const int ordinal=1+(beat*visits/relayBeats()+station)%(ports-1);
        const bool backward=surveyor() ? volley%2!=0 : figure==Figure::Wind || figure==Figure::Horizon || volley%2==0;
        return (2*emitter(false)+(backward ? -ordinal : ordinal)+ports)%ports;
    }
    Vec2 relayTarget(int beat) const {
        // An afterimage starts at the observation, then crosses the commonly
        // used neighbouring pocket. The sequence is fixed once the glass locks.
        const float side=first.x<80.f ? 1.f : first.x>400.f ? -1.f : hand();
        const float vertical=first.y<110.f ? 1.f : first.y>530.f ? -1.f : -hand();
        const float k=float(beat+1),zig=beat%2 ? -1.f : 1.f;
        Vec2 step{};
        using enum Figure;
        switch(figure) {
        case Scales: case Vernier: step={0.f,vertical*(beat%2 ? -24.f : 37.f)}; break;
        case Transit: step={side*33.f*zig,vertical*24.f}; break;
        case Prism: step={side*(beat%2 ? -28.f : 46.f),vertical*12.f}; break;
        case Parallax: step={side*31.f*zig,vertical*(beat<2 ? 24.f : -30.f)}; break;
        case Occulted: case Balance: step={side*46.f*zig,vertical*22.f*zig}; break;
        case Distance: step={side*(beat<2 ? 35.f : -36.f),vertical*28.f*zig}; break;
        case Sextant: step={side*division*(beat-1.5f),vertical*14.f*zig}; break;
        case Hourglass: step={side*23.f*zig,vertical*21.f*(beat-1.5f)}; break;
        case Wind: step={side*(23.f*k-32.f),vertical*29.f}; break;
        case Rotor: case Horizon: step={side*45.f*std::cos(k*1.9f),vertical*43.f*std::sin(k*1.9f)}; break;
        case Alignment: step={side*44.f*zig,vertical*(beat%2 ? 13.f : -32.f)}; break;
        default: step={side*43.f*zig,vertical*(beat%2 ? -14.f : 27.f)}; break;
        }
        const Vec2 sight=figure==Parallax && beat>=1 ? second : first;
        return {std::clamp(sight.x+step.x,12.f,468.f),std::clamp(sight.y+step.y,12.f,628.f)};
    }
    int raysPerPort(int beat,int initialCount) const {
        // Odd banks give every firing port a true centre ray at its sight.
        const int charge=figure==Figure::Prism ? 2*initialCount-2 : initialCount;
        return std::max(7,(charge/relayPorts(beat))|1);
    }
    bool skimsRim(int station) const { return figure==Figure::Alignment && station==0; }
    // One joint follows the reflected sight while its partner sends a train
    // along the frame of the instrument. The train bends onto the border,
    // then keeps the tangent it had when it reached that border.
    BarragePath rimReflection(int beat,Vec2 source,int index,int count,float speed) const {
        const bool vertical=volley%2==0;
        const float sign=(beat ? -1.f : 1.f)*(volley%4<2 ? -1.f : 1.f);
        const float slot=float(index)/(count-1);
        const float depth=7.f+slot*54.f;
        const float across=sign<0.f ? depth : (vertical?480.f:640.f)-depth;
        const float along=vertical ? source.y : source.x;
        const float length=vertical ? 640.f : 480.f;
        const float direction=along<length*.5f ? 1.f : -1.f;
        // Give the rake a common arrival. Outer teeth travel farther
        // along the edge, inner teeth leave with a faster tangent.
        const float near=sign<0.f ? 7.f : (vertical?480.f:640.f)-7.f;
        const float transit=std::max(1.12f,std::abs(near-(vertical ? source.x : source.y))/390.f);
        const float landing=along+direction*(39.f+slot*179.f);
        const Vec2 end=vertical ? Vec2{across,landing} : Vec2{landing,across};
        const float skim=direction*(1.12f-.31f*slot)*speed;
        const Vec2 tangent=vertical ? Vec2{0,skim} : Vec2{skim,0};
        const Vec2 launch{2.f*(end.x-source.x)/transit-tangent.x,2.f*(end.y-source.y)/transit-tangent.y};
        return {.origin=field(source),.velocity=field(launch),
                .acceleration=field({(tangent.x-launch.x)/transit,(tangent.y-launch.y)/transit}),
                .curveTime=transit,.kind=BulletKind::Needle,.hold=relayDelay(beat)};
    }
    // Two sightings define a signed chord about the optical centre. A slow
    // sidestep stays under the aperture. A broad sweep exposes the opposing
    // edge, where the outer slivers turn back against the pilot's rotation.
    int sweepSense() const {
        const float x=first.x-240.f,y=first.y-320.f;
        const float chord=x*(second.y-first.y)-y*(second.x-first.x);
        if(std::abs(chord)<=104.f*std::max(120.f,std::hypot(x,y))) return 0;
        return chord<0.f ? -1 : 1;
    }
    int reflectedWing(int station,int count) const {
        if(count<7 || station || skimsRim(station) || !sweepSense()) return 0;
        return std::min(4,(count+2)/4);
    }
    BarragePath reflectedRay(int beat,Vec2 source,int i,int size,float speed) const {
        const bool vertical=std::abs(first.x-240.f)*4.f>std::abs(first.y-320.f)*3.f;
        const float across=vertical ? 480.f : 640.f, along=vertical ? 640.f : 480.f;
        const float side=(vertical ? first.x : first.y)>across*.5f ? 1.f : -1.f;
        const float direction=(vertical ? side : -side)*sweepSense();
        const float depth=11.f+32.f*(i/2)+9.f*(i%2)+6.f*(beat%2);
        const float rail=side>0.f ? depth : across-depth;
        const float landing=std::clamp(along-(vertical ? first.y : first.x),112.f,along-112.f);
        const auto xy=[&](float u,float v){ return vertical ? Vec2{u,v} : Vec2{v,u}; };
        const Vec2 goal=xy(rail,landing);
        const float dx=goal.x-source.x, dy=goal.y-source.y;
        // Limit even the longest opening chord to 15 pixels per 60 Hz
        // step. The terminal tangent can oppose the initial displacement.
        const float alongTrack=direction*(vertical ? dy : dx)*speed;
        const float budget=900.f*900.f-speed*speed;
        const float minimum=2.f*(std::sqrt(alongTrack*alongTrack+budget*(dx*dx+dy*dy))-alongTrack)/budget;
        const float transit=std::max({.86f,std::hypot(dx,dy)/450.f,minimum})+.10f*i/(size-1);
        // A quadratic Bezier with the control point on the same rail as
        // the exit stays on the glass all the way to its terminal tangent.
        const float room=direction>0.f ? landing : along-landing;
        const float slide=direction*std::min(speed,2.f*(room-8.f)/transit);
        const Vec2 tangent=xy(0.f,slide);
        const Vec2 launch{2.f*dx/transit-tangent.x,2.f*dy/transit-tangent.y};
        return {.origin=field(source),.velocity=field(launch),
                .acceleration=field({(tangent.x-launch.x)/transit,(tangent.y-launch.y)/transit}),
                .curveTime=transit,.kind=BulletKind::Needle,.hold=relayDelay(beat)};
    }
    // Sample a single optical wavefront on the 480-wide plate. The
    // longitudinal coordinate shapes the leading edge. The angular
    // coordinate keeps each pencil of rays on its side of a passage.
    BarragePath exposure(Vec2 origin,float axis,float spread,float bearing,float slot,
                         float speed,float train,BulletKind ink,float delay,int row) const {
        using enum Figure;
        constexpr float pi=3.14159265f;
        const float a=spread*bearing,side=hand()*(row%2 ? -1.f : 1.f);
        const float w=std::abs(slot);
        float radius=1.f,turn=0.f,shear=0.f;
        switch(figure) {
        case Scales:
            // Each pair of graduations is equally far from the axis.
            radius=row==0 ? .97f/std::cos(a) : 1.12f-.087f*std::floor(3.99f*w);
            break;
        case Parallax:
            // The steep half of one reading meets the shallow half of the other.
            radius=.96f+.18f*side*slot;
            break;
        case Transit:
            radius=.98f+.07f*side*slot;
            shear=-.16f*slot;
            break;
        case Prism:
            radius=1.11f-.30f*w;
            break;
        case Vernier:
            // A coarse ruler and a fine ruler slide past each other.
            radius=.98f+(row==0 ? .046f : .17f)*std::cos((row%2 ? 2.f : 3.f)*pi*slot);
            break;
        case Relay:
            radius=1.14f/(std::cos(a)+.90f*std::abs(std::sin(a)));
            break;
        case Occulted:
            // A concave crescent, followed by its convex shadow.
            radius=row%2 ? 1.10f-.30f*w*w : .82f/(1.f-.87f*(1.f-std::cos(a)));
            break;
        case Sextant:
            radius=1.f-.15f*std::abs(std::remainder(6.f*slot,2.f));
            break;
        case Wind:
            // A gust displaces the wings, returns them to the sight line,
            // and releases them with the opposite lateral velocity.
            radius=.96f+.15f*side*std::sin(pi*slot);
            shear=.35f*side*w;
            break;
        case Balance:
            radius=.97f+.19f*side*slot;
            shear=-.17f*slot;
            break;
        case Distance:
            // Constant axial speed creates two crossing straight chords.
            radius=std::min(.91f,1.26f*std::cos(spread))/std::cos(a);
            break;
        case Rotor:
            radius=.96f+.18f*side*slot;
            // A narrow secondary pencil turns through a proportionally
            // smaller angle so its falling wing cannot collapse into a line.
            turn=side*(row ? .82f*spread : .72f)*w;
            break;
        case Alignment:
            radius=.82f+.14f*std::floor(1.5f*(1.f+.99f*side*slot));
            break;
        case Hourglass:
            radius=.84f+.25f*w;
            break;
        case Horizon: {
            // A foreshortened half-ellipse follows the arc of the lens.
            const float s=std::sin(a);
            radius=1.13f/std::sqrt(1.f+1.62f*s*s);
            break;
        }
        default: break;
        }
        const float pace=speed*(radius+.20f*train);
        const Vec2 v{std::cos(axis+a)*pace,std::sin(axis+a)*pace};
        if(shear!=0.f) {
            // P(t) = origin + vt + normal * t(1-t/T). The plate transform
            // must apply to both derivatives, including the exit tangent.
            const Vec2 normal{-v.y*shear,v.x*shear};
            const float t=figure==Transit ? .40f : .66f;
            return {.origin=field(origin),.velocity=field({v.x+normal.x,v.y+normal.y}),
                    .acceleration=field({-2.f*normal.x/t,-2.f*normal.y/t}),.curveTime=t,
                    .kind=ink,.hold=delay};
        }
        return {.origin=field(origin),.velocity=field(v),.curveTime=turn==0.f ? 0.f : .68f,
                .kind=ink,.turnRate=turn,.hold=delay,.turnAspect=width/480.f};
    }
    // Lengthen a train if the number of slivers per bearing rises.
    // The cap preserves the next passage when the mirror is very close.
    static float pitch(int count,int groups) {
        return std::clamp(.12f*(count-1)/groups,1.12f,1.95f);
    }
    BarragePath relayRay(int beat,int station,int index,int count,float speed) const {
        const auto source=port(relayPort(beat,station)),target=relayTarget(beat);
        if(skimsRim(station)) return rimReflection(beat,source,index,count,speed);
        const int wing=reflectedWing(station,count);
        if(index<wing || index>=count-wing)
            return reflectedRay(beat,source,index<wing ? index : index-count+wing*2,2*wing,speed);
        index-=wing;
        count-=2*wing;
        const float x=target.x-source.x,y=target.y-source.y;
        const float distance=std::hypot(x,y),slot=2.f*index/(count-1)-1.f;
        const float axis=std::atan2(y,x),spread=std::atan2(surveyor() ? 78.f : 108.f,std::max(58.f,distance));
        const int groups=std::clamp(int(distance*spread/24.f),1,std::max(1,count/4));
        const float lane=std::round(slot*groups),tooth=slot*groups-lane;
        const float bearing=(lane+.25f*tooth)/groups;
        const auto ink=(beat+station)%2 ? BulletKind::Needle : BulletKind::Diamond;
        return exposure(source,axis,spread,bearing,lane/groups,speed*(1.04f+.075f*beat),
                        tooth*pitch(count,groups),ink,relayDelay(beat),1+beat+station);
    }
    // The two arms sweep the same seven intervals. The second dial is
    // displaced half a graduation and sounds a third of a second later.
    static constexpr float armLength=166.f, sectorAngle=1.16f, division=44.f;
    static float armOpening(float charge) { return .33f+(sectorAngle-.33f)*smooth(charge/.63f); }
    Vec2 reading(bool echo,float notch) const {
        const float half=first.x<240.f ? .5f : -.5f;
        return {first.x+division*(notch+(echo ? half : 0.f)),first.y};
    }
    BarragePath sextantRay(bool echo,float slot,float speed,BulletKind ink) const {
        const auto lamp=node(emitter(echo));
        const float notch=std::round(slot*3.f),tooth=slot*3.f-notch;
        const auto goal=reading(echo,notch+.12f*tooth);
        const float crossing=std::max(.83f,std::hypot(first.x-240.f,first.y-lamp.y)/speed);
        const float travel=crossing+.19f*tooth;
        return {.origin=field(lamp),.velocity=field({(goal.x-lamp.x)/travel,(goal.y-lamp.y)/travel}),
                .kind=ink,.hold=echo ? echoDelay() : 0.f};
    }
    BarragePath hourglassRay(float slot,float speed,BulletKind ink) const {
        const auto neck=node(emitter(false));
        const float dx=first.x-neck.x,dy=first.y-neck.y;
        const float group=std::round(slot*4.f),tooth=slot*4.f-group;
        const float fall=std::max(.92f,std::hypot(dx,dy)/speed)+.026f*group*hand()+.24f*tooth;
        // On the chord to the captured sight, add 4*w*t*(1-t).
        // All nine ribs meet at t=1 and coast on their own exit tangent.
        // The horizontal control point stays inside even for a corner bait.
        const float mid=neck.x+.5f*dx;
        const float w=.42f*std::min(mid,480.f-mid)*(group+.16f*tooth)*.25f;
        return {.origin=field(neck),.velocity=field({(dx+4.f*w)/fall,dy/fall}),
                .acceleration=field({-8.f*w/(fall*fall),0.f}),.curveTime=fall,.kind=ink};
    }
    BarragePath ray(bool echo,int index,int count,float speed,BulletKind ink) const {
        using enum Figure;
        const float slot=count>1 ? 2.f*index/(count-1)-1.f : 0.f;
        if(figure==Sextant) return sextantRay(echo,slot,speed,ink);
        if(figure==Hourglass) return hourglassRay(slot,speed,ink);
        const Vec2 origin=node(emitter(echo));
        const auto target=(echo && figure==Parallax) ? second : first;
        float azimuth=std::atan2(target.y-origin.y,target.x-origin.x);
        float hold=echo ? echoDelay() : 0.f;
        float splay=.81f;
        if(graduated()) {
            const float direction=rulers() ? (emitter(false) ? -1.f : 1.f) : (target.x<origin.x ? -1.f : 1.f);
            azimuth=direction>0.f ? 0.f : 3.14159265f;
            // At the opposite corner the widest ruler reaches at most
            // 456*tan(.13) units beyond its sight, leaving room for a
            // focused 72-unit escape and both collision radii.
            splay=figure==Scales ? .125f : figure==Vernier ? .13f : .117f;
            hold=tickLag*(index%ticks);
        } else if(figure==Prism) {
            // One cone cuts through the original aim. The equally refracted
            // companion leaves both sides of the displaced seam visible.
            const auto seam=prismSeam();
            const float axis=std::atan2(seam.y-origin.y,seam.x-origin.x);
            const float bevel=std::remainder(azimuth-axis,6.2831853f);
            azimuth=axis+(echo ? -bevel : bevel);
            splay=.49f*std::abs(bevel);
        } else if(figure==Parallax || figure==Distance) {
            splay=echo ? .55f : .68f;
        } else if(figure==Wind) {
            splay=.59f;
        } else if(figure==Rotor) {
            splay=.67f;
        }
        float bearing=slot;
        float train=0.f;
        if(graduated()) {
            // The earlier ticks also travel faster, so a later graduation
            // never catches one that has already passed the scale.
            train=.47f*(.5f*(ticks-1)-float(index%ticks));
        } else if(figure==Prism) {
            // Interleave five staggered rows to expose the two faces of
            // the prism without narrowing the slit between them.
            train=.46f*(float(index%5)-2.f);
        } else {
            // Resolve each spoke into a short pencil of fast and slow slivers.
            // Keep distinct passages even beside a mirror, where filling the
            // entire fan evenly would turn it into an unavoidable solid cone.
            const float distance=std::hypot(target.x-origin.x,target.y-origin.y);
            const int groups=std::clamp(int(distance*splay/30.f),1,std::max(1,count/5));
            const float station=std::round(slot*groups);
            train=slot*groups-station;
            bearing=(station+.24f*train)/groups;
            train*=pitch(count,groups);
        }
        return exposure(origin,azimuth,splay,bearing,bearing,speed,train,ink,hold,int(echo));
    }
};

} // namespace neon
