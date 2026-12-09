# Comparing wmig.exe with BDG 0.85F Mig.exe

`Mig.exe` cannot be rebuilt from this tree. BDG 0.85F is a binary patch
on Rowan 1.23, so there is no place to add a logger to it. `wmig.exe`
can write a tick log. The comparison below uses the one flight record
both programs already share: Rowan's gun-camera replay (a `.cam` file).

This is a comparison of two recorded trajectories. It is not a
re-simulation. During playback the flight model does not run
(`Flymodel.cpp` skips `FlightModelFixedTime` when `_Replay.Playback` is
set). The `.cam` stores state — position, speed, attitude, manoeuvre,
and the stick and throttle positions as they were — and playback copies
that state back. It does not take BDG's stick positions and fly them
again through this port's aerodynamics. A stick tape that both sims
would re-integrate does not exist in the game.

Flying the same mission by hand in both programs is not a tick
comparison. Two human takeoffs are not the same input. A byte compare
of two `.cam` files is not one either: the header carries the mission
and the block framing, and the rest is packed deltas, not columns.

## What the logger writes

`MA_FLIGHTLOG` is off when it is unset, empty, or `0`. Nothing in the
sim is written either way. The first call checks the variable once.

| Variable | Effect |
|---|---|
| `MA_FLIGHTLOG=1` | One row per 20 ms tick for the controlled aircraft, or the seen player if no aircraft is controlled yet. |
| `MA_FLIGHTLOG=all` | One row per aircraft per tick. |
| `MA_FLIGHTLOG_PATH` | Output path. Default is `flightlog.csv` in the current directory. Point it outside the install. |

The row is written at the end of `mobileitem::MoveAll`, which is the
sim step (`Timer_Code.FRAMETIME`, 2 centiseconds, 20 ms). Ticks before
any aircraft exists are not counted. The file is flushed every 50 rows
(one second). The last second can be missing if the process is killed.

Columns:

| Column | Meaning |
|---|---|
| `tick` | MoveAll calls in this flight, starting at 1. |
| `t_s` | Sum of `frametime_cs` / 100. At a steady 2 cs this is `tick * 0.02`. |
| `frametime_cs` | The step just taken, in centiseconds. |
| `uid` | `uniqueID.count`. |
| `player` | 1 for the controlled (or seen) aircraft. |
| `x_cm`, `y_cm`, `z_cm` | World position in centimetres. Y is up. X is east, Z is north. |
| `alt_m` | `y_cm / 100`. |
| `vel_mm_per_cs` | `AirStruc.vel`. Rowan's unit is mm per centisecond, which is 0.1 m/s. |
| `speed_mps` | `vel_mm_per_cs * 0.1`. Ground speed, not indicated airspeed. |
| `mach` | `fly.pInst->MachNo`, the instrument Mach (`AirSpeed / sqrt(402.7 * AmbTemp)`). Empty if that aircraft has no model yet. |
| `hdg_deg`, `pitch_deg`, `roll_deg` | Attitude. `raw * 360 / 65536`, signed. |
| `hdg_raw`, `pitch_raw`, `roll_raw` | The `ANGLES.a` words, so a memory read can be compared without converting. |
| `manoeuvre` | `ai.manoeuvre` as an integer. |

On the first open, stderr gets one line:

```text
[flightlog] C:\temp\live.csv  AirStruc offsets: World=.. vel=.. hdg=.. pitch=.. roll=..
```

Those offsets are measured on this build from the start of the aircraft
object. They are the fallback in the last section.

## Do this first: prove playback copies the live flight

If this fails, a BDG `.cam` played in `wmig.exe` is not evidence about
BDG. It is evidence about the replay reader, which has been wrong
before.

1. Make a folder outside the install, for example `C:\temp\mig-parity`.
2. From a command prompt:

```bat
cd /d "E:\GAMES\90s flight sims\Mig Alley\mig"
set MA_FLIGHTLOG=1
set MA_FLIGHTLOG_PATH=C:\temp\mig-parity\live.csv
set MA_SKILL_SPREAD=0
wmig.exe
```

`MA_SKILL_SPREAD=0` keeps quick-mission pilots on one skill for the
flight, which is what Rowan does. The other switches in
`docs/BEHAVIOR_CHANGES.md` are still at this build's defaults. Set the
`MA_NO_*` opt-outs listed there before treating a delta as a port bug.
BDG's own patches are not in this source, so a match is not guaranteed
even then.

3. In the game, turn wind and gusts off. Set the gun camera to record
   from the start of the 3D view (the viewer options: camera on at
   start, not only on the trigger).
