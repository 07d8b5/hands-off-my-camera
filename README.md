# Hands Off My Camera

Independent right-stick camera control for Dusklight.

- Preserves camera orientation during movement and room transitions.
- Collisions shorten camera distance without changing the orbit angle.
- Configurable 8-direction snapping, deadzone, rotation speed, and distance.
- Separate toggles for native Z-targeting, L-centering, hawk aiming, and item aiming.
- Retains native cutscene cameras.

## Install

Requires **Dusklight v2.0.3 on Linux x86_64** and a controller.

1. Download `unsnapped_camera.dusk` from a release or build it below.
2. Close Dusklight and copy it into `~/.local/share/TwilitRealm/Dusklight/mods/`.
3. Enable **Hands Off My Camera** in Mods and **Free Camera** in game settings. Restart if prompted.

For custom installations, use the active `mods` folder. Bind First Person Camera to a separate button instead of C-up.

## Settings

| Setting | Effect | Default |
| --- | --- | --- |
| Radial deadzone | Ignore small stick movements; 0–50% | 5% |
| 8-direction snapping | 0% is smooth analog; 100% snaps to cardinal and diagonal directions | 0% |
| Rotation speed | Camera rotation at full stick deflection | 150°/s |
| Orbit distance | Camera distance, shortened by collisions | 350 |
| Z-targeting camera | Normal camera behavior while locked onto a target | On |
| L-button centering | Normal behind-Link centering without a target | On |
| Hawk aiming camera | Keep the camera aligned with hawk aiming | On |
| Allow aiming camera | Normal item aiming and first-person views | Off |

Hawk aiming has its own toggle, independent of Allow aiming camera. Turn Allow aiming camera on if item aiming is difficult. Native targeting and hawk views return to free orbit at their final angle.

Vanilla camera inversion is respected; rotation speed is controlled by this mod.

## Build

Requires Git, a C++20 compiler, CMake 3.26+, Ninja, and internet access. On Arch:

```sh
sudo pacman -S --needed base-devel git cmake ninja
bash build.sh
```

Output: `build/mods/unsnapped_camera.dusk`.

GitHub Actions also builds the package: open **Actions → Build Linux mod** and download the artifact from a successful run. Extract the ZIP to get the `.dusk` file.

Run standalone tests with `bash test.sh`.

## Status

Experimental. Build and standalone tests pass; in-game integration needs further testing. Tight spaces may clip. No mouse-camera support.

Created with AI assistance. See [CHANGELOG.md](CHANGELOG.md) for release notes.
