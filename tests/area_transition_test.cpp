#include "../src/area_transition.hpp"
#include <cassert>
#include <iostream>

int main() {
    int camera1, camera2, player1, player2;
    unsnapped::AreaSample sample{"F_SP108", 0, &camera1, &player1, 0};
    unsnapped::AreaTransition area;
    assert(area.observe(sample, true) && area.pending());
    // Entry scripts can span many frames; observing the same area must not cancel
    // the pending adoption or repeatedly reset the orbit after adoption.
    for (int i = 1; i <= 60; ++i) {
        sample.frame = i;
        assert(!area.observe(sample, true) && area.pending());
    }
    area.adopted();
    ++sample.frame;
    assert(!area.observe(sample, true) && !area.pending());

    // Connected rooms, different stages with the same room number, and reloads.
    ++sample.room;
    assert(area.observe(sample, true) && area.pending());
    area.adopted();
    sample.stage = "F_SP109";
    assert(area.observe(sample, true) && area.pending());
    area.adopted();
    sample.frame = 0;
    assert(area.observe(sample, true) && area.pending());
    area.adopted();
    sample.camera = &camera2;
    assert(area.observe(sample, true) && area.pending());
    area.adopted();
    sample.player = &player2;
    assert(area.observe(sample, true) && area.pending());
    area.adopted();

    // Opting out preserves orbit through entry/reload and still tracks the area;
    // enabling the setting later must not cause a reset in the middle of a room.
    unsnapped::AreaTransition preserve;
    assert(!preserve.observe(sample, false) && !preserve.pending());
    sample.room = 3;
    sample.stage = "D_MN01";
    sample.frame = 0;
    assert(!preserve.observe(sample, false) && !preserve.pending());
    ++sample.frame;
    assert(!preserve.observe(sample, true) && !preserve.pending());
    ++sample.room;
    assert(preserve.observe(sample, true) && preserve.pending());
    std::cout << "Area entry, room changes, reloads, pending adoption and preservation toggle passed\n";
}