4. Start one quick mission. When the 3D view appears, do not press a
   flight key for 20 seconds. The aircraft is on Rowan's autopilot
   (formation or waypoint). That is the deterministic part. End the
   mission and save the replay under a **new** name, `wmig-check`.
   Do not accept the default name. The original game saves over
   `lastreplayname`, and that has destroyed shipped replays.
5. Copy nothing else yet. Quit. `live.csv` should be growing by about
   one row each 20 ms for the player, `frametime_cs` 2.
6. Play `wmig-check` back. Point the logger at a second file:

```bat
set MA_FLIGHTLOG=1
set MA_FLIGHTLOG_PATH=C:\temp\mig-parity\playback.csv
wmig.exe
```

Open the replay from the in-game replay list and let the same 20
seconds play. Quit.

7. Compare the player rows. A spreadsheet or:

```bat
python -c "import csv,sys; a=list(csv.DictReader(open(sys.argv[1]))); b=list(csv.DictReader(open(sys.argv[2]))); print(len(a), len(b))" live.csv playback.csv
```

Playback can have a short lead-in before the recorded frames, and it
stops at the end of the file, so the row counts will not match exactly.
Align on `t_s` for `player=1` and compare `x_cm`, `y_cm`, `z_cm`,
`vel_mm_per_cs`, `mach`, the three raw angles, and `manoeuvre`.

They should match for the overlapping seconds. A position drift means
the reader is not reproducing what the logger saw live. Stop, and use
the memory samples in the last section instead. Do not interpret a BDG
replay through a reader that fails this check.

## Then record the same start in Mig.exe

1. Launch **BDG's** `Mig.exe` from the same install (not `wmig.exe`).
   Same difficulty: wind off, gusts off, gun camera on at start.
2. The same quick mission. Same 20 seconds with no flight keys. Save
   the replay as a new name, `bdg-check`. Quit `Mig.exe`.
3. Play `bdg-check` in `wmig.exe` with the logger:

```bat
set MA_FLIGHTLOG=1
set MA_FLIGHTLOG_PATH=C:\temp\mig-parity\bdg.csv
wmig.exe
```

4. Run `wmig.exe` live once more, same mission, same 20 seconds, no
   flight keys:

```bat
set MA_FLIGHTLOG=1
set MA_FLIGHTLOG_PATH=C:\temp\mig-parity\wmig.csv
set MA_SKILL_SPREAD=0
wmig.exe
```

5. Compare `bdg.csv` and `wmig.csv` the same way, player rows, aligned
   on `t_s`.

What a difference is allowed to mean:

- **A few centimetres, one angle step.** Replay block framing and the
  one-tick lead-in. Not a flight-model change.
- **A growing split in altitude, speed, or Mach from the first
  seconds.** The two sims are not integrating the same aircraft. On
  this build the first places to look are the switches still on by
  default (fatigue, the MiG gun fix, engine seize) and BDG's own
  flight-model patches, which this tree does not contain. Mach bands,
  the hero doctrine, Shaw, and AI hunt are already Rowan unless you
  set their opt-in variables.
- **The same path, then a sudden manoeuvre change.** Autopilot and
  spotting, not the wing. Visibility, lookout, GCI, and the skill
  spread are on in this build. `MA_SKILL_SPREAD=0` removes only the
  last of those.
- **`frametime_cs` other than 2.** The log is not a 20 ms tape. Do not
  compare that run. Do not set `MA_SIM_TICK_MS`.

`MA_FLIGHTLOG=all` adds every aircraft. Use it only after the player
rows match or diverge; a 16-ship log is 800 rows a second.

## If playback does not round-trip

Sample `Mig.exe` in memory. This gives spot checks, not a 50 Hz tape,
unless a breakpoint is planted on the move loop, and a breakpoint that
deep is a reverse-engineering session. BDG moves code. The field
offsets are worth trying because BDG is a patch, not a rebuild, so
`AirStruc` is usually the same shape. If a read lands on nonsense
(altitude off by orders of magnitude while the jet is on the runway),
the layout differs and the sample is void.

1. Note the offsets from the `[flightlog]` line.
2. Attach x64dbg, or Cheat Engine, to `Mig.exe` after the 3D view is
   up. Pause the process.
3. Find the player aircraft. Search for the altitude you can see, in
   centimetres (`World.Y`). Confirm the hit by reading `vel` at the
   printed offset from the same base: it should be in the same range
   as `speed_mps / 0.1` from a `wmig` row at a similar moment.
4. Read `hdg`, `pitch`, and `roll` as signed 16-bit words at their
   offsets. Compare those integers to `hdg_raw`, `pitch_raw`, and
   `roll_raw`.
5. Take several pauses (still on the runway, rotated, established in
   the climb). One sample cannot separate a bad offset from a real
   difference.

There is no supported way to make `Mig.exe` emit the CSV itself.
