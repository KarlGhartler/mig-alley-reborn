# Running the Windows build

`wmig.exe` is a 32-bit Windows program. It does not contain the game. It
reads the install you already have and does not write into that folder
except for the save and config files the original game writes when you
save or change preferences. Copy the exe beside nothing in the install:
leave the install where it is and point the program at it.

## What you need

- Your MiG Alley install, patched to 1.23, with BDG 0.85F applied.
  The folder this project was set up for is:

  `E:\GAMES\90s flight sims\Mig Alley\mig`

That folder is the one that contains `Mig.exe`, `bfields`, `landscap`,
and the squadrons. Spaces in the path are fine. The program reads
`Mig.exe` for dialog and bitmap resources. It does not run `Mig.exe`.

`roots.dir` in that folder lists the data directories. An absolute path
there may contain spaces, with or without quotes, and may end in a
backslash. The program does not look for the CD. The install folder is
the data root. If a file still cannot be opened, `MA_TRACE_FOPEN=1`
prints the path and the reason on stderr.

- `wmig.exe` and the DLLs that sit beside it: `SDL2.dll`, `OpenAL32.dll`,
  and the MinGW runtime (`libgcc_s_dw2-1.dll`, `libstdc++-6.dll`,
  `libwinpthread-1.dll`) when the exe was not linked statically. Keep
  that whole set together. They can live in any directory that is not
  the game install. A zip of one such build is described in
  `docs/PARITY.md`.

Music is silent in this build. The Miles sample path is OpenAL, so sound
effects play. Smacker intros are skipped. Neither change touches the
flight model.

## Point it at the install

The engine treats the process current directory as the game directory.
From a command prompt:

```bat
cd /d "E:\GAMES\90s flight sims\Mig Alley\mig"
"C:\path\to\wmig.exe"
```

If `Mig.exe` or a `bfields` directory is in the current directory, the
program stays there and starts.

You can also leave the current directory alone and set the game folder
explicitly. `BOB_GAME_DIR` is the name the port already uses:

```bat
set BOB_GAME_DIR=E:\GAMES\90s flight sims\Mig Alley\mig
"C:\path\to\wmig.exe"
```

A shortcut can set "Start in" to the mig folder and the target to the
full path of `wmig.exe`. The install itself is not modified to create
that shortcut.

These still work, and they override the current directory:

| Variable | Effect |
|---|---|
| `BOB_GAME_DIR` | Exact path of the mig folder. |
| `BOB_DRIVE_C` | A Wine-style drive root; the program then uses `<that>\rowan\mig`. |
| `BOB_NO_RUN=1` | Load and link, do not enter the game. |
| `MA_NO_AUDIO=1` | No OpenAL output. |
| `MA_FLIGHTLOG=1` | Write one CSV row per 20 ms sim tick. Off when unset. See `docs/PARITY.md`. |
| `MA_FLIGHTLOG_PATH` | CSV path. Set this to a file outside the game install. |
| `MA_TRACE_FOPEN=1` | Log file opens that fail: the path, errno, and whether the path was a directory. Off when unset. |
| `MA_WINDOW=windowed` | Bordered window that follows the game's mode. Unset is borderless at the desktop size. `window=` in `ma.cfg` is the same. |
| `MA_WIDTH`, `MA_HEIGHT` | Size of a windowed frame. `width=` and `height=` in `ma.cfg` are the same. |
| `MA_NO_HORPLUS=1` | Keep the old projection. Unset holds vertical field of view and widens a 21:9 view. |
| `MA_RENDERER=software` | Use the software rasterizer. Unset (and a saved software preference) uses the hardware renderer. `renderer=software` in `ma.cfg` is the same. `MA_NO_HARDWARE=1` also forces software. |
| `MA_TRACE_VIEWPORT=1` | Log the 3D viewport and, on the software present, the surface, drawable, and fitted rectangle. |
| `MA_TRACE_PRESENT=1` | Log the canvas fit actually used: canvas size, fitted rectangle, window, drawable. |
| `MA_TRACE_UI=1` | Log the menu layout choice and the mouse mapping through that same fit. |
| `MA_TRACE_LINES=1` | Log 3D lines that are cut at the near plane or still reach the frame edge, and a periodic count of those even when the count is zero. |
| `MA_TRACE_PAD=1` | Log the game controller axes and each rumble call. |
| `MA_INPUT` | Path of the pad binding file. Unset reads `ma_input.cfg` from the game directory. See the controller section below. |
| `MA_TRACE_TEXFAIL=1` | One line per interval: texture resolves, draws, creates, and live handle count. |
| `MA_TRACE_3D=1` | Log display init, the present gate, and whether the back surface was wired. |
| `MA_TRACE_PROJ=1` | Log the Hor+ frame aspect and tangents. |
| `MA_TRACE_PACE=1` | Log the sim-tick deadline every 50 ticks. |
Do not copy `wmig.exe` over `Mig.exe`. The resource loader opens `Mig.exe`
by that name from the game directory.

