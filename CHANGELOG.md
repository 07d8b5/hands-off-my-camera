# Changelog

## 0.3.2

- Default to the game's entry camera angle after room/stage transitions and camera reloads, instead of restoring the previous area's orbit angle.
- Add `Reset on area change`, enabled by default. Disable it to preserve the previous angle.
- Keep entry resets pending through scripted transitions, then resume manual orbit from the native gameplay view.
- Add adjustable vertical FOV (30–110°, default 60°), kept constant during gameplay, aiming and cutscenes, overriding scripted zoom.

## 0.3.1

- Enable normal item aiming and first-person camera views by default (`Allow aiming camera = 1`). Existing saved values are preserved.

## 0.3.0

- Add GitHub Actions build targets for Windows x64/ARM64, macOS Intel/Apple Silicon, Linux x64/ARM64, and Android ARM64.
- Combine platform binaries into one `.dusk`, verifying native ABI and service metadata with symgen.
- Replace POSIX-only symbol loading with Dusklight's portable symbol service.
- Read the assigned controller through its SDL instance, without Aurora's private controller layout or Abseil header dependency.
- Fetch SDK and SDL headers through CMake on every host platform.

Linux builds and standalone tests pass locally. Other targets need successful GitHub Actions builds and gameplay testing. iOS native mods require app bundling/signing and cannot be installed through Online mods.

## 0.2.5

Initial release of **Hands Off My Camera**.

- Independent analog yaw/pitch orbit with a radial deadzone.
- Configurable 8-direction snapping from 0–100%, default 0%.
- Separate toggles for normal Z-targeting camera, L-button centering and hawk aiming; all default on.
- Optional native item/first-person aiming camera, default off.
- Configurable orbit distance and rotation speed.
- Collision shortens camera distance without steering the free-orbit angle.
- Native cinematic and debug flycam behavior retained.

Targets Dusklight v2.0.3 on Linux x86_64. Build and standalone tests pass; gameplay integration still needs verification.
