# 3D screensavers

Seven animated underwater scenes for Linux and Windows, drawn with OpenGL. Each comes in a day and a night version.

Download the Linux or Windows zip from the [latest release](../../releases/latest) and unpack it, or [build from source](#source-and-diagnostics).

On Linux, open any of the following executables directly from your file manager. Each contains its own artwork and runs independently on Linux x86-64 with X11, OpenGL 3.3 and the system PNG library. Run this way, nothing is installed and your screen locking and power settings are unchanged. To use the fish scenes as your screensaver on Linux Mint or Windows, see [Installing as a screensaver](#installing-as-a-screensaver).

| Scene | Day | Night |
| --- | --- | --- |
| Planted freshwater aquarium with driftwood, two air stones and six fish species | `FishTank` | `FishTank-Night` |
| Overhead garden pond with koi, lily pads, blossoms and ripples | `KoiPond` | `KoiPond-Night` |
| Tropical coral reef with a visiting submarine | `Reef3D` | `Reef3D-Night` |
| Open ocean: a sardine bait ball under attack from tuna and sailfish | `OpenOcean` | `OpenOcean-Night` |
| Californian kelp forest with garibaldi, sheephead, kelp bass, señoritas, a giant sea bass, blacksmith and jacks | `KelpForest` | `KelpForest-Night` |
| Deep sea: anglerfish, viperfish, hatchetfish, lanternfish and glowing jellies. Day is the twilight zone; night is the midnight zone, lit only by the animals | `DeepSea` | `DeepSea-Night` |
| Trout stream: rainbow and brown trout and grayling holding in the current, minnows, weed and drifting leaves | `TroutStream` | `TroutStream-Night` |

Each scene spans the primary monitor and its nearest neighbour as one continuous view. With only one monitor connected, the scene uses that display. The program exits when the screen goes to sleep or the display layout changes.

## Installing as a screensaver

The seven scenes can also be your screensaver: Fish Tank, Koi Pond, Reef 3D, Open Ocean, Kelp Forest, Deep Sea and Trout Stream. Installed scenes follow the clock, with day from 6 am and night from 7 pm.

### Linux Mint

Run `Linux/install.sh`. It installs for your user only, needs no password and changes no system settings. `Linux/uninstall.sh` removes it again. After rebuilding the scenes, run the installer again to copy the new versions.

- **Cinnamon:** Cinnamon's screensaver can't play animations. Instead, a small helper draws a fish scene inside Cinnamon's screensaver window whenever it starts. Cinnamon stays in charge, so set the delay and locking in **System Settings › Screensaver** as before. The first key press or mouse movement closes the fish and shows Cinnamon's screen underneath. If the screen is locked and you walk away, the fish return after 30 seconds, once Cinnamon's unlock screen has gone. Open **Fish Screensaver** from the menu to choose a scene, or a different one each time, as well as the lighting and frame rate. With the lighting following the clock, **At night** either keeps the same scene in its night lighting or changes to another scene from 7 pm to 6 am. **Brightness** sets the monitors to a percentage while the fish show, and puts back each monitor's earlier brightness when they close. It needs `ddcutil` and monitors with DDC/CI turned on. To try it straight away, run `cinnamon-screensaver-command --activate`.
- **MATE and Xfce:** the scenes are listed in Screensaver Preferences.
- **xscreensaver:** the installer adds the scenes to the top of the list in `~/.xscreensaver` and keeps the old file as `~/.xscreensaver.before-fish`. If you have never opened xscreensaver-settings, open and close it once, then run the installer again.

Under Cinnamon a scene spans two monitors, as when started directly. MATE, Xfce and xscreensaver run a separate copy on each monitor.

Other screensaver programs can use the executables directly. `--root` draws in the window named by `XSCREENSAVER_WINDOW`, the xscreensaver convention. `--window-id ID` draws in any window, and `--inside TITLE` in the window with that title. `--close-on-input` closes the scene at any key press or mouse movement, even when a screen locker holds the input.

### Windows

The `Windows` folder in the Windows zip holds a `.scr` screensaver for each scene. They need 64-bit Windows and a graphics driver with OpenGL 3.3, which NVIDIA, AMD and Intel graphics from roughly the last ten years provide.

- Copy the folder to the Windows PC and double-click `Install.cmd`. Windows asks for permission, since screensavers live in the System32 folder. The script copies all seven there and opens Screen Saver Settings, where you pick one. `Uninstall.cmd` removes them.
- Without administrator access, right-click one `.scr` file and choose **Install** instead.
- **Settings…** chooses the lighting (follow the clock, always day or always night) and the frame rate. The choice is kept for each scene.
- As on Linux, the scene spans the primary monitor and its nearest neighbour, and any other monitors go black. Drawing stops while the monitors are off.

These were tested under Wine on Linux, but not yet on a Windows PC. Windows may warn that they come from an unknown publisher, because they aren't signed.

Rebuild them with `make -C source -j4 windows`. This needs the MinGW-w64 cross-compiler (`sudo apt install g++-mingw-w64-x86-64`). The Windows front end is [source/win32/saver.cpp](source/win32/saver.cpp); the scenes are the same as on Linux.

## Procedural scenes

Open Ocean, Kelp Forest, Deep Sea and Trout Stream contain no artwork. Every fish, plant, stone and jelly is 3D geometry generated at startup, and the camera drifts slowly so near and far objects move against each other. Each fish is built from a side profile with separate fins and eyes, and its body bends with a travelling swimming wave. Its markings are painted procedurally.

- Light: sunlight through the moving surface makes caustics on the bed and shafts in the water, with shadows from the kelp, rocks and fish. Looking up shows Snell's window. In Trout Stream, the underside of the surface also mirrors the stream bed.
- Behaviour: the sardines mill and scatter when a hunter strikes. In Trout Stream the fish swim against the current to hold station, and the trout dart up to take drifting food. At night in Open Ocean and Kelp Forest, the larger fish leave trails of glowing plankton.
- Deep Sea: lures, jellies and photophores light their surroundings and glow through the water. Marine snow drifts past, out of focus near the lens.
- On an RTX 4070 at 5120 × 1440 they take about 5 to 9 ms of GPU time per frame.

## Controls

- Press **N** to fade between daylight and moonlight.
- Press **S** in Fish Tank or Reef 3D to call the submarine when it is away. Fish Tank starts its first pass three minutes after launch. In Reef 3D the submarine appears after about 14 seconds. Subsequent passes start three minutes apart and alternate direction. Calling the submarine early restarts the schedule. Koi Pond and the four procedural scenes stay natural, with no submarine.
- Press **Esc**, click or move the mouse to exit. Other unused keys also exit.

## Power use

The default cap is 30 frames per second. To lower the cap, open a terminal in this folder and run `./FishTank --fps 20` or `./KoiPond-Night --fps 20`. All the executables accept `--fps` from 10 to 60, as well as `--night` and `--day`. They also accept `--clock`, which follows the time of day.

## Source and diagnostics

`make -C source -j4` builds every Linux scene into the top folder. `make -C source -j2 tank pond` builds just Fish Tank and Koi Pond. Building requires a C++17 compiler and X11, Xrandr, Xext, OpenGL and libpng development libraries.

Rebuild the four procedural scenes with `make -C source -j4 scenes`. Each scene is a single header in [source/scenes](source/scenes/). They share an engine, a fish builder and the water shading. The diagnostic builds are `build/testocean`, `build/testkelp`, `build/testabyss` and `build/teststream`. Besides `--benchmark`, these accept `--capture SECONDS FILE.png`, which renders one frame at that time to a PNG.

Run `make -C source -j2 build/testtank build/testpond` for diagnostics. With a working X display, these commands benchmark rendering offscreen at the detected desktop resolution.

```sh
source/build/testtank --benchmark 30
source/build/testpond --night --benchmark 30
```

The [Fish Tank](source/art/tank-prompts.md) and [Koi Pond](source/art/pond-prompts.md) artwork notes link to the original texture sources and include their generation prompts.

## Licence

Free to use, change and share for any noncommercial purpose, under the [PolyForm Noncommercial License 1.0.0](LICENSE.md). Commercial use isn't allowed.
