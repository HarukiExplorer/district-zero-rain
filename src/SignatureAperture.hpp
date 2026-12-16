#pragma once

#include "BossBarrage.hpp"
#include "GuardianPhrasing.hpp"
#include "SignatureFront.hpp"

namespace neon {

// Surface guns lay streams alongside the instrument's route. Historical
// practice scores keep their short-lived inward exposures.
struct SignatureAperture {
    BossSignature kind{};
    int beat{}, sector{}, rank{}, hand{1};
    float age{}, windup{}, width{}, height{}, xScale{1.f};
    float left{}, right{}, top{}, bottom{};
    bool fired{}, flowing{}, alongHeight{}, phrased{}, contoured{};

    bool active() const { return kind!=BossSignature::None; }
    bool contains(Vec2 at,float grace=0.f) const {
        return active() && at.x>=left-grace && at.x<=right+grace && at.y>=top-grace && at.y<=bottom+grace;
    }
    void protectHandoff(Vec2 from,Vec2 to) {
        // A pilot flying the score may be one short hop beyond the last
        // instrument. Keep its departure and destination in the next wave.
        // A runaway pilot in the opposite quarter cannot drag the opening.
        const float guard=20.f;
        left=std::min({left,from.x-guard,to.x-guard}); right=std::max({right,from.x+guard,to.x+guard});
        top=std::min({top,from.y-guard,to.y-guard}); bottom=std::max({bottom,from.y+guard,to.y+guard});
    }
    void arm(const SignaturePlan& p,int district,int pulse,float warning,bool handoff=false) {
        *this={};
        if(!p.mobileCounter || !p.fieldControl || p.legacyRecording || !p.fullField ||
           p.kind==BossSignature::None || p.width<120.f || p.beats<1) return;
        if(p.liveAmmunition && p.kind==BossSignature::BinaryStar) return;
        if(p.liveAmmunition && !handoff) {
            // These moves supply their own moving objects or require the
            // pilot to memorize a sequence. Leave the scene to those guns;
            // the guard on the outgoing route can still release on the coda.
            using enum BossSignature;
            switch(p.kind) {
            case RelayEcho: case RelayMute: case RouteSwitch: case RavenSlip:
            case Spillway: case ValveWake: case GateLatch: case Quire:
            case Oculus: case Catalogue: case Syzygy: case Saros:
            case Bobline: case WaxDrip: case SplitPrism: return;
            default: break;
            }
        }
        kind=p.kind; sector=district; beat=pulse; rank=int(p.difficulty); hand=p.side;
        flowing=p.liveAmmunition;
        phrased=flowing && p.phrasedBanks;
        contoured=phrased && p.signatureBanks;
        // Signals run across the line, raven feathers and stamped leaves
        // descend, sluices pump upward. Radio and optical mounts exchange
        // axes with the receiving instrument.
        alongHeight=sector==2 || sector==4 || sector==5 ||
                    ((sector==3 || sector==6) && (beat+int(kind))%2==0);
        if(handoff && flowing) alongHeight=!alongHeight;
        width=p.width; height=p.height; windup=warning;
        const auto station=p.refugePoint(beat);
        left=right=station.x; top=bottom=station.y;
        const auto include=[&](Vec2 at) {
            left=std::min(left,at.x); right=std::max(right,at.x);
            top=std::min(top,at.y); bottom=std::max(bottom,at.y);
        };
        // The previous hold, the move being read, and the following beat
        // can coexist while the outer guns cross the battlefield.
        include(beat ? p.refugePoint(beat-1) : p.focus);
        for(int n=beat+1;n<p.beats && p.delay(n)-p.delay(beat)<1.55f;++n)
            include(p.refugePoint(n));
        if(p.kind==BossSignature::Seal) {
            const float angle=p.beats>2 ? p.openAngle(2) : p.focus.x<p.width*.5f ? 0.f : 3.141593f;
            include({p.focus.x+85.f*std::cos(angle),p.focus.y+85.f*std::sin(angle)});
        }
        const float margin=72.f-7.f*rank;
        left-=margin; right+=margin; top-=margin; bottom+=margin;
    }
    float releaseDelay(int edge) const {
        if(flowing) return (edge%2==int(hand>0) ? .12f : 0.f);
        const bool side=edge<2;
        const bool leadSide=(sector+beat+int(isMidbossSignature(kind)))%2==0;
        const float pair=side==leadSide ? 0.f : .16f;
        return pair+((edge%2==int(hand>0)) ? .065f : 0.f);
    }
    float travelTime() const { return flowing ? .74f+.08f*(4-rank) : .58f+.06f*(4-rank); }
    float duration() const { return (flowing ? .38f : .225f)+travelTime(); }
    static constexpr float bulletRadius=4.6f;
    bool enabled(int edge) const {
        if(flowing && (edge<2)!=alongHeight) return false;
        switch(edge) {
        case 0: return left>10.f*xScale;
        case 1: return right<width-10.f*xScale;
        case 2: return top>13.f;
        default: return bottom<height-14.f;
        }
    }
    int edgeCount(int edge) const {
        if(!enabled(edge)) return 0;
        if(flowing) {
            const float bank=edge==0 ? left/xScale : edge==1 ? (width-right)/xScale : edge==2 ? top : height-bottom;
            const float pitch=sector==1 ? 15.f : sector==4 ? 14.f : 16.f;
            return std::clamp(1+int(bank/pitch),2,64);
        }
        return 1+int(std::ceil(std::min(256.f,(edge<2 ? height : width/xScale)/10.f)));
    }
    BarragePath stream(int edge,int tooth) const {
        const bool side=edge<2, high=edge%2;
        const float border=side ? width/xScale : height;
        const float length=side ? height : width/xScale;
        const float inner=edge==0 ? left/xScale : edge==1 ? right/xScale : edge==2 ? top : bottom;
        const float low=high ? inner : 2.f, upper=high ? border-2.f : inner;
        const int teeth=edgeCount(edge);
        const float lane=std::lerp(low,upper,(tooth+.5f)/teeth);
        const int group=sector==1 ? 4 : sector==3 ? 3 : 5;
        const float lamp=std::lerp(low,upper,std::clamp((tooth/group*group+group*.5f)/teeth,0.f,1.f));
        const float tx=travelTime();
        const float direction=sector==4 ? -1.f : sector==5 ? 1.f :
                              (high==(hand>0) ? -1.f : 1.f);
        const float start=direction>0.f ? -7.f : length+7.f;
        // Knots fan apart in their own outer bank. At the end of the bend,
        // lateral velocity reaches zero and the grains leave the far rim.
        const float bend=sector==2 ? .92f : sector==3 ? .60f : sector==4 ? .33f : sector==6 ? .76f : .12f;
        const float startLane=std::lerp(lane,lamp,bend);
        const float taper=.51f*tx;
        const float spread=2.f*(lane-startLane)/taper;
        // Compose the entire visible bank as one figure. Each grain keeps
        // its ordered lane, so the longitudinal folds cannot close a refuge.
        const float u=(tooth+.5f)/teeth;
        float relief,lag;
        if(contoured) {
            // Mirror the whole figure on the answering bank. Only order
            // and depth change. The same sleeves and clear lane remain.
            const bool mirror=(beat+int(high)+int(hand>0))%2!=0;
            const float face=signatureFront(kind,mirror ? 1.f-u : u,beat);
            relief=.905f+.285f*face;
            lag=.201f*(1.f-face);
        } else if(phrased) {
            const float face=guardianFront(sector,isMidbossSignature(kind),2.f*u-1.f,edge%2,beat);
            relief=.89f+.26f*face+.02f*(tooth%group);
            lag=.16f*(1.f-face)+.012f*(tooth%group);
        } else {
            relief=1.f+.035f*(tooth%group);
            lag=sector==3 ? .040f*(tooth%group) :
                sector==5 ? .034f*(tooth/group%4) : .020f*(tooth%group);
        }
        const float pace=direction*(length+25.f)/tx*relief;
        const float thrust=sector==4 ? .52f : sector==2 ? .24f : 0.f;
        const auto field=[&](float cross,float along) {
            return side ? Vec2{cross*xScale,along} : Vec2{along*xScale,cross};
        };
        const float delay=releaseDelay(edge)+lag;
        const auto ink=sector==3 || sector==4 ? BulletKind::Orb :
                       sector==1 || sector==2 ? BulletKind::Needle : BulletKind::Diamond;
        return {.origin=field(startLane,start),.velocity=field(spread,pace*(1.f-thrust)),
                .acceleration=field(-spread/taper,thrust*pace/taper),
                .curveTime=taper,.kind=ink,.hold=delay};
    }
    BarragePath path(int edge,int tooth) const {
        if(flowing) return stream(edge,tooth);
        const float u=float(tooth)/(edgeCount(edge)-1);
        const float sign=edge%2 ? -1.f : 1.f;
        const bool side=edge<2;
        const float extent=side ? width/xScale : height;
        const float contact=side ? (edge==0 ? left : right)/xScale : edge==2 ? top : bottom;
        const float origin=edge%2 ? extent+7.f : -7.f;
        // Shape the edge of the passage like each gun: signal blocks,
        // folded wings, a carrier wave, a rising sluice, nibs and eclipses.
        // The crest always recedes away from the advertised opening.
        float crest{};
        switch(sector) {
        case 1: crest=3.f*((tooth/4+beat)%3); break;
        case 2: crest=16.f*std::abs(2.f*u-1.f); break;
        case 3: crest=8.f*(1.f+std::sin(12.56637f*u+beat)); break;
        case 4: crest=18.f*u*u; break;
        case 5: crest=10.f*std::abs(4.f*u-2.f); break;
        default:
            // Only the outside edge changes; each chart keeps its own
            // route inside. In a binary eclipse two concave limbs arrive.
            switch(kind) {
            case BossSignature::SplitPrism: case BossSignature::Syzygy:
                crest=17.f*std::abs(std::sin(6.2831853f*u)); break;
            case BossSignature::Meridian: case BossSignature::SightWire:
                crest=3.f*((tooth/5+beat)%3); break;
            case BossSignature::SolarWind: case BossSignature::Precession:
                crest=8.f*(1.f+std::sin(9.424778f*u+beat*hand)); break;
            case BossSignature::BinaryStar: {
                const float limb=2.f*std::abs(2.f*u-1.f)-1.f;
                crest=18.f*limb*limb; break;
            }
            default: crest=19.f*(1.f-4.f*u*(1.f-u)); break;
            }
            break;
        }
        const float end=origin+sign*std::max(3.f,sign*(contact-origin)-crest);
        const float t=travelTime(),speed=(end-origin)/t;
        const Vec2 from=side ? Vec2{origin*xScale,height*u} : Vec2{width*u,origin};
        const float bend=sector==4 ? .58f : sector==2 || sector==6 ? -.34f : 0.f;
        const Vec2 v=side ? Vec2{speed*xScale*(1.f-bend),0.f} : Vec2{0.f,speed*(1.f-bend)};
        const Vec2 a=side ? Vec2{2.f*bend*speed*xScale/t,0.f} : Vec2{0.f,2.f*bend*speed/t};
        const auto ink=sector==6 ? (side ? BulletKind::Orb : BulletKind::Diamond) :
                       sector==4 ? BulletKind::Orb : side ? BulletKind::Needle : BulletKind::Diamond;
        return {.origin=from,.velocity=v,.acceleration=a,.curveTime=t,.kind=ink,
                .hold=releaseDelay(edge),.extinguishAtBend=true};
    }
    void refit(float ratio) {
        width*=ratio; xScale*=ratio; left*=ratio; right*=ratio;
    }
};
} // namespace neon
