#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
namespace unsnapped {
struct Stick { float x, y, magnitude; };
// Equal scale on both axes; no per-axis clamp, deadband, or angle rounding.
inline Stick radial(int16_t raw_x, int16_t raw_y, double deadzone) {
    const double x = raw_x / 32767.0, y = raw_y / 32767.0;
    const double r = std::hypot(x, y);
    deadzone = std::clamp(deadzone, 0.0, 0.95);
    if (r <= deadzone) return {};
    const double m = (std::min(r, 1.0) - deadzone) / (1.0 - deadzone);
    const double scale = m / r;
    return {float(x * scale), float(y * scale), float(m)};
}
// Blend the angle toward the nearest 45-degree direction without changing strength.
inline Stick snap_eight(Stick stick, double strength) {
    strength = std::clamp(strength, 0.0, 1.0);
    if (strength == 0.0 || stick.magnitude == 0.0f) return stick;
    constexpr double step = std::numbers::pi / 4.0;
    const double angle = std::atan2(double(stick.y), double(stick.x));
    const double target = std::round(angle / step) * step;
    const double snapped = angle + (target - angle) * strength;
    return {float(std::cos(snapped) * stick.magnitude),
            float(std::sin(snapped) * stick.magnitude), stick.magnitude};
}
}
