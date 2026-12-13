#pragma once

#include "FlightTraining.hpp"
#include "PracticePlan.hpp"

#include <algorithm>
#include <array>

namespace neon {

// The firing range is an excursion from the pilot deck. Keep the selected
// route separate from the disposable targets, bullets and power level.
struct TestFlight {
    struct Selection {
        TitleAction title;
        Lesson lesson;
        bool practice, extra;
        int district;
        PracticePlan plan;
        bool express{};
    } selection{};

    static constexpr float Charge = 2.2f;
    static constexpr float Beat = .25f;
    static constexpr float Speed = 280.f;
    static constexpr float Radius = 4.f;
    static constexpr float Spacing = 16.f;
    static constexpr float Reload = 3.f;
    static constexpr int Pairs = 3;
    static constexpr std::array<int,4> Route{1,2,1,0};
    static constexpr float column(float width,int index) {return (index+1)*width*.25f;}

    std::array<float,3> rebuild{};
    int lane{}, released{}, destroyed{}, volleys{}, bombs{};
    float age{}, reload{}, salute{};
    float centre(float width) const { return column(width,Route[lane]); }
    float outlet(float width,int side) const { return centre(width)+side*Spacing; }
    float due(int beat) const { return Charge+Beat*beat; }
    float charge() const { return std::clamp(age/Charge,0.f,1.f); }
    float cycle(float height) const { return due(Pairs-1)+(height+64.f)/Speed; }
    float fade(float height) const {
        return std::clamp(1.f-(cycle(height)-age)*Speed/64.f,0.f,1.f);
    }
    bool ready() const { return destroyed>0 && volleys>0 && bombs>0; }
};

} // namespace neon
