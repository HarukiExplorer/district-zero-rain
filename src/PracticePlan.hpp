#pragma once

#include "DistrictMidbosses.hpp"
#include <algorithm>

namespace neon {

enum class PracticeStart { Road, Midboss, Guardian };

struct PracticePlan {
    PracticeStart start{};
    int firstBar{1};

    bool operator==(const PracticePlan&) const = default;
    bool direct() const { return start!=PracticeStart::Road; }
    bool interceptor() const { return start==PracticeStart::Midboss; }
    const DistrictBoss& opponent(int sector) const {
        return interceptor()?midbossFor(sector):bossFor(sector);
    }
    int barCount(int sector) const { return direct()?opponent(sector).phases:1; }
    void select(PracticeStart point,int sector,int delta=0) {
        if(start!=point) firstBar=1;
        start=point;
        firstBar=std::clamp(firstBar+std::clamp(delta,-1,1),1,barCount(sector));
    }
    PracticeStart step(int direction) const {
        return static_cast<PracticeStart>(std::clamp(int(start)+std::clamp(direction,-1,1),0,2));
    }
};

} // namespace neon
