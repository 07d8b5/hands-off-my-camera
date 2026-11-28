#pragma once
#include "stick.hpp"
#include <numbers>
namespace unsnapped {
struct Orbit {
    double yaw = 0, pitch = 0; // degrees, independent of all game camera state
    void advance(Stick s, double speed, bool flipX, bool flipY) {
        yaw = std::remainder(yaw + (flipX ? -1 : 1)*s.x*speed, 360.0);
        pitch = std::clamp(pitch + (flipY ? -1 : 1)*s.y*speed, -85.0, 85.0);
    }
    // Collision may shorten a radius, never modify these angles.
};
struct Vec { double x,y,z; };
inline Vec direction(const Orbit& o) {
    constexpr double rad = std::numbers::pi/180;
    double y=o.yaw*rad, p=o.pitch*rad;
    return {std::sin(y)*std::cos(p), std::sin(p), std::cos(y)*std::cos(p)};
}
inline double collision_radius(double current, double hitProjection, double clearance) {
    return std::min(current, std::max(0.5, hitProjection-clearance));
}
}
