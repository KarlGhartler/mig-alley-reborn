# MiG Alley Reborn

A native 32-bit Windows build of Rowan's *MiG Alley* (1999), made from the
Empire source release and the community Linux port. The program is
`wmig.exe`. It reads a MiG Alley install you already own. This repository
does not contain the game.

The sim still steps every 20 ms (50 Hz), which is Rowan's timer. Leave
`MA_SIM_TICK_MS` unset. The default preset is **enhanced**: the
linux-port author's on-by-default physics and AI. **classic** is Rowan,
including the bug fixes turned off, and is what a parity flight should
use. See [docs/BEHAVIOR_CHANGES.md](docs/BEHAVIOR_CHANGES.md).

## What you need

Your own *MiG Alley* install. The recommended set is the retail game,
official patch 1.23, then the community BDG 0.85F patch. The folder that
contains `Mig.exe`, `bfields`, and `landscap` is the one the engine reads.
`wmig.exe` opens `Mig.exe` for dialogs and bitmaps. It does not replace
`Mig.exe`, and it does not write into that folder except for the saves
and preferences the original game already writes.

No landscape, video, sound bank, or retail executable is in this
repository, in the current tree or in any earlier commit.

## Run

Keep `wmig.exe` and its DLLs together, outside the game folder:
`SDL2.dll`, `OpenAL32.dll`, and, when the link is not static,
`libgcc_s_dw2-1.dll`, `libstdc++-6.dll`, and `libwinpthread-1.dll`.

```bat
cd /d "E:\GAMES\90s flight sims\Mig Alley\mig"
"C:\path\to\wmig.exe"
```

Or leave the current directory alone and set the install explicitly:

```bat
set BOB_GAME_DIR=E:\GAMES\90s flight sims\Mig Alley\mig
"C:\path\to\wmig.exe"
```

Details, including a build from source, are in [docs/RUNNING.md](docs/RUNNING.md).

A binary is also attached to each successful GitHub Actions run as the
artifact `wmig-win32` (the exe and the DLLs above). This repository does
not publish a GitHub Release.

## Presets

`enhanced` is the default. It is the linux-port author's on-by-default
set: F-86E Mach 8/9, MiG-15 Mach 0.86/0.96, the ACL hero doctrine, the
Shaw layer, AI hunt, fatigue, the visibility rules, the gun corrections,
engine seize, bingo, and the other rows in
[docs/BEHAVIOR_CHANGES.md](docs/BEHAVIOR_CHANGES.md).

`classic` is Rowan 1.23 for every one of those rows, including the bug
fixes. Parity flights in [docs/PARITY.md](docs/PARITY.md) use it.

```bat
set MA_PRESET=classic
```

Or, in `ma.cfg` next to the install (or pointed at by `MA_CONFIG`):

```
preset=classic
```

`MA_PRESET` wins over the file. An `MA_*` variable you set yourself wins
over the preset. `MA_NO_FATIGUE=0` keeps fatigue on under classic.
`MA_SHAW_STEER`, `MA_SABRE_BNZ`, `MA_MIG_SLASH`, `MA_SABRE_CLIMB`,
`MA_SABRE_FAR_YOYO`, and `MA_ACL_PANIC` stay off in both presets unless
you set them. Startup writes the preset and every resolved switch to
stderr. `MA_FLIGHTLOG=1` writes one CSV row per tick and does nothing
when unset.

## Window

The window is borderless and the size of the desktop, so a 2560x1080
144 Hz panel stays at that size and that refresh. The 3D view uses the
whole frame. Vertical field of view stays the original 4:3 value and
the extra width is extra view to the sides, so a 21:9 picture is not a
stretched 4:3 picture. Menus are drawn in their 4:3 layout and centred,
with black bars on the sides when the desktop is wider.

`window=windowed` in `ma.cfg`, or `MA_WINDOW=windowed`, follows the
game's own mode instead (the 800x600 front end). Add `width` and
`height` to pin that window:

```
window=windowed
width=1280
height=960
```

The 3D view uses the hardware renderer. A saved software choice from the
original game is ignored. `renderer=software` in `ma.cfg`, or
`MA_RENDERER=software`, is the way back to the software rasterizer.
`MA_NO_HARDWARE=1` does the same. The front end stays the saved 4:3 mode
and is centred; the hardware flight surface is the desktop.

