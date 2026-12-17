#include "Acoustics.hpp"
#include "../cmake/music-loop/EffectArchive.hpp"

#include <iostream>

namespace {
using namespace studio;

void check(bool ok, const char* detail) {
    if (!ok) throw std::runtime_error(detail);
}

double channel(const Sound& sound, int ear, int center, int width) {
    double total = 0.;
    for (int n = center-width; n < center+width; ++n) total += sound[n][ear] * sound[n][ear];
    return total;
}

void checkArchive() {
    using Tsukino::IO::detail::EffectBytes;
    std::uint8_t bank[]{12,0,0,0, 14,0,0,0, 17,0,0,0, 3,4, 5,6,7};
    const auto first = EffectBytes(bank,2,0), second = EffectBytes(bank,2,1);
    check(first.size()==2 && first.front()==3 && second.size()==3 && second.back()==7,
          "Cue boundaries do not match the sound index");
    check(EffectBytes(bank,2,2).empty() && EffectBytes(bank,1,0).empty() &&
          EffectBytes({bank,10},2,0).empty() && EffectBytes({bank,16},2,1).empty(),
          "Missing entry or truncated bank accepted");
    for (std::uint8_t invalid : {0,11,12,17,18,255}) {
        bank[4]=invalid;
        check(EffectBytes(bank,2,0).empty() || EffectBytes(bank,2,1).empty(), "Invalid clip range accepted");
    }
}

void checkMovement() {
    Sound left(samples(100) + 1); // include both endpoints and an exact centre sample
    for (int ms : {5,50,95}) left[samples(ms)] = {1.,1.};
    Sound right = left;
    travel(left, -.96, {0.,.96,.5,.45});
    travel(right, .96, {0.,-.96,.5,.45});
    for (std::size_t i=0; i<left.size(); ++i)
        check(left[i][0]==right[i][1] && left[i][1]==right[i][0],"Asymmetric pan");
    check(left[samples(5)][0] > .3 && left[samples(5)][1]==0.,"Far ear must trail the near ear");
    check(std::abs(left[samples(50)][0] - left[samples(50)][1]) < 1.e-10,"Centre image moved");
    check(left[samples(95)][1] > .3 && std::abs(left[samples(95)][0]) < 1.e-10,"Pass never reached the exit");
    check(channel(left,1,samples(5),48) > .00001,"Far ear was muted");
    check(channel(left,0,samples(5),48) < channel(left,0,samples(50),48),"Approach lost depth");
}

void checkResonance() {
    Sound sound(samples(400));
    sound[1][0] = 1.;
    resonate(sound, {200.,300,1.});
    check(std::abs(energy(sound)-1.) < .00001,"Resonance changed energy");
    check(channel(sound,1,samples(100),samples(100))==0.,"Resonance crossed channels");
    const auto first = channel(sound,0,samples(20),samples(10));
    const auto later = channel(sound,0,samples(120),samples(10));
    check(std::abs(later/first-.01) < .0001,"Unexpected ring decay");
    int crossings=0;
    for(int i=3; i<samples(100); ++i) if(sound[i][0] * sound[i-1][0] < 0.) ++crossings;
    check(crossings>=39 && crossings<=41,"Material frequency drifted");
}

void checkRooms() {
    Sound impulse(samples(20));
    impulse[0] = {1.,1.};
    auto dry=impulse;
    reflect(dry,{});
    check(dry==impulse,"Dry switch changed input");
    for(auto room:{Room::Canopy,Room::Alley,Room::Span,Room::Tower,Room::Sluice,Room::Nave,Room::Dome,Room::Open}) {
        auto out=impulse;
        const auto g=geometry(room);
        reflect(out,{room,-10.});
        check(out[0]==impulse[0], "The room altered the dry impact");
        for(int i=1; i<samples(g.firstMs); ++i)
            check(out[i]==Frame{}, "A reflection arrived before the first wall");
        out[0]={};
        check(std::abs(energy(out)/energy(impulse)-.1)<.00001,"Wrong send level");
        check(out[samples(g.firstMs)][0]>0.,"First wall reflection late");
        double mono=0.,side=0.;
        for (const auto& f : out) {
            mono+=std::pow(f[0]+f[1],2.);
            side+=std::pow(f[0]-f[1],2.);
        }
        check(mono > side*.55 && side > mono*.12,"Room is hollow in mono or too narrow");
        check(energy(Sound(out.end()-samples(10),out.end())) < energy(out)*.001,"Tail does not decay");
        Sound silence(samples(4));
        reflect(silence,{room,-7.});
        check(energy(silence)==0.,"Silent room generated a signal");
    }
}
} // namespace

int main() try {
    checkArchive();
    checkMovement();
    checkResonance();
    checkRooms();
    std::cout << "Passed moving source, material resonance and room checks\n";
    return 0;
} catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 1;
}
