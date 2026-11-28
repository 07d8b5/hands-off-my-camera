# Hands Off My Camera 0.2.5 — Linux

Previously named **Unsnapped Camera**; the mod ID and package filename are unchanged so existing settings are preserved.

Experimental native mod targeting **Dusklight v2.0.3, Linux x86_64**. No game ISO changes or full game recompilation. Install only one package with the ID `org.unsnapped.camera`; it replaces older versions.

## Behavior

- Reads the primary SDL controller's right stick directly at 16-bit resolution. Radial deadzone 0–50%, default 5%; both axes receive identical radial scaling. Optional **8-direction snapping** ranges from 0–100% (default 0%): 0% preserves the analog angle exactly, intermediate values pull it toward the nearest cardinal or diagonal, and 100% fully snaps to one of eight directions. Stick magnitude is preserved. This applies only to independent orbit, not native aiming or targeting views.
- Owns a persistent yaw/pitch orbit around Link's attention point. No automatic follow-heading, idle recentering, scripted room-camera steering, collision tilt, camera shake or automatic FOV changes in ordinary free-orbit gameplay. Orientation persists through room transitions and gameplay camera mode changes while the mod is active.
- **Z-targeting camera** and **L-button centering** are independent on/off toggles in the mod settings, both ON by default. Z-targeting camera restores the normal game's camera while locked onto a target. L-button centering restores normal behind-Link centering while targeting without a target, using the game's configured targeting input. These effects use the native camera framing, collision and zoom while active; manual right-stick orbit resumes on release at the resulting yaw/pitch, with the configured orbit distance and free-orbit FOV. Disable both toggles for the original strict independent orbit. Targeting gameplay itself remains enabled regardless of these camera settings.
- Wall, floor and ceiling collisions reduce the eye-to-pivot distance only. The game’s wall-margin function is used only to detect insufficient clearance; its lateral/vertical displacement is discarded. When space opens the original distance is restored without angle changes. Pitch limits are ±85° to avoid the vertical singularity. The 0.5-unit minimum radius prevents a degenerate eye/target; extremely confined spaces may still clip, especially at the near plane. Geometry flagged as non-solid is not treated as a wall.
- The camera follows Link, not a world-fixed position. Explicit scripted events/cutscenes, debug flycam and frames outside the normal Run camera path retain the game's behavior. Stored orbit returns after the event. This is intentional to avoid breaking cinematics and scripted progression. An optional `Allow aiming camera` setting restores item/first-person aim views if needed; default OFF for strict third-person control. This can otherwise make some aiming puzzles difficult or impossible.
- The mod uses a separate unified rotation speed (default 150 degrees/second at the normal 30 Hz simulation rate) and orbit distance (default 350 game units). Vanilla X/Y sensitivity values do not apply; vanilla inversion is respected. No mouse-camera support. Controller firmware/OS-level snapping cannot be undone.

**Hawk aiming camera** is a separate on/off toggle, ON by default. It restores the native hawk aiming view so the camera stays aligned with targeting. OFF keeps independent orbit during hawk aiming. This setting takes precedence over `Allow aiming camera` for the hawk only, and does not affect other camera modes. Free orbit resumes from the native view's final yaw/pitch when aiming ends.

## Local build on Arch Linux

Install tools (no full Dusklight build needed):

```sh
sudo pacman -S --needed base-devel git cmake ninja
```

Clone this repository and open a terminal in its root directory, then run:

```sh
bash build.sh
```

The script first compiles and runs the independent mathematics tests, then fetches the pinned Dusklight SDK source, Aurora submodule and SDL headers, and builds the native mod package. It requires internet access to GitHub. Output: `build/mods/unsnapped_camera.dusk`. You can also override `CXX` (e.g. `CXX=clang++ bash build.sh`, with clang installed) or run the CMake steps manually:

```sh
bash fetch-deps.sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build --parallel --target unsnapped_camera_package
```

## Install

Close Dusklight. From the extracted project directory, for the default native Linux data folder:

```sh
mkdir -p ~/.local/share/TwilitRealm/Dusklight/mods
cp build/mods/unsnapped_camera.dusk ~/.local/share/TwilitRealm/Dusklight/mods/
```

If you use a custom data folder or a sandboxed installation, use that installation's active `mods` directory instead. Remove older Unsnapped Camera `.dusk` files before installing this one. Do not unpack the `.dusk` file. Launch Dusklight, enable Hands Off My Camera in Mods, enable Free Camera in the game settings, and restart if requested. Bind First Person Camera to a separate button instead of C-up. Adjust the mod's radial deadzone, rotation speed and orbit distance in its Mods settings panel. Set `Allow aiming camera` to 0 for the strict camera behavior.

To uninstall, disable the mod and delete the `.dusk` file after exiting Dusklight.

## GitHub Actions alternative

The included workflow builds and tests on pushes, pull requests and manual runs. Open Actions → Build Linux mod and download the `hands-off-my-camera-linux-x86_64` artifact after a successful run. Extract the artifact ZIP to get `unsnapped_camera.dusk`. Install the `.dusk` as above. The workflow does not compile the game itself.

## Tests

Run `bash test.sh` to compile and execute all three standalone C++ test suites without downloading the SDK. Tests cover radial stick input, 0–100% snapping and magnitude preservation, orbit persistence, pitch limits, collision-distance geometry, and the independent camera-effect toggles.

## Publishing a release

After a successful GitHub Actions build, download and extract its artifact, then attach `unsnapped_camera.dusk` to a GitHub Release tagged `v0.2.5`. Include the supported platform (Linux x86_64), required Dusklight version (v2.0.3), and the release notes from [CHANGELOG.md](CHANGELOG.md). The `.dusk` file is the installable package; the source ZIP alone is not.

For in-game Online mods discovery, sign in at [Twilit Realm](https://twilitrealm.dev/account/sign-in/) and submit the `.dusk` through its publishing interface. This is separate from creating a GitHub Release. Identify AI-assisted content according to its [community guidelines](https://twilitrealm.dev/community-guidelines/).

## Development

Source layout: `src/` contains the mod and camera mathematics, `tests/` contains standalone tests, and `.github/workflows/build.yml` builds the Linux package. Dependencies are fetched into `deps/`; build output goes into `build/`. Neither directory is tracked. Preserve the mod ID to keep existing settings when changing the displayed name.

Parts of the source and documentation were generated or modified with AI assistance.

## Test status and limitations

The standalone C++ tests were compiled and run locally: 75,600 nonzero stick vectors and 29,400 angle-preserving collision-distance cases, plus idle orbit persistence and pitch-limit assertions. The Linux x86_64 native package was built successfully against the Dusklight v2.0.3 SDK and its pinned Aurora source, using system SDL3 headers and fmt. All three standalone test suites passed, including independent targeting, L-centering and hawk camera toggle checks. In-game integration has not been verified by the build environment; runtime hooks, symbols, collision coverage and unusual camera modes still need gameplay testing. Test with a backed-up save. The game’s native camera continues to run before the final view override so its nonvisual gameplay state is preserved as far as possible; some camera-related side effects (e.g. character hiding, aim logic, or event camera paths) may still remain.

Source references: https://github.com/TwilitRealm/dusklight/tree/v2.0.3 ; https://github.com/TwilitRealm/dusklight/blob/v2.0.3/src/d/d_camera.cpp ; https://github.com/TwilitRealm/dusklight/blob/v2.0.3/docs/modding.md .