`MA_WINDOW`, `MA_WIDTH`, and `MA_HEIGHT` win over the file. `MA_NO_HORPLUS=1`
keeps the old projection, which locks the horizontal angle and changes
the vertical one. The window title says Windows. Error logs are
`MIG_ALLEY_LAST_ERROR.LOG` in the game directory, not at the root of the
drive. A BDG install has `MIG.HLP` and not `migall.hlp`, `migpanes.hlp`,
or `migtabs.hlp`; those misses are logged once and do not stop the game.

## Build

The supported compiler is MinGW-w64, i686, POSIX threads, with CMake,
Ninja, and NASM. Visual Studio is not the toolchain: two routines are
32-bit NASM that take arguments in registers, and the engine is packed
the way MSVC `/Zp1` packed it. An x64 compile would change structure
sizes. Why that blocks a 64-bit exe, and what a later port would have to
replace, is in [docs/ROADMAP.md](docs/ROADMAP.md).

On Linux, the same compilers cross-build the Windows exe. GitHub Actions
does that on every push and pull request (`.github/workflows/windows.yml`).

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake \
  -DMA_SDL2_ROOT="$PWD/SDL2-2.32.8/i686-w64-mingw32" \
  -DMA_OPENAL_ROOT="$PWD/openal-i686"
ninja -C build
```

SDL 2.32.8 and OpenAL Soft 1.24.3, both built for `i686-w64-mingw32`,
are the versions that workflow uses. A native Linux `wmig` is
`cmake -S . -B build -G Ninja && ninja -C build`, or `bash port/rebuild.sh`.
The Linux link includes FluidSynth and the Smacker decoder. The Windows
link does not: music is silent and intro videos are skipped.

## Current status

What works in this tree, as built:

- A PE32 `wmig.exe` from the community SDL2 / OpenGL / OpenAL stand-in,
  pointed at a real install.
- Single-player front end, software-rasterized 3D, keyboard and
  joystick, OpenAL sound effects.
- Rowan's 20 ms sim step.
- Window sizes up to 1920x1080. Borderless and 21:9 are not in yet.
- Head tracking from opentrack on UDP port 4242. TrackIR via
  `NPClient.dll` is planned, not wired.
- A per-tick flight log (`MA_FLIGHTLOG`) for comparing sorties.

Known limits:

- 32-bit only.
- The picture is paced with the 50 Hz sim. A 144 Hz display still
  presents about 50 frames per second. Decoupling the two is future work
  ([docs/ROADMAP.md](docs/ROADMAP.md)).
- Windows music is silent. Smacker intros are skipped.
- DirectPlay multiplayer is not a target of this Windows build.
- Several Linux-port behaviour changes are still on. They are named in
  [docs/BEHAVIOR_CHANGES.md](docs/BEHAVIOR_CHANGES.md). A logged
  comparison against BDG 0.85F has a procedure and has not been run on
  a player's machine yet ([docs/PARITY.md](docs/PARITY.md)).
- The source kit's own helper programs are in the tree (`MEDITOR.EXE`,
  `TEXTBIN.EXE`, and the other small tools under `SRC/`). They are the
  editors and compilers from the Empire source release. They are not
  the game, and they are not required to build `wmig.exe`.

## Credits

- **Rowan Software** wrote *MiG Alley* and this engine.
- **Empire Interactive (Europe) Ltd** published the game and released
  the source under the agreement in `MAlicense.txt`.
- **gondur** published the source mirror at
  [gondur/mig_src](https://github.com/gondur/mig_src).
- **sim-museum** (git committer name `curator`) wrote the
  [linux-port](https://github.com/sim-museum/mig_src) branch this tree
  continues: SDL2, OpenGL, OpenAL, and the behaviour experiments
  documented in `docs/BEHAVIOR_CHANGES.md`. Many of those commits name
  Claude as co-author.
- Neighbouring forks that are not merged here: rerunner (`MigAlleySrc`,
  `migalley`), xor2003 (`rowenge`), juanfgs (`migalley`).

This Windows build is a derivative of that Linux port. What changed,
and when, is `NOTICE.md` (9 December 2026).

## Licence

The Empire source agreement is `MAlicense.txt`. That copy names MiG Alley.
Read it before you redistribute anything from this repository.

In short, the agreement lets you run, study, modify, and share the
source and the executables built from it. A distribution has to include
the agreement. You may not charge for the source, the executable, or a
derivative. Empire's copyright and trademark notices stay. A derivative
has to say that it was changed. `LICENSE.md` is the same clickwrap with
the title written as Battle of Britain; it arrived with the community
port and is kept. `LICENCE.DOC` is the original word-processor file.
[docs/LICENCE.md](docs/LICENCE.md) is a short pointer at those files.

The retail game is not covered by that grant. Bring your own install.
