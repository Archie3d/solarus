# Solarus on Ubuntu Touch

This Clickable project packages **Signal Room**, a small Solarus quest with
touch controls, a sound effect, and a persistent score. The Click launches
`solarus-run` directly from the Lomiri app grid.

## Build and install

From the Solarus repository root, run the following with Clickable 8.9 or
later, Docker, and an ARM64 Ubuntu Touch 24.04-1.x device connected over ADB.

```sh
clickable build --config tools/ubuntu-touch/clickable.yaml --arch arm64
clickable install --config tools/ubuntu-touch/clickable.yaml --arch arm64
clickable launch --config tools/ubuntu-touch/clickable.yaml --arch arm64
```

Clickable writes the package under `build/aarch64-linux-gnu/app/`. If
the app exits at launch, use `clickable log` with the same config and
architecture arguments.

## Verify on the phone

Open **Signal Room** in the app grid and check that the Lomiri status bar
hides. The demo renders at 1920×1080 with antialiased text and keeps its
16:9 aspect ratio. Hold the right arrow until the blue square reaches the
gold beacon, then tap **Signal**. You should hear a short tone and see the
saved count increase. Tap **Quit**, reopen the app, and check that the count
is still there.

## Bundle another quest

Use the package here as a starting point. Change the app name, package ID,
version, description, maintainer, and icon. Point the `QUEST_DIR` CMake
option at the directory containing your quest's `data/` directory, and
remove the Signal Room font and sound installation rules. Use a name you
control for the package ID, which also determines the app's save location
under `~/.local/share/`.

The launcher selects Wayland and the package builds Solarus with OpenGL ES.
It ships the ARM64 libraries missing from the target image and uses the
system's SDL2 and OpenAL. When changing the target framework or dependency
versions, verify the installed package on the intended device.
