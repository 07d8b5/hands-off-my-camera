# Hands Off My Camera

Independent right-stick camera control for Dusklight.

- Preserves camera orientation during movement; adopts the game's entry angle when entering a new area.
- Collisions shorten camera distance without changing the orbit angle.
- Configurable 8-direction snapping, deadzone, rotation speed, and distance.
- Configurable FOV that stays fixed during gameplay, aiming and cutscenes.
- Separate toggles for native Z-targeting, L-centering, hawk aiming, and item aiming.
- Retains native cutscene cameras.

## Install

Requires **Dusklight v2.0.3** and a controller.

1. Download `hands-off-my-camera.dusk` from a release or the combined GitHub Actions artifact.
2. Close Dusklight and copy the `.dusk` into your installation's `mods` folder.
3. Enable **Hands Off My Camera** in Mods and **Free Camera** in game settings. Restart if prompted.

For custom installations, use the active `mods` folder. Bind First Person Camera to a separate button instead of C-up.

Build targets: Windows x64/ARM64, macOS Intel/Apple Silicon, Linux x64/ARM64, and Android ARM64. GitHub Actions merges these into one `.dusk`. Other-platform builds must pass CI before release; only Linux x64 builds have been verified locally.

iOS cannot install native mods through Online mods; they must be bundled and signed with the app.

## Settings

| Setting | Effect | Default |
| --- | --- | --- |
| Radial deadzone | Ignore small stick movements; 0–50% | 5% |
| 8-direction snapping | 0% is smooth analog; 100% snaps to cardinal and diagonal directions | 0% |
| Rotation speed | Camera rotation at full stick deflection | 150°/s |
| Orbit distance | Camera distance, shortened by collisions | 350 |
| Reset on area change | Use the native entry angle after transitions; disable to preserve the previous angle | On |
| Vertical FOV | Vertical field of view, 30–110°; unchanged during aiming and cutscenes | 60° |
| Z-targeting camera | Normal camera behavior while locked onto a target | On |
| L-button centering | Normal behind-Link centering without a target | On |
| Hawk aiming camera | Keep the camera aligned with hawk aiming | On |
| Allow aiming camera | Normal item aiming and first-person views | On |

Hawk aiming has its own toggle, independent of Allow aiming camera. Existing saved settings are preserved; set Allow aiming camera to 1 if it was previously disabled. Native targeting and hawk views return to free orbit at their final angle.

Vanilla camera inversion is respected; rotation speed is controlled by this mod.

The FOV setting also overrides scripted zoom.

## Build

Requires Git, a C++20 compiler (MSVC on Windows), CMake 3.26+, Ninja, and internet access. Run from a compiler-enabled terminal:

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --parallel --target unsnapped_camera_package
```

Output: `build/mods/unsnapped_camera.dusk` for the current platform. CMake fetches the pinned SDK and SDL headers. Windows, macOS and Android builds also download the SDK's game link stub.

For all platforms, push to GitHub and open **Actions → Build**. Download the **hands-off-my-camera** artifact after every job succeeds, then extract `hands-off-my-camera.dusk`. Use that combined package for releases and the Dusklight catalog.

Run camera tests with `bash test.sh` and package tests with `python3 -m unittest discover -s tests -p '*_test.py'`.

## Status

Experimental. Build and standalone tests pass; in-game integration needs further testing. Tight spaces may clip. No mouse-camera support.

Created with AI assistance. See [CHANGELOG.md](CHANGELOG.md) for release notes.
