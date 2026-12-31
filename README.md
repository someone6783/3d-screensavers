# 3D screensavers

Twenty-one animated underwater scenes for Linux and Windows, drawn with OpenGL. Each comes in a day and a night version.

Download the Linux or Windows zip from the [latest release](../../releases/latest) and unpack it, or [build from source](#source-and-diagnostics).

On Linux, open any of the following executables directly from your file manager. Each contains its own artwork and runs independently on Linux x86-64 with X11, OpenGL 3.3 and the system PNG library. Run this way, nothing is installed and your screen locking and power settings are unchanged. To use the fish scenes as your screensaver on Linux Mint or Windows, see [Installing as a screensaver](#installing-as-a-screensaver).

| Scene | Day | Night |
| --- | --- | --- |
| Planted freshwater aquarium with driftwood, two air stones and six fish species | `FishTank` | `FishTank-Night` |
| Overhead garden pond with koi, lily pads, blossoms and ripples | `KoiPond` | `KoiPond-Night` |
| The koi pond from its edge: an angled view across the water to a planted rock bank | `Pondside` | `Pondside-Night` |
| Tropical coral reef with a visiting submarine | `Reef3D` | `Reef3D-Night` |
| Open ocean: a sardine bait ball under attack from tuna and sailfish | `OpenOcean` | `OpenOcean-Night` |
| Californian kelp forest with garibaldi, sheephead, kelp bass, señoritas, a giant sea bass, blacksmith and jacks | `KelpForest` | `KelpForest-Night` |
| Deep sea: anglerfish, viperfish, hatchetfish, lanternfish and glowing jellies. Day is the twilight zone; night is the midnight zone, lit only by the animals | `DeepSea` | `DeepSea-Night` |
| Trout stream: rainbow and brown trout and grayling holding in the current, minnows, weed and drifting leaves | `TroutStream` | `TroutStream-Night` |
| Shipwreck: a goliath grouper, barracuda, spadefish, snappers and silversides in and around a wooden hull | `Shipwreck` | `Shipwreck-Night` |
| Manta reef: manta rays, whitetip sharks, fusiliers, anthias and cleaner wrasse around a coral pinnacle | `MantaReef` | `MantaReef-Night` |
| Mangrove lagoon: archerfish, silver moonies, young snappers and a barracuda among the prop roots | `Mangrove` | `Mangrove-Night` |
| Flooded Amazon forest: discus, angelfish, cardinal tetras, pacu and a silver arowana among drowned trees | `FloodedForest` | `FloodedForest-Night` |
| Seamount: hammerhead sharks, a tornado of jacks and orange creolefish over black volcanic rock | `Seamount` | `Seamount-Night` |
| Cenote: Mayan cichlids, tetras, blind cavefish and a tarpon around a sunbeam in a flooded cavern | `Cenote` | `Cenote-Night` |
| White sand slope: hundreds of garden eels, goatfish, pennant coralfish, clownfish, a flounder and a passing ray | `GardenEels` | `GardenEels-Night` |
| Under Arctic sea ice: char, a shoal of cod, comb jellies and a visitor from the far north. Night brings an aurora | `UnderIce` | `UnderIce-Night` |
| Lake Malawi: brightly coloured cichlids grazing, chasing and displaying among the boulders | `CichlidLake` | `CichlidLake-Night` |
| Seagrass meadow: seahorses, pipefish, wrasse, a boxfish and a grazing green turtle | `SeagrassMeadow` | `SeagrassMeadow-Night` |
| Sunken city: bream, wrasse, golden salema, a grouper and a moray eel among marble columns | `SunkenCity` | `SunkenCity-Night` |
| Coral wall: anthias, lionfish, a humphead wrasse and sea fans on a sheer drop-off | `CoralWall` | `CoralWall-Night` |
| Timber jetty: a pair of leafy seadragons, old wives, scad, salmon and a blue groper in striped sunlight | `Jetty` | `Jetty-Night` |

Everything in the scenes is modelled in three dimensions: there are no background pictures. The camera drifts slowly, so near and far objects move against each other.

Each scene spans every connected monitor as one continuous view, whatever their number, shape or arrangement: wide, square, portrait or a mixture. When a monitor is added, removed or turned, the scene is built again to fit. The program exits when the screen goes to sleep.

At the quality you choose, the scenes also adapt to the graphics card. They start at the desktop resolution, capped at 8.4 million pixels and the card's size limits. If a frame takes too long, the scene can drop to half the desktop width and height, or lower if the initial cap requires it. The image always fills the screen. When there is time to spare the resolution goes back up.

## Quality

Four settings trade detail for speed. **Realistic** is the default.

| Setting | What it draws |
| --- | --- |
| Efficient | Fish drawn from scratch, at up to 70% of the desktop's width and height, with plainer light. For old or busy graphics cards, and to save power |
| Balanced | The same fish at full resolution, with smooth edges and finer light and shadows |
| Realistic | Many fish become models of real animals, made from photographs |
| Ultra | Finer fish still, with raised scales, wet eyes and fins that glow against the light. Smoother edges and the finest light. For fast graphics cards |

Choose one in the settings window (see below), press **G** while a scene is showing to step through them, or start a scene with `--quality efficient`, `balanced`, `realistic` or `ultra`. Marks at the bottom of the screen show the level for a moment. The fish swim the same way at every setting.

Time to draw one frame at 1920 × 1080 on a GeForce GTX 770 from 2013. A frame may take up to 33 ms at 30 frames per second; above that the scene lowers its resolution.

| Setting | Lightest scene | Typical | Heaviest scene |
| --- | --- | --- | --- |
| Efficient | 8 ms | 12 ms | 17 ms |
| Balanced | 14 ms | 20 ms | 29 ms |
| Realistic | 14 ms | 20 ms | 28 ms |
| Ultra | 23 ms | 31 ms | 47 ms |

## Installing as a screensaver

All twenty-one scenes can also be your screensaver. Installed scenes follow the clock, with day from 6 am and night from 7 pm.

### Linux Mint

Run `Linux/install.sh`. It installs for your user only, needs no password and changes no system settings. `Linux/uninstall.sh` removes it again. After rebuilding the scenes, run the installer again to copy the new versions.

- **Cinnamon:** Cinnamon's screensaver can't play animations. Instead, a small helper draws a fish scene inside Cinnamon's screensaver window whenever it starts. Cinnamon stays in charge, so set the delay and locking in **System Settings › Screensaver** as before. The first key press or mouse movement closes the fish and shows Cinnamon's screen underneath. If the screen is locked and you walk away, the fish return after 30 seconds, once Cinnamon's unlock screen has gone. Open **Fish Screensaver** from the menu to choose a scene, or a different one each time, as well as the lighting, frame rate and quality. With the lighting following the clock, **At night** either keeps the same scene in its night lighting or changes to another scene from 7 pm to 6 am. **Change scene** moves on to another scene every so many minutes, showing each one before any repeats. **Brightness** sets the monitors to a percentage while the fish show, and puts back each monitor's earlier brightness when they close. It needs `ddcutil` and monitors with DDC/CI turned on. To try it straight away, run `cinnamon-screensaver-command --activate`.
- **MATE and Xfce:** the scenes are listed in Screensaver Preferences.
- **xscreensaver:** the installer adds the scenes to the top of the list in `~/.xscreensaver` and keeps the old file as `~/.xscreensaver.before-fish`. If you have never opened xscreensaver-settings, open and close it once, then run the installer again.

Under Cinnamon a scene spans every monitor, as when started directly. MATE, Xfce and xscreensaver run a separate copy on each monitor.

Other screensaver programs can use the executables directly. `--root` draws in the window named by `XSCREENSAVER_WINDOW`, the xscreensaver convention. `--window-id ID` draws in any window, and `--inside TITLE` in the window with that title. `--close-on-input` closes the scene at any key press or mouse movement, even when a screen locker holds the input.

### Windows

The `Windows` folder in the Windows zip holds a `.scr` screensaver for each scene. They need 64-bit Windows and a graphics driver with OpenGL 3.3, which NVIDIA, AMD and Intel graphics from roughly the last ten years provide.

- Copy the folder to the Windows PC and double-click `Install.cmd`. Windows asks for permission, since screensavers live in the System32 folder. The script copies all twenty-one there and opens Screen Saver Settings, where you pick one. `Uninstall.cmd` removes them.
- Without administrator access, right-click one `.scr` file and choose **Install** instead.
- **Settings…** chooses the lighting (follow the clock, always day or always night), the frame rate and the quality. The choice is kept for each scene.
- As on Linux, the scene spans every monitor and adapts when they change. Drawing stops while the monitors are off.

All the scenes except Pondside have been tested under Wine on Linux, but none has been tried on a Windows PC yet. Windows may warn that they come from an unknown publisher, because they aren't signed.

Rebuild them with `make -C source -j4 windows`. This needs the MinGW-w64 cross-compiler (`sudo apt install g++-mingw-w64-x86-64`). The Windows front end is [source/win32/saver.cpp](source/win32/saver.cpp); the scenes are the same as on Linux.

## Fish Tank, Koi Pond, Pondside and Reef 3D

The plants, driftwood, stones, corals and flowers are 3D geometry generated at startup. The tank has a planted carpet, thickets and mossy wood in front of a real back wall, and the water's surface shows its rippling underside. The reef runs on into the distance until the blue hides it. The pond has a silty bottom with stones and weed, and mossy boulders and sedge on its banks. Pondside is the same pond seen from its near edge, with another bank of rocks and leaves behind it and reflections on the water. Only the skins of the fish are painted, and they are wrapped around 3D bodies.

- Movement: the fish steer clear of the shape of everything planted or built around them. They visit feeding places, swim in bursts and glides, turn with their whole body and keep out of each other's way. The small ones shoal, and alarm spreads through them as a wave. Koi bend along their path, pass above and below each other, shelter under the lily pads and rise to feed.
- Light: the fish, plants and stones cast shadows, and the moving surface makes caustics.

## Procedural scenes

In the other seventeen scenes every plant, stone, jelly and drawn fish is 3D geometry generated at startup. Each drawn fish is built from a side profile with separate fins and eyes, and its markings are painted procedurally.

At the Realistic and Ultra settings, 13 of these scenes also use 39 fish [modelled from photographs](CREDITS.md) of real ones, from sardines and trout to hammerheads. Only some species have been scanned, so most stand in for a close relative, and the rest stay drawn. Flooded Forest, Cenote, Cichlid Lake and Deep Sea are drawn throughout, as are Fish Tank, Koi Pond, Pondside and Reef 3D.

- Light: sunlight through the moving surface makes caustics on the bed and shafts in the water, with shadows from the kelp, rocks and fish. Looking up shows Snell's window. In Trout Stream, the underside of the surface also mirrors the stream bed.
- Swimming follows [published measurements](CREDITS.md#movement) of real animals. A wave grows from a fish's head to its tail, which swings a fifth of the body length, and speed comes from beating faster. The rest is copied from [film of real fish](CREDITS.md#movement): the head stays steady while the back half does the bending, no two strokes are the same size or length, and the tail drifts to one side, rests and flicks. It is kept at the lively end of what the films show, so that it reads from the side. Frightened fish curl into a C before they bolt. Wrasses, parrotfish and damsels row or fly with their pectoral fins and keep the tail for bursts. Mantas push down faster than they lift, twisting the wing tips. Turtles glide between strokes, jellies rest between pulses, and hammerheads swim tilted to one side.
- Movement: the fish know the shape of what is around them. They look ahead, choose a way round or through, and tour the features of the scene, circling a rock or a mast before moving on. They swim in bursts and glides, bank into turns and use their fins to brake and hover. In a shoal each fish follows only its nearest neighbours, so alarm spreads through it as a wave.
- Behaviour: the sardines mill and scatter when a hunter strikes. In Trout Stream the trout shelter behind boulders, dart out to take drifting food and turn smaller fish out of the best places. In Shipwreck the snappers file through the hull. In Manta Reef the mantas loop backwards to feed and call at the pinnacle to be cleaned. At night in Open Ocean and Kelp Forest, the larger fish leave trails of glowing plankton.
- In the newer scenes: a fruit dropping into the Flooded Forest brings the whole shoal together. At the Seamount, hammerheads come in to be cleaned while the jacks wind and unwind their tornado. In the Cenote the shoal parts around the tarpon and closes in behind it. On the white sand slope, garden eels sink into their burrows ahead of a passing ray. In Cichlid Lake the males squabble and display, and a mother lets her young out of her mouth to feed. Seahorses dance in the Seagrass Meadow, two lionfish corner a shoal on the Coral Wall, and the grouper of the Sunken City leaves its doorway now and then. Under the Jetty the seadragons mirror each other in a courtship dance, and at night a lamp gathers the small fish.
- Deep Sea: lures, jellies and photophores light their surroundings and glow through the water. Marine snow drifts past, out of focus near the lens.

## Controls

- Press **G** to step through the four levels of [quality](#quality).
- Press **N** to fade between daylight and moonlight.
- Press **S** in Fish Tank or Reef 3D to call the submarine when it is away. Fish Tank starts its first pass three minutes after launch. In Reef 3D the submarine appears after about 14 seconds. Subsequent passes start three minutes apart and alternate direction. Calling the submarine early restarts the schedule. Koi Pond and the procedural scenes stay natural, with no submarine.
- Press **Esc**, click or move the mouse to exit. Other unused keys also exit.

## Power use

The default cap is 30 frames per second. To lower the cap, open a terminal in this folder and run `./FishTank --fps 20` or `./KoiPond-Night --fps 20`. All the executables accept `--fps` from 10 to 60, as well as `--quality`, `--night` and `--day`. `--quality efficient` saves the most. They also accept `--clock`, which follows the time of day.

## Source and diagnostics

`make -C source -j4` builds every Linux scene into the top folder. `make -C source -j2 tank pond` builds just Fish Tank, Koi Pond and Pondside. Building requires a C++17 compiler and X11, Xrandr, Xext, OpenGL and libpng development libraries.

Rebuild the seventeen procedural scenes with `make -C source -j4 scenes`. Each scene has its own main header in [source/scenes](source/scenes/). They share an engine, a fish builder, navigation and the water shading, and some have a second header for their models. The diagnostic builds are `build/testocean`, `build/testkelp`, `build/testabyss`, `build/teststream`, `build/testwreck`, `build/testmanta`, `build/testmangrove`, `build/testamazon`, `build/testseamount`, `build/testcenote`, `build/testeels`, `build/testice`, `build/testcichlid`, `build/testseagrass`, `build/testruins`, `build/testwall` and `build/testjetty`.

In the ten newest scenes, the Shipwreck, Manta Reef and the Mangrove, `ROUTES=600` in front of a diagnostic runs its fish for 600 simulated seconds without drawing. It follows points along each body, not the wings or fins, and then reports whether any touched the scenery, jumped, stalled, left the view or, if they are large, swam into each other.

Build the other four with `make -C source -j4 build/testtank build/testpond build/testpondside build/test3d`. All twenty-one diagnostics need a working X display. Use `--benchmark SECONDS` to measure GPU time at the fixed starting resolution. Add `--paced` to check frame rate and resolution changes instead. Use `--capture SECONDS FILE.png` to save a frame at a particular time.

```sh
source/build/testtank --benchmark 30
source/build/testpond --night --benchmark 30 --paced
source/build/test3d --capture 4 reef.png
```

The fish modelled from photographs, and the tools that prepare them, are in [source/models](source/models/README.md).

The [Fish Tank](source/art/tank-prompts.md) and [Koi Pond](source/art/pond-prompts.md) artwork notes link to the fish textures and include their generation prompts.

## Licence

Free to use, change and share for any noncommercial purpose, under the [PolyForm Noncommercial License 1.0.0](LICENSE.md). Commercial use isn't allowed. The fish modelled from photographs have their own licences, listed in [CREDITS.md](CREDITS.md): 38 are in the public domain, and the reef shark is by DigitalLife3D under CC BY-NC 4.0.
