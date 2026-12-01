#pragma once

#include "FlightCinematic.hpp"

namespace neon {
namespace oldQuarterRail {
inline constexpr float CentreX = -85.f;
inline constexpr float DeckWidth = 87.f;
inline constexpr float TileLength = 204.f;
inline constexpr float TileOriginZ = -1200.f;
inline constexpr float Radius = 170.f;
// Tangent to the two railheads painted into arena-crossing, in the original ground tile.
inline constexpr float TurnAngle = 1.17943f;
inline constexpr float CrossingSlope = -.41269f;
inline constexpr float CrossingIntercept = 23.8f;
inline const float EndX = CentreX - Radius*(1.f-std::cos(TurnAngle));
inline const float EndZ = CrossingIntercept + CrossingSlope*EndX;
inline const float StartZ = EndZ - Radius*std::sin(TurnAngle);
inline constexpr float Approach = MidbossTime-YardApproachSeconds;
inline constexpr float Cruise = FieldHeight*.115f/.94f;
inline float streetTravel(float t) {
    return Cruise*t + FieldHeight/.94f*.10f*(1.f-std::exp(-2.f*t));
}
inline const float StartCameraZ = yardCameraTravel(Approach)-streetTravel(Approach);

// Position in XZ for a distance measured along the track, with distance = z on the straight.
inline Vec2 point(float distance) {
    if (distance <= StartZ) return {CentreX,distance};
    const float arc = std::min(distance-StartZ,Radius*TurnAngle);
    const float angle = arc/Radius;
    const float after = distance-StartZ-arc;
    return {CentreX+Radius*(std::cos(angle)-1.f)-after*std::sin(angle),
            StartZ+Radius*std::sin(angle)+after*std::cos(angle)};
}
} // namespace oldQuarterRail

inline double oldQuarterRailCameraZ(const Game& game) {
    const float t = game.sectorTime;
    if (t < oldQuarterRail::Approach) return oldQuarterRail::StartCameraZ+oldQuarterRail::streetTravel(t);
    // Carry the street's velocity into the crossing, then ease to the radio camera's mark.
    const float u = std::clamp((t-oldQuarterRail::Approach)/YardApproachSeconds,0.f,1.f);
    return yardCameraTravel(t)+oldQuarterRail::Cruise*YardApproachSeconds*u*(1.f-u)*(1.f-u)+game.bossIntro.flightDistance();
}
} // namespace neon