## Game controller

Plug the controller in before you start the game. The first launch that has
no saved joystick writes an Ace Combat 4 layout into the device list. The
Controls screen still edits those axes, and a later save is left alone.
Mouse and keyboard are unchanged. The log line is `[pad] controller ... preset=ac4`.
The first time that layout is added, gun and buffet force feedback are switched on.
A later change in Controls is kept. Rumble uses the motors: gunfire is a
high-frequency pulse at the gun's rate, buffet and ground roll are the
low-frequency motor. `MA_TRACE_PAD=1` prints each motor update and a
buffet level about once a second, with `t=` in sim milliseconds.

`ma_input.cfg` (or the file named by `MA_INPUT`) selects the layout:

```
preset=ac4
deadzone=0.12
```

`preset=direct` is the older absolute-axis map: left stick roll and pitch,
right stick yaw, right trigger throttle, left trigger brake. Naming an axis
(`throttle=righttrigger`, a leading `-` inverts) without a preset line does
the same. `button 0=a` still picks which physical button hits that slot.
With no file, the layout is `ac4`.

Ace Combat 4's PS2 Normal type, from the GameFAQs control lists, mapped onto
the functions MiG Alley already has:

| Ace Combat 4 | MiG Alley |
|---|---|
| Left stick | Roll and pitch. Stick forward is nose down. |
| L1, held | Throttle down. Full travel is about two seconds. At idle, keeping L1 held is the airbrake. |
| R1, held | Throttle up, same rate. |
| L2 | Yaw left, proportional, centred when released. |
| R2 | Yaw right, the same way. |
| Cross | Fire the selected weapon. Guns repeat while it is held. |
| Circle | Fire one rocket or bomb without leaving the gun selected. |
| Triangle | Padlock toggle. |
| Square, or the touchpad click | Map. |
| Select / Create | Next weapon. |
| Options | Pause (the preferences screen). |
| Right stick | Look around. |
| R3 | Look behind. |
| L3 | Reset the view. |
| D-pad up | Accelerated time. |
| D-pad down | Cockpit / outside view. |
| D-pad left | Gear. |
| D-pad right | Flaps. |

Wheel brakes stay on comma and period. MiG Alley has one trigger for the
selected weapon, so Cross fires whatever is selected and Circle is the
extra store release.

## Build it yourself

The toolchain is MinGW-w64 i686 with the POSIX thread model, CMake, Ninja,
and NASM. On Windows, MSYS2's `mingw-w64-i686-toolchain` is the closest
match. On Linux the same compilers cross-build the exe. Visual Studio
cannot check this tree out onto a normal case-insensitive directory
without extra work; the CI build is the cross-compile below, which is
what produced `wmig.exe`.

From the repository root, after installing SDL 2.32.8 for i686 MinGW and
OpenAL Soft 1.24.3 for the same triplet:

```bat
cmake -S . -B build -G Ninja ^
  -DCMAKE_TOOLCHAIN_FILE=cmake/mingw-i686.cmake ^
  -DMA_SDL2_ROOT=C:\libs\SDL2-2.32.8\i686-w64-mingw32 ^
  -DMA_OPENAL_ROOT=C:\libs\openal-i686
ninja -C build
```

`build\wmig.exe` is the program. The build also copies `SDL2.dll` and
`OpenAL32.dll` next to it.

`-m32` is not required: `i686-w64-mingw32-g++` is already a 32-bit
compiler. Do not switch this build to x64. The reasons are in
`docs/ROADMAP.md`.

## Rowan behaviour switches

These default to Rowan's 1999/2001 values. Set them only when you want
the linux-port alternative:

| Variable | Off (default) | On |
|---|---|---|
| `MA_F86E_ALLFLYING_MACH=1` | F-86E Mach fade 0.85 / 0.97 | No Mach fade (8 / 9) |
| `MA_MIG15_PLACARD_MACH=1` | MiG-15 Mach fade 0.3 / 0.9 | Placard fade 0.86 / 0.96 |
| `MA_ACL_HERO=on` | Rowan's ACM for fighters | Compiled-in doctrine for every fighter |
| `MA_SHAW=1` | Rowan's manoeuvre choice | Shaw / period manoeuvre layer |
| `MA_AI_HUNT=1` | Threat and aggression start at 0 | UN fighters start hunting |

`MA_SIM_TICK_MS` exists in the port and must stay unset. The sim step is
20 ms. Changing it changes the flight model.
