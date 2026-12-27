# Levi Probe Mod

A minimal native mod for [LeviLauncher / LeviLaunchroid](https://github.com/LiteLDev/LeviLaunchroid) on Android (arm64-v8a).

It does not hook or patch anything. On `load` it logs the mod identity and paths, and on `enable` it reads `/proc/self/maps` and logs the mapped range of `libminecraftpe.so`. Use it to confirm that a Levi build loads native mods for your Minecraft version, and as a starting point for your own mod.

## Install

1. Download `probe-mod-<version>.levipack` from the Releases page.
2. Import it in Levi's mod manager (a `.levipack` is a zip with `manifest.json` and `libprobe_mod.so` at its root).
3. Start Minecraft through Levi and check the preloader log for lines starting with `load:` and `enable:`.

## Build

Releases are built by GitHub Actions (`.github/workflows/release.yml`). Push a tag such as `v0.1.0` to build and publish a release. Running the workflow by hand builds the `.levipack` as a downloadable artifact only.

Local build with the Android NDK:

```bash
git clone https://github.com/LiteLDev/preloader-android
cmake -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-28 \
  -DCMAKE_BUILD_TYPE=Release -DPRELOADER_ANDROID_ROOT=$PWD/preloader-android
cmake --build build --target probe_mod
```

The workflow pins `preloader-android` to a fixed commit. Update `PRELOADER_REF` when you want a newer API.

## Status

Not yet verified on a device. The maps parser is covered by a host test only.

## License and credits

Apache License 2.0, see `LICENSE`. The build setup is adapted from `examples/full-cpp-mod` in LeviLaunchroid (Apache-2.0). The mod links against `preloader-android` at build time and does not bundle it.
