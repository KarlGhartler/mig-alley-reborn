# MiG Alley Reborn

A native 32-bit Windows build of Rowan's *MiG Alley* (1999), made from the
Empire source release and the community Linux port. The program is
`wmig.exe`. It reads a MiG Alley install you already own. This repository
does not contain the game.

The sim still steps every 20 ms (50 Hz), which is Rowan's timer. The
flight-model numbers Rowan shipped are the defaults. Later changes from
the Linux port are opt-in, or they are listed as still on in
[docs/BEHAVIOR_CHANGES.md](docs/BEHAVIOR_CHANGES.md).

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

## Rowan defaults

Unset, the engine uses Rowan's Mach bands and Rowan's fighter decisions.
Set a variable only when you want the Linux port's alternative.

| Variable | Default (Rowan) | Opt-in |
|---|---|---|
| `MA_F86E_ALLFLYING_MACH=1` | F-86E fade 0.85 / 0.97 | No Mach fade (8 / 9) |
| `MA_MIG15_PLACARD_MACH=1` | MiG-15 fade 0.3 / 0.9 | Placard fade 0.86 / 0.96 |
| `MA_ACL_HERO=on` | Rowan's ACM | Compiled-in doctrine for every fighter |
| `MA_SHAW=1` | Rowan chooses the manoeuvre | Shaw / period layer |
| `MA_AI_HUNT=1` | Threat and aggression start at 0 | Fighters start hunting |

Leave `MA_SIM_TICK_MS` unset. That variable changes the 20 ms step, and
the flight model was tuned for that step.

Some other Linux-port changes are still on: pilot fatigue, visibility
and terrain line of sight, the MiG gun correction, engine seize, bingo
fuel, and others. Each one has a switch, a Rowan value, a port value,
and the reason the author changed it, in
[docs/BEHAVIOR_CHANGES.md](docs/BEHAVIOR_CHANGES.md). Comparing a flight
with BDG's `Mig.exe` is described in [docs/PARITY.md](docs/PARITY.md).
`MA_FLIGHTLOG=1` writes one CSV row per tick and does nothing when unset.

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
