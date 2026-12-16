#pragma once

#include "BossBarrage.hpp"

namespace neon {

// A side bank draws a longitudinal silhouette. u runs from the first
// engraved tooth to the last, independent of the number of active guns.
// A higher point lights and fires earlier and stays ahead in flight.
// The transverse coordinate belongs to SignatureAperture throughout.
inline float signatureFront(BossSignature kind,float u,int beat) {
    using enum BossSignature;
    constexpr float pi=3.14159265f;
    const auto square=[](float x){ return x*x; };
    const auto wave=[](float t){ return .5f-.5f*std::cos(2.f*pi*t); };
    const auto fold=[](float t){ return std::abs(2.f*std::remainder(t,1.f)); };
    const auto dome=[&](float t){ return std::sqrt(std::max(0.f,1.f-square(t))); };
    const auto peak=[&](float t){ return 1.f/(1.f+square(t)); };
    const auto step=[](float t,int n){ return std::min(float(n-1),std::floor(t*n))/(n-1); };
    const auto lancet=[&](float t){ return dome(.5f+.5f*fold(t))/.8660254f; };
    u=std::clamp(u,0.f,1.f);
    const float x=2.f*u-1.f,r=std::abs(x);
    const float phase=(beat%4)*.25f;
    switch(kind) {
    // Ticket and crossing. A punched arc, a strip of perforations and
    // two ticket folds contrast with the square stops at the signal.
    case TicketPunch:   return 1.f-dome(x*1.48f);
    case Perforation:   return dome(fold(3.f*u+.5f));
    case FareFold:      return std::abs(1.f-1.75f*r);
    case Crossing:      return u<.5f ? 1.46f*u : .27f+1.46f*(1.f-u);
    case GateLatch:     return std::clamp(2.9f*r-.74f,0.f,1.f);
    case RouteSwitch:   return u<.33f ? .36f*(1.f-u/.33f) : (u-.33f)/.67f;
    case BlockToken:    return step(u,3);
    // Cables and feathers. A taut line sags into a catenary, then
    // the weights exchange ends. The larger wing has a sharp wrist.
    case Tightrope:     return u;
    case Slackline:     return (std::cosh(2.4f*x)-1.f)/4.556947f;
    case Counterweight: return .5f+.5f*std::tanh(5.f*(x-.28f*std::cos(2.f*pi*phase)));
    case WingDive:      return std::sin(pi*.86f*r);
    case ScissorDive:   return 1.f-r;
    case RavenSlip:     return .68f*u+.32f*fold(3.f*u);
    case WakeShadow:    return .74f*wave(u-.12f)+.26f*wave(2.f*u-.24f);
    // Resonant forks and radio. Integer harmonics share nodes; a
    // chirp tightens as the antenna turns. Mute leaves a flat interval.
    case ForkProngs:    return square(wave(2.f*u));
    case BeatNote:      return .5f+.5f*std::sin(pi*u)*std::cos(6.f*pi*u);
    case Overtone:      return .66f*wave(u)+.34f*wave(3.f*u);
    case RelayEcho:     return (1.f-.57f*u)*wave(3.f*u);
    case Interference:  return .50f*wave(2.f*u+phase)+.50f*wave(3.f*u-phase);
    case Backscatter:   return 1.f-dome(x);
    case Doppler:       return wave(u+1.55f*u*u+phase);
    case PhaseKey:      return .68f*step(u,4)+.32f*wave(4.f*u);
    case RelayMute:     return wave(std::max(0.f,r-.30f)/.70f);
    // Sluices and buoys. Raised weights, two mooring arcs, rising
    // water, a receding eddy and a reflected wave against a lock.
    case Bobline:       return wave(2.f*u+phase);
    case Sounding:      return std::sqrt(std::max(0.f,1.f-r))*(.41f+.59f*peak(7.4f*x));
    case Mooring:       return square(2.f*fold(u)-1.f);
    case Counterflow:   return u*u*u;
    case Spillway:      return dome(x);
    case Maelstrom:     return wave(2.4f*std::log(1.f+1.71f*u)-phase);
    case Siphon:        return 1.f-peak(6.f*(u-.29f));
    case Breakwater:    return .60f*step(u,3)+.4f*(1.f-fold(3.f*u));
    case ValveWake:     return 1.f-std::exp(-1.55f*u)*wave(2.5f*u+.25f);
    case FloodLock:     return u<.25f ? 0.f : u>.75f ? 1.f : .50f;
    // Wax, seals and stained glass. The window repeats pointed arches;
    // the answering stamp carries two copies of the same impression.
    case WaxDrip:       return (1.f-r)*(1.f-r)*(1.f-r);
    case Signet:        return .70f*dome((r-.56f)*3.1f)+.30f*dome(4.f*r);
    case WickFlame:     return std::sqrt(1.f-r)*(.78f+.22f*std::sin(3.f*pi*x));
    case Seal:          return fold(1.5f*u);
    case RoseWindow:    return lancet(3.f*u);
    case Palimpsest:    return std::max(lancet(u+.13f),.56f*lancet(u-.13f));
    case Quire:         return r<.47f ? .33f-.65f*r : .63f+.69f*(r-.47f);
    case Pendulum:      return wave(.67f*u-.18f+.25f*std::sin(2.f*pi*phase));
    case Oculus:        return dome(x)*(1.f-.85f*dome(3.f*x));
    case Rubric:        return .63f*(1.f-step(u,3))+.37f*fold(2.f*u+.25f);
    case Coda:          return .5f+.5f*std::cos(pi*x)*std::cos(3.f*pi*x);
    case CarbonCopy:    return lancet(2.f*u);
    // The observatory. Two sights, toothed dials, prism faces, a transit
    // across a limb, orbital extrema and finally a single breaking dawn.
    case SightWire:     return r;
    case ParallaxFix:   return std::max(peak(4.f*(x+.42f)),.80f*peak(5.f*(x-.53f)));
    case TransitClock:  return .66f*step(u,5)+.34f*wave(5.f*u);
    case SplitPrism:    return 1.f-fold(1.5f*u+.25f);
    case Catalogue:     return .58f*step(1.f-r,4)+.42f*fold(3.f*r);
    case Meridian:      return .5f+.5f*std::sin(pi*x);
    case Occultation:   return dome(x)*(1.f-dome(1.45f*(x+.22f)));
    case SolarWind:     return std::sqrt(u)*(.77f+.23f*wave(3.f*u+phase));
    case Libration:     return .5f+.5f*std::sin(1.32f*pi*x+.77f*std::cos(2.f*pi*(u+phase)));
    case Apsis: {
        const float c=std::cos(pi*u);
        return .83f*(1.f+c)/(1.f+.66f*c);
    }
    case Precession:    return .67f*wave(2.f*u-phase)+.33f*wave(4.f*u+.5f*phase);
    case Syzygy:        return square(wave(3.f*u+.25f));
    case Saros:         return .5f+.5f*std::cos(6.f*pi*u)*std::cos(pi*u);
    case FirstLight:    return .70f*lancet(u+.5f)+.30f*dome(3.f*x);
    // Binary stars supply their own two emitters and have no side bank.
    case None: case BinaryStar: return 0.f;
    }
    return 0.f;
}

} // namespace neon
