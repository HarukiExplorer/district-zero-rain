#pragma once

#include "BossBarrage.hpp"

namespace neon {

// The dashed rail and its moving head share one interval of the live bullet's path.
struct WarningStroke {
    float begin{}, end{};

    float timeAt(float progress) const {
        return std::lerp(begin,end,std::clamp(progress,0.f,1.f));
    }

    WarningStroke visible(const BarragePath& path,float width,float height,int segments) const {
        const auto inside=[&](float t) {
            const auto p=path.pointAt(t);
            return p.x>=6.f && p.x<=width-6.f && p.y>=6.f && p.y<=height-6.f;
        };
        const auto trim=[&](float outside,float toward) {
            if(inside(outside)) return outside;
            float previous=outside;
            for(int i=1;i<=segments;++i) {
                float sample=std::lerp(outside,toward,float(i)/segments);
                if(inside(sample)) {
                    for(int j=0;j<8;++j) {
                        const float mid=std::midpoint(previous,sample);
                        if(inside(mid)) sample=mid;
                        else previous=mid;
                    }
                    return sample;
                }
                previous=sample;
            }
            return toward;
        };
        return {trim(begin,end),trim(end,begin)};
    }
};

} // namespace neon
