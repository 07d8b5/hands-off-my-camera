#pragma once
#include <cstdint>
#include <string>

namespace unsnapped {
struct AreaSample {
    std::string stage;
    int room = -1;
    const void* camera = nullptr;
    const void* player = nullptr;
    uint32_t frame = 0;
};

class AreaTransition {
    AreaSample previous;
    bool observed = false;
    bool awaiting = false;
public:
    bool observe(const AreaSample& current, bool resetOnChange) {
        const bool changed = !observed || current.stage != previous.stage ||
            current.room != previous.room || current.camera != previous.camera ||
            current.player != previous.player || current.frame < previous.frame;
        previous = current;
        observed = true;
        if (changed && resetOnChange) awaiting = true;
        return changed && resetOnChange;
    }
    // Remains pending across scripted frames until gameplay adopts the native view.
    bool pending() const { return awaiting; }
    void adopted() { awaiting = false; }
};
}
