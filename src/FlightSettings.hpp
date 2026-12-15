#pragma once

#include "FlightControls.hpp"
#include "Language.hpp"

#include <algorithm>
#include <array>
#include <optional>

namespace neon {

enum class Setting { Music, Effects, AutoShot, Core, Shade, Glow, Shake, Rumble, Reentry, Count };
inline constexpr int SettingCount = static_cast<int>(Setting::Count);

struct FlightSettings {
    static constexpr std::array<int, SettingCount> Limits{10, 10, 1, 1, 3, 2, 2, 2, 2};
    std::array<int, SettingCount> values{10, 10, 0, 0, 0, 2, 2, 2, 1};

    FlightControls controls{};
    Language language{Language::Japanese};
    bool operator==(const FlightSettings&) const = default;
    int get(Setting row) const { return values[static_cast<int>(row)]; }
    void set(Setting row, int value) {
        const int i = static_cast<int>(row);
        values[i] = std::clamp(value, 0, Limits[i]);
    }
    int music() const { return get(Setting::Music); }
    int effects() const { return get(Setting::Effects); }
    bool firing(bool held) const { return held != bool(get(Setting::AutoShot)); }
    bool alwaysShowCore() const { return get(Setting::Core) != 0; }
    float shade() const { return get(Setting::Shade) * .16f; }
    float glow() const { return std::array{.22f, .52f, 1.f}[get(Setting::Glow)]; }
    float shake() const { return std::array{0.f, .35f, 1.f}[get(Setting::Shake)]; }
    float rumble() const { return std::array{0.f, .40f, 1.f}[get(Setting::Rumble)]; }
    float reentryDuration() const { return get(Setting::Reentry)*1.2f; }
};

struct SettingsMenu {
    bool open{};
    Setting row{Setting::Music};
    BindingMenu bindings{};

    bool step(FlightSettings& values,int vertical,int horizontal,std::optional<Setting> clicked,
              std::optional<int> notch=std::nullopt) {
        const auto previous = row;
        const bool direct=clicked && *clicked>=Setting::Music && *clicked<Setting::Count;
        if (direct) row=*clicked;
        else row = static_cast<Setting>(std::clamp(static_cast<int>(row) + std::clamp(vertical,-1,1), 0, SettingCount - 1));
        const int value = values.get(row);
        values.set(row,direct && notch ? *notch : value+std::clamp(horizontal,-1,1));
        return previous != row || values.get(row) != value;
    }
};

} // namespace neon
