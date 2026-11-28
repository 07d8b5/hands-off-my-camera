#include "../src/camera_effects.hpp"
#include <cassert>
#include <iostream>

int main() {
    using unsnapped::native_centering;
    for (bool targeting : {false, true}) {
        for (bool centering : {false, true}) {
            // Each toggle operates independently, including hold/toggle targeting.
            assert(native_centering(2, true, true, targeting, centering) == targeting);
            assert(native_centering(1, true, false, targeting, centering) == centering);
            for (int mode = 0; mode <= 11; ++mode) {
                // Hawk aiming is independent of both toggles and attention state.
                for (bool attention : {false, true}) {
                    for (bool locked : {false, true}) {
                        assert(native_centering(mode, attention, locked, targeting, centering, true, true));
                        assert(!native_centering(mode, attention, locked, targeting, centering, true, false));
                        assert(native_centering(mode, attention, locked, targeting, centering, false, true) ==
                               native_centering(mode, attention, locked, targeting, centering, false, false));
                    }
                }
                assert(!native_centering(mode, false, false, targeting, centering));
                assert(!native_centering(mode, false, true, targeting, centering));
                if (mode != 1 && mode != 2) {
                    assert(!native_centering(mode, true, false, targeting, centering));
                    assert(!native_centering(mode, true, true, targeting, centering));
                }
            }
            // Scripted or thrown-item mode 2 must not borrow the targetless L toggle.
            assert(!native_centering(2, true, false, targeting, centering));
            assert(!native_centering(1, true, true, targeting, centering));
        }
    }
    std::cout << "Independent targeting, L-centering and hawk camera toggles passed\n";
}
