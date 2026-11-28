#pragma once
namespace unsnapped {
// Mode 1 is targetless attention; mode 2 frames a target. Require actual attention
// state as these modes are also used by forced cameras and thrown items.
inline bool native_centering(int mode, bool attentionActive, bool targetLocked,
                             bool targetingEnabled, bool centeringEnabled,
                             bool hawkAiming = false, bool hawkEnabled = true) {
    // Hawk aiming has its own setting, independent of targeting and generic aiming.
    if (hawkAiming) return hawkEnabled;
    if (!attentionActive) return false;
    if (mode == 2 && targetLocked) return targetingEnabled;
    if (mode == 1 && !targetLocked) return centeringEnabled;
    return false;
}
}
