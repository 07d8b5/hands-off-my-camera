#include "../src/stick.hpp"
#include <cassert>
#include <iostream>
#include <numbers>
int main() {
    constexpr double pi = std::numbers::pi;
    double max_error = 0;
    unsigned count = 0;
    for (double dz : {0.0, 0.05, 0.2, 0.5}) {
        assert(unsnapped::radial(0,0,dz).magnitude == 0);
        for (double r : {0.1, 0.3, 0.6, 0.95, 1.0, 1.2}) {
            for (int k=0;k<3600;k++) {
                const double theta = k*pi/1800;
                const auto axis = [](double x) { return int16_t(std::clamp(std::lround(x*32767),-32768L,32767L)); };
                auto x = axis(r*std::cos(theta)), y = axis(r*std::sin(theta));
                auto s = unsnapped::radial(x,y,dz);
                double raw_r = std::hypot(double(x),double(y))/32767;
                if (raw_r <= dz) { assert(s.magnitude==0); continue; }
                double angle = std::atan2(double(y),double(x));
                double actual = std::atan2(double(s.y),double(s.x));
                double err = std::abs(std::remainder(actual-angle,2*pi))*180/pi;
                max_error = std::max(max_error,err);
                assert(err < 0.00001);
                assert(std::abs(std::hypot(s.x,s.y)-s.magnitude)<1e-6);
                assert(s.magnitude <= 1);
                const auto unchanged = unsnapped::snap_eight(s, 0);
                assert(unchanged.x == s.x && unchanged.y == s.y && unchanged.magnitude == s.magnitude);
                const double inputAngle = std::atan2(double(s.y), double(s.x));
                const double nearest = std::round(inputAngle / (pi/4)) * (pi/4);
                for (double strength : {0.25, 0.5, 0.75, 1.0}) {
                    const auto snapped = unsnapped::snap_eight(s, strength);
                    const double expected = inputAngle + (nearest-inputAngle)*strength;
                    const double outputAngle = std::atan2(double(snapped.y), double(snapped.x));
                    assert(std::abs(std::remainder(outputAngle-expected, 2*pi)) < 1e-6);
                    assert(snapped.magnitude == s.magnitude);
                    assert(std::abs(std::hypot(snapped.x, snapped.y)-s.magnitude) < 1e-6);
                }
                ++count;
            }
        }
    }
    auto one = unsnapped::radial(30000,524,0.05);
    for (double strength : {-1.0, 0.0, 0.5, 1.0, 2.0}) {
        auto idle = unsnapped::snap_eight({}, strength);
        assert(idle.x == 0 && idle.y == 0 && idle.magnitude == 0);
    }
    assert(unsnapped::snap_eight(one, -1).x == one.x);
    assert(unsnapped::snap_eight(one, 2).x == unsnapped::snap_eight(one, 1).x);
    assert(one.x > 0 && one.y > 0);
    std::cout << count << " nonzero vectors tested; maximum angular error relative to raw SDL input: " << max_error << " degrees\n";
}
