# Roadmap

This is the assessment of the tree as imported, and the plan for the
presentation and input work. The flight model, the AI decisions, and the
20 ms sim step stay as Rowan wrote them.

## What was imported

Base: [sim-museum/mig_src](https://github.com/sim-museum/mig_src) branch
`linux-port`, commit `d2bbd1f3` (8 November 2026). That branch is a
32-bit i386 Linux port of the Empire source release (SDL2, OpenGL,
OpenAL). History from that branch is in this repository. The retail
payload that had been committed with it is not: `MigAlley.AppDir`
(about 860 MB, including a Wine `drive_c`, `Mig.exe`, Windows system
DLLs, landscape `NORTH.DAT` / `EAST.DAT`, and Smacker videos) and the
patch files `patches/mig123.exe` and `patches/mig_085_f2.rar` were
removed from the tree and from history.

Other public trees, not imported, worth knowing about:

| Tree | What it is |
|---|---|
| gondur/mig_src | The 2015 source drop. Parent of the community port. |
| rerunner/MigAlleySrc | Visual Studio 2008 Windows tree of the original sources. |
| rerunner/migalley | A smaller Windows-oriented fork. |
| xor2003/rowenge | 64-bit Linux experiment on the same engine. |
| juanfgs/migalley | Extra video modes and an experimental GL renderer. |

## How the code is put together

`SRC/` is the Rowan engine: flight model (`SRC/MODEL`), AI and
manoeuvres (`SRC/MODEL/Acm*.cpp`, `SRC/AI`), per-type data
(`SRC/AIRCRAFT`), and the MFC front end (`SRC/MFC` and the `R*`
controls). The linux-port compiles most of it as unity translation
units (`SRC/MODEL/_MODE.CPP` and the other `_*.CPP` aggregators) plus
the file lists in `port/lists/`.

`SRC/compat/` is the Win32 / DirectX / MFC stand-in. It is what makes
the engine compile without the original DirectX SDK. On Windows this
build still compiles against that stand-in. It does not compile against
real MFC. `MA_LINUX` and `FF_LINUX` are the switches for that stand-in;
they are set for the Windows build as well, which is confusing and
worth renaming later without changing behaviour.

Two NASM modules are on the hot path:

- `SRC/MATH/matrasm.nasm` — `XASMTransform` and `XASMDoBigXProd`, called
  with the arguments in `eax`/`edx`/`ebx`/`ecx` from `SRC/MATH/Matrix.cpp`.
- `SRC/GRAPHICS/ma_xasm.nasm` — the software span fillers. `GRAFPRIM.CPP`
  calls them with the same register convention.

Both assemble with `nasm -f win32` and link into the i686 exe.

The sim clock is `ma_sim_pace()` in `SRC/compat/bob_threads.cpp`. After
each move cycle it sleeps until the next 20 ms boundary
(`MA_SIM_TICK_MS` overrides it; leave that unset). The original
multimedia timer was `timeSetEvent` at 20 ms, 50 Hz. Render presents
with vsync and waits on that tick, so the picture stays near 50 fps
even on a 144 Hz display. That coupling is what the presentation work
below takes apart. The tick itself does not change.

Widescreen in the current port is a table of modes in
`SRC/compat/bob_video.cpp` and `SRC/compat/ddraw_legacy.h`: 640x480
through 1920x1080. There is no 2560x1080. The window is an SDL2 OpenGL
window. Borderless fill exists as a path in that file; it is not yet a
21:9 mode. `controls.cfg` is read by `SRC/compat/ma_keybind.cpp`.
Head tracking is `SRC/compat/rowan_headtrack.cpp`: opentrack UDP on
127.0.0.1:4242, six little-endian doubles, and the same view rules the
BDG patch used.

## What this phase changed in the sim

Rowan's numbers are the defaults again.

| Item | Rowan default | Opt in to the linux-port value |
|---|---|---|
| F-86E `MControlLoss0/1` | 0.85 / 0.97 | `MA_F86E_ALLFLYING_MACH=1` (8 / 9, no fade) |
| MiG-15 `MControlLoss0/1` | 0.3 / 0.9 | `MA_MIG15_PLACARD_MACH=1` (0.86 / 0.96) |
| Fighter manoeuvres | Rowan's ACM | `MA_ACL_HERO=on` loads the compiled-in doctrine (`SRC/H/MA_ACL_HERO.H`) for every fighter. `MA_ACL_HERO=<file>:<doctrine>` still loads a file. |
| Shaw / period layer | Off | `MA_SHAW=1` |
| Starting threat for fighters | 0, as Rowan left it | `MA_AI_HUNT=1` |

`MA_F86E_ROWAN_MACH` and `MA_MIG15_ROWAN_MACH` are no longer required.
Unset, the bands are already Rowan's.

The linux-port also has smaller behaviour switches that are still on
unless you set the `MA_NO_*` variable: pilot fatigue, the Shaw record
when `MA_SHAW` is on, visibility checks, terrain line of sight, GCI,
engine seize, bingo fuel. Those are not the Mach bands and not the
compiled-in doctrine. A later parity pass should make each one opt-in
after a logged quick-mission comparison, so a bugfix is not thrown out
with a behaviour change.

Compile fixes that are not flight-model edits: `for (int j` in
`SRC/H/migLand.h` leaked the index the way MSVC used to, and GCC does
not; the index is now declared in the enclosing block. Member-pointer
compares in `SRC/3D/Viewsel.cpp` are cast to `InitRtnP` because MinGW's
`__cdecl` is a real calling convention. `SRC/H/mssw.h` and `SRC/H/rad.h`
no longer mark Miles and Smacker as `dllimport` while `FF_LINUX` is set,
so the port's own functions link.

## Why this build is i686, not x64

`wmig.exe` is PE32, Intel 80386. An x64 compile would change the sim
even if every C++ line stayed the same:

1. `matrasm.nasm` and `ma_xasm.nasm` are 32-bit register code. The C++
   callers pass arguments in specific registers. x64 has a different
   calling convention, and MSVC x64 has no inline asm at all. MinGW x64
   does, but the asm would still have to be rewritten. Replacing either
   routine with C changes results unless the C is proved bit-identical
   to the asm on the values the flight model actually feeds it.
2. The build uses `-fpack-struct=1` (MSVC `/Zp1`). Any struct that
   contains a pointer grows when the pointer grows from 4 bytes to 8.
   Save games, file records, and asm offsets that assume the 32-bit
   sizes would disagree. Windows x64 is LLP64, so `long` stays 32-bit,
   which is closer to the original than a Linux x64 port, but pointers
   still change.
3. The resource loader in `SRC/compat/bob_resources.cpp` accepts PE32
   (`0x10b`) only. That is the format of retail `Mig.exe`, so an x64
   engine could still parse it, but it is another 32-bit assumption to
   keep in view.

x64 is possible later by writing x64 asm (or a proved-identical C
fallback) for those two modules, and by splitting packed file structs
from in-memory structs that contain pointers. That work is not this
phase, and it does not start by flipping the compiler to x64 and hoping.

## Presentation: 21:9, borderless, high refresh

The sim keeps producing a state every 20 ms. The picture should update
at the display's refresh.

1. Add 2560x1080 (and a general "desktop size") to the mode tables in
   `bob_video.cpp` and `ddraw_legacy.h`. Accept a config line
   `width` / `height` so a mode does not have to be hard-coded to be
   used.
2. Projection. Find the camera that turns the world into screen x. Lock
   vertical FOV to the original 4:3 (or 16:9) value and let horizontal
   FOV grow with the aspect ratio. That keeps the sight picture Rowan
   tuned and adds the side view a 21:9 screen has room for. Do not scale
   the 3D scene non-uniformly.
3. UI. The front end and the HUD were laid out for 4:3 and then for
   widths up to 1920. For 2560x1080, keep the 3D view full-frame and
   anchor HUD clusters to the centre or to the edges with the original
   pixel sizes. Do not stretch the cockpit art.
4. Borderless. SDL2 already has `SDL_WINDOW_BORDERLESS` and
   `SDL_WINDOW_FULLSCREEN_DESKTOP`. Expose them as the window mode next
   to the existing exclusive fullscreen path. The window then matches
   the desktop refresh instead of a 50 Hz exclusive mode.
5. Decouple present from the tick. `ma_sim_pace` stays on the sim
   thread at 20 ms. The render thread reads the last two published sim
   states and a timestamp. Interpolation fraction is
   `(now - tick_time) / 20 ms`, clamped to `[0, 1]`. Positions,
   attitudes, and the head-track pose interpolate. Discrete events
   (a round fired, a state-machine manoeuvre change) stay on the tick
   that produced them. `SDL_GL_SetSwapInterval(1)` presents on the
   display refresh, including 144 Hz and above. If vsync is off, cap
   the present thread at the display refresh anyway so a 360 Hz panel
   does not spin the renderer without bound.
6. Publish the sim state with a double buffer the render thread can
   read without taking the sim lock for the whole frame. The sim thread
   never waits on the GPU.

SDL3 is the right time to pick up display-refresh queries and the
gamepad API below. The window and GL context can move to SDL3 without
the sim knowing. Do that as its own change, after the interpolation
path is proven on SDL2, so a bad frame is not confused with an API move.

## Input

**Keys.** `controls.cfg` already overrides keys. Next step is one file
that rebinds every `KEYMAPS.H` action, loaded at startup, with the
original binding when the file has no line for that action. An in-game
screen can wait until the file format is stable.

**DualSense.** SDL3's gamepad API reports the DualSense as a standard
pad and can drive its haptics. Map sticks and triggers onto the
analogue path the engine already reads (the same path a joystick uses
today). Haptics are a presentation effect: a short pulse for a hit or
for the gun, a low rumble near stall buffet. They must not feed back
into force or trim. If SDL2 has to ship first, `SDL_GameController` and
`SDL_Haptic` cover the sticks and a basic rumble; the adaptive triggers
wait for SDL3.

**TrackIR.** On Windows, load `NPClient.dll` the way the BDG patch did
and fill the same pose struct `rowan_headtrack_pose()` already returns
(yaw, pitch, roll in degrees, z in centimetres). Keep the UDP 4242
listener so opentrack still works when NPClient is absent. One pose
source at a time: NPClient if it opened, otherwise the socket.

## Checking that the flight model still matches

Do this before any presentation change, and again after each one.

1. Leave `MA_SIM_TICK_MS` unset and confirm the log line from
   `ma_sim_pace` is a 20 ms period. A frame rate of 144 does not mean
   the sim stepped 144 times.
2. On startup the F-86E bands are 0.85 and 0.97 and the MiG-15 bands
   are 0.3 and 0.9. Set the opt-in variables once, confirm the other
   numbers, then unset them.
3. Fly the same quick mission in `wmig.exe` and in original `Mig.exe`
   (BDG 0.85F) with no `MA_ACL_HERO`, no `MA_SHAW`, and no `MA_AI_HUNT`.
   Log, every tick, position, velocity, Mach, and the manoeuvre id for
   the player and one AI aircraft. The port already has `MA_TRACE_*`
   hooks for this kind of dump. Diff the series. Divergence on tick 1
   is a bug. Divergence that starts when the picture changes and the
   trace does not is a presentation bug, which is the result we want
   from interpolation.
4. Against the 2001 sources (gondur/mig_src or a local copy of the
   release), diff `SRC/MODEL`, `SRC/MOVECODE`, and `SRC/AIRCRAFT`. The
   linux-port reported 75 of 97 of those files byte-identical to the
   2001 tree. Re-run that count here and list every file that differs.
   The expected diffs in those trees from this phase are the Mach
   default in `Dt_f86e.cpp` and `Dt_mig15.cpp`, and the AI default in
   `Acmsimpl.cpp`, `Acmman.cpp`, and `Persons3.cpp`.

## Suggested order of work

1. A logged quick mission against original `Mig.exe`, so the parity
   check above has a baseline.
2. Turn the remaining `MA_NO_*` behaviour switches into opt-in, one at
   a time, each one re-logged.
3. 2560x1080 with vertical FOV locked, borderless desktop window.
4. Render interpolation against the 20 ms tick, vsync at the display
   refresh.
5. Full `controls.cfg` coverage.
6. DualSense on the existing analogue path, then haptics.
7. NPClient next to the opentrack socket.
8. Only then an x64 plan, starting with a bit-identical replacement of
   the two NASM modules.
