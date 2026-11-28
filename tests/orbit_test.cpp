#include "../src/orbit.hpp"
#include <cassert>
#include <iostream>
int main() {
    using namespace unsnapped;
    Orbit o{12,15};
    for(int i=0;i<10000;++i) { o.advance({},5,false,false); auto v=direction(o); assert(o.yaw==12 && o.pitch==15); assert(std::abs(v.x*v.x+v.y*v.y+v.z*v.z-1)<1e-12); }
    auto s=radial(30000,524,0.05);
    const auto old=o; o.advance(s,5,false,false);
    assert(std::abs(std::atan2(o.pitch-old.pitch,o.yaw-old.yaw)-std::atan2(s.y,s.x))<1e-7);
    assert(collision_radius(350,200,12)==188);
    assert(collision_radius(188,300,12)==188);
    assert(collision_radius(350,1,12)==0.5);
    unsigned count=0;
    for (int yaw=-180; yaw<180; yaw+=3) for (int pitch=-85; pitch<=85; pitch+=5) {
        Orbit orbit{double(yaw),double(pitch)};
        const auto d=direction(orbit);
        for (double hit : {1.0,12.0,30.0,100.0,200.0,350.0,500.0}) {
            const double r=collision_radius(350,hit,12);
            assert(r>=0.5 && r<=350);
            const Vec eye{d.x*r,d.y*r,d.z*r};
            assert(std::abs(std::remainder(std::atan2(eye.x,eye.z)*180/std::numbers::pi-yaw,360.0))<1e-10);
            assert(std::abs(std::atan2(eye.y,std::hypot(eye.x,eye.z))*180/std::numbers::pi-pitch)<1e-10);
            assert(orbit.yaw==yaw && orbit.pitch==pitch);
            ++count;
        }
    }
    o.advance({0,1,1},1000,false,false); assert(o.pitch==85);
    std::cout << "Orbit persistence, near-1-degree input, pitch limits and " << count << " collision-angle cases passed\n";
}
