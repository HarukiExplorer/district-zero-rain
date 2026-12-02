// Each score supplies the same geometry to the warning, live shots and practice playback.
#include "RailWingEncore.inl"
#include "SpireTideEncore.inl"
#include "CathedralEncore.inl"

namespace neon {
struct EncoreScore {
    int (*beats)(const SignaturePlan&);
    float (*delay)(const SignaturePlan&,int);
    Vec2 (*mark)(const SignaturePlan&,int);
    Vec2 (*anchor)(const SignaturePlan&,int);
    int (*count)(const SignaturePlan&,int);
    BarragePath (*path)(const SignaturePlan&,int,int);
};

inline const EncoreScore& encoreScore(BossSignature kind) {
    using enum BossSignature;
    static constexpr EncoreScore railWing{railWingEncore::beats,railWingEncore::delay,railWingEncore::mark,
        railWingEncore::anchor,railWingEncore::count,railWingEncore::path};
    static constexpr EncoreScore spireTide{spireTideEncore::beats,spireTideEncore::delay,spireTideEncore::mark,
        spireTideEncore::anchor,spireTideEncore::count,spireTideEncore::path};
    static constexpr EncoreScore cathedral{cathedralEncore::beats,cathedralEncore::delay,cathedralEncore::mark,
        cathedralEncore::anchor,cathedralEncore::count,cathedralEncore::path};
    if(kind==BlockToken || kind==WakeShadow) return railWing;
    if(kind==RelayMute || kind==FloodLock) return spireTide;
    return cathedral;
}
} // namespace neon
