# Behavior changes in the sim-museum linux-port

This note records every gameplay, physics, and AI change the linux-port author made. The running default is the **enhanced** preset: the fork's on-by-default physics and AI, including the Mach bands, the ACL hero doctrine, the Shaw layer, and AI hunt. **classic** turns every one of those deviations off, including the bug fixes, so a flight can be compared with Rowan 1.23. Set `MA_PRESET=classic` or `MA_PRESET=enhanced`, or put `preset=classic` in `ma.cfg`. An `MA_*` variable that is already set wins over the preset. `0`, `off`, `false`, or `no` on a `MA_NO_*` or `MA_*_ROWAN` flag leaves that feature on.

The author is the GitHub user `sim-museum` (committer name `curator`). Commit messages refer to the product owner as "PO". Many commits are `Co-Authored-By: Claude Opus 4.5`. The work lives on `github.com/sim-museum/mig_src`, branch `linux-port`.

Hashes in the tables below are the commits in **this** repository. Importing the port dropped the retail binaries, and `git filter-repo` rewrote every SHA. The commit message and the author date are unchanged, so the same commit can be found on `sim-museum/mig_src` by its subject. Three physics commits were also matched to the public SHAs (same message, same timestamp):

| This repo | Public `linux-port` SHA | Subject |
| --- | --- | --- |
| `57666b9` | `21fe4c1c5321c877aec5226edbebfaa7036382c7` | MiG-15 Mach band |
| `ecc580c` | `23c30ed033412fde45cb73ed5a4913ab029aeb5c` | F-86E Mach band (later replaced) |
| `278b6eb` | `93dc772cf995223ceac905013b3f5bb235c1f340` | F-86E full control (8 / 9) |

A search of issues and pull requests on `sim-museum/mig_src` returned nothing. The repository's issue tracker is not the design record for these changes. No discussion thread was found that adds a rationale beyond the commit message and the comment next to the switch. Where a commit body or a comment does not say why, this note says so.

`MControlLoss0` is the Mach number at which control power starts to fall. `MControlLoss1` is the Mach number at which it has reached the floor. The same scalar, `MControlPower`, multiplies every control surface.

The 20 ms / 50 Hz sim tick is not one of these changes. The port's timer had been running the sim about four times too fast; pacing it back to 20 ms restores Rowan's `timeSetEvent` rate. Do not set `MA_SIM_TICK_MS`.

Rendering, UI, input, and network switches are left out. There are several hundred `MA_*` variables, and most of them only trace, draw, or speak.

## Presets

Startup prints `[preset]` lines to stderr: the preset name, where it came from, and every switch below with the value that won (`env` if you set it, `preset` otherwise).

| Preset | What it selects |
| --- | --- |
| `enhanced` | The author's on-by-default set. Mach bands 8/9 and 0.86/0.96, ACL hero, Shaw (and its BFM and Sabre-period rules), AI hunt, and every row below that the fork left on. |
| `classic` | Rowan. Every row below is the Rowan column, including the bug fixes. This is the parity baseline in `docs/PARITY.md`. |

`MA_PRESET` wins over `ma.cfg`. The file is `MA_CONFIG` if that is set, otherwise `$BOB_GAME_DIR/ma.cfg`, otherwise `ma.cfg` in the current directory. A line `preset=classic` or `preset=enhanced` is enough. No preset and no variable means enhanced.

`MA_SHAW_STEER`, `MA_SABRE_BNZ`, `MA_MIG_SLASH`, `MA_SABRE_CLIMB`, `MA_SABRE_FAR_YOYO`, and `MA_ACL_PANIC` stay unset in both presets. `MA_SIM_TICK_MS` is never written. Leave it unset.

`MA_AI_HUNT` does nothing while `MA_NO_AI_ZEROINIT` is active. Classic sets that flag, so a hunt override under classic also needs `MA_NO_AI_ZEROINIT=0`.

## Summary

Enhanced is the default. Classic forces the Rowan column.

| Change | Rowan | Fork | Switch | Enhanced | Known risks |
| --- | --- | --- | --- | --- | --- |
| F-86E Mach fade | 0.85 / 0.97 | 8 / 9 (no fade) | `MA_F86E_ALLFLYING_MACH=1` | Fork | Same-day revert of a 0.90–1.05 fade (`ecc580c` then `278b6eb`). 8/9 is a sentinel, and one scalar clears every surface. |
| MiG-15 Mach fade | 0.3 / 0.9 | 0.86 / 0.96 | `MA_MIG15_PLACARD_MACH=1` | Fork | 0.86/0.96 are the author's ends, not a quoted table. |
| ACL hero doctrine | Rowan's picker | `ma_period1` for every fighter | `MA_ACL_HERO=on` | Fork | Replaces manoeuvre choice. Weights are census-tuned. The check cited is one quick mission. |
| Shaw / BFM / Sabre period | Rowan chooses | Shaw layer | `MA_SHAW=1` | Fork | Later commits flipped individual rules after census. BFM and the period rules ride along unless `MA_NO_SHAW_BFM` / `MA_NO_SABRE_PERIOD`. |
| AI hunt | Zeros | `BANDITANYWHERE`; UN attack-anything; MiGs split-force | `MA_AI_HUNT=1` | Fork | The enums are not from a manual. Ignored when `MA_NO_AI_ZEROINIT` is active. |
| Uninitialised AI fields | Win32 pages were zero; the port's heap is junk | Explicit zeros | `MA_NO_AI_ZEROINIT=1` restores junk | Zeros | Classic turns this off on purpose, so aggression can be heap noise. |
| Pilot fatigue | None | G, stick force, adverse yaw | `MA_NO_FATIGUE=1` | On | Coefficients were refit after the census cut MiG kills 9 to 4 and tired MiGs flew into the ground. |
| Theory of mind | None | Model of the visible bandit | `MA_NO_TOM=1` | On | Rates are the author's, ported from another title. Stays off when fatigue is off. |
| AI line of sight | Tracks through cover | Drops a hidden bogey | `MA_NO_AI_VIS=1` | On | The first commit missed shape `CMIG15` until `f0f0394`. Grace times are chosen. |
| Terrain masking | None | Sample every 300 m | `MA_NO_TERRAIN_LOS=1` | On | Unloaded ground reads as sea level, so missing terrain never hides anyone. |
| MiG cage and rear view | Full view | Bars and a blocked rear sector | `MA_NO_VIS_MIGCAGE=1`, `MA_NO_VIS_MIGREAR=1` | On | One comment still says the cage is opt-in. Rear view swung a census from 7:13 to 0:25. |
| Red GCI | Spotting only | Radar points Red at bombers and fighter-bombers | `MA_NO_GCI=1` | On | Sabres are never reported. That filter is the author's. |
| Sabre lookout | Up to 20 s committed | Re-scan on a skill timer | `MA_NO_SABRE_LOOKOUT=1` | On | The first cut dropped Sabre lead-aim frames from 623 to 29. Timers were then revised. |
| Mutual support | No break call | Wingman warns a partner | `MA_NO_SUPPORT=1` | On | Reach of 3-12 km is chosen. No manual citation. |
| Awareness at first hit | None | A hit wakes the pilot | `MA_NO_AWARE=1` | On | The reaction size is the author's. The commit record beyond PO 10-31 is thin. |
| Inner world | Morale only | Fear, character, firefighter | `MA_NO_INNER=1` | On | Exists so later systems have a number to read. Panic that uses it stays opt-in. |
| MiG head-on cannon | Offset, no shot | Fire 1.1-0.5 km, line up from 2.5 km | `MA_NO_HEADON_GUNS=1` | On | Distances are the author's. The first aim sat 6-7 degrees low and was revised. Three fights in the trace. |
| Engine seize | Damage never grows | +0.7/s, seized in ~2 min | `MA_NO_ENGINE_SEIZE=1` | On | 0.7/s and two minutes are not from a manual. The player's engine seizes too. |
| AircraftDamaged | Stub, always false | True at heavy smoke or seized | `MA_NO_AC_DAMAGED=1` | On | Only the engine counts. It wakes every Rowan reaction that reads the stub. |
| Dead-stick bail | Glides | Bail below ~600 m | `MA_NO_DEADSTICK_BAIL=1` | On | ~600 m is the author's. The comment is the whole rationale. |
| Strike bingo RTB | Radio only | Package goes home when every fighter is at bingo | `MA_NO_BDG_BINGO=1` | On | "All fighters" is the author's restatement of a BDG patch note. |
| Bingo tick | FuelShort only at SELECT | Calls it every 10 s | `MA_NO_BINGO_TICK=1` | On | The 10 s period can pull a pilot out of a long manoeuvre. |
| NR-23 rate | 10 cs, 600 rds/min | 7 cs, ~857 rds/min | `MA_NR23_ROWAN=1` | Fork | 7 cs is the frame step nearest 850, not 850 itself. |
| AI ammunition | One round per burst | Spend the virtual-gun count | `MA_AI_AMMO_ROWAN=1` | Fork | The first magazine attempt (one round per shell) was wrong and replaced. |
| MiG virtual guns | Each stream counted as 4 | N-37 = 1, NR-23 = 2 | `MA_NO_GUNFIX=1` | Fork | Damage moved a long way in the census (0.61 vs 0.27). It corrects a double count. |
| Quick-mission skill | One skill per flight | MiG flight-0..5; UN flight-3..+3 | `MA_SKILL_SPREAD=0` | Spread on | The UN table is chosen so the mean stays put. The sequence is fixed, not random. |
| Padlock line of sight | Holds through terrain | Releases when blocked | `MA_NO_PADLOCK_LOS=1` | On | The first edit landed in a file that is not compiled. |
| BDG padlock enemy | Rowan's padlock target | Prefer an enemy | `MA_NO_BDG_PCENEMY=1` | On | A BDG view rule. It changes what the player tracks, not the flight model. |
| Group disengage | Order on the leader only | Every AI aircraft drops its target | `MA_NO_GROUP_DISENGAGE=1` | On | The 60 s hold that stops an immediate re-acquire is the author's addition. |

## 1. F-86E Mach band

**Rowan.** `Dt_f86e.cpp` sets `MControlLoss0 = 0.85`, `MControlLoss1 = 0.97`.

**Fork.** `8.0 / 9.0`. Those numbers are never reached in flight, so control power does not fade. An intermediate commit (`ecc580c`, public `23c30ed`) had used full control to Mach 0.90, about 56% at Mach 1.0, and a floor at 1.05. The next commit threw that fade away.

**Switch.** `MA_F86E_ALLFLYING_MACH=1` selects 8 / 9. Unset is Rowan. (The fork's own switch was the inverse, `MA_F86E_ROWAN_MACH=1`.)

**Preset.** Enhanced uses 8 / 9. Classic uses 0.85 / 0.97.

**Why.** `278b6eb` (public `93dc772`), "MACH-1: the F-86E keeps full control at any speed (PO 11-07)", and the comment still in `Dt_f86e.cpp`. The author says Rowan's 0.85 / 0.97 is the F-86A "stick freeze": pitch control lost near Mach 0.86 because the shock sat on a conventional elevator hinge. The F-86E is the first production all-flying tail, hydraulic and irreversible, in Korea in 1951. The comment cites the phrase "The Tail That Won MiG Alley", the XP-86 going past Mach 1 "with quite satisfactory controllability", and PO 11-07. The 0.90 fade is called "a simulator's F-86F figure for wing heaviness — the weakest source, dropped." Because `MControlPower` scales every surface at once, the author treats Rowan's own 8 / 9 sentinel (the value Rowan used for types with no Mach loss) as the historical setting.

**Assessment.** Historical-accuracy intent, over-reached. The sources the author cites say the flying tail cured the A-model elevator freeze. They do not say the E had no compressibility effect on any axis at any speed. 8 / 9 is a switch, not a measured band. The earlier 0.90–1.05 band was the author being more cautious, and the PO then asked for no fade at all.

## 2. MiG-15 Mach band

**Rowan.** `Dt_mig15.cpp` sets `MControlLoss0 = 0.3`, `MControlLoss1 = 0.9`. The author's commit says that starts the fade at Mach 0.3: 75% power at 0.6, 31% at 0.8.

**Fork.** `0.86 / 0.96`. Full control until 0.86, floor by 0.96.

**Switch.** `MA_MIG15_PLACARD_MACH=1` selects 0.86 / 0.96. Unset is Rowan. (The fork's switch was `MA_MIG15_ROWAN_MACH=1`.)

**Preset.** Enhanced uses 0.86 / 0.96. Classic uses 0.3 / 0.9.

**Why.** `57666b9` (public `21fe4c1c`), "MACH-1: the MiG-15's Mach control band from the record (PO: \"use what is historically accurate\")", and the comment in `Dt_mig15.cpp`. The author cites: MiG-15bis placard Mach 0.92, with a warning light and later automatic airbrakes; wing drop around 0.85–0.93; 1953 US evaluation, heavy buffet above 0.92 and pitch-up near 0.95; Yeager reaching 0.94–0.98 only in a near-vertical dive, and then losing elevator and roll. The comment says the MiG had no all-flying tail. The F-86E was left alone in that same commit and changed the same day (section 1).

The commit message names the Chuck Yeager Foundation, a Kadena history page, and Yeager's own account. It does not quote a flight-manual table that says "full control to 0.86, none by 0.96." Those two endpoints are the author's reading of the placard and the buffet band.

**Assessment.** Historical-accuracy fix. Rowan's fade from Mach 0.3 is not in the sources the author cites, and it takes most of the control away before the real buffet. The 0.86 / 0.96 ends are a reasonable compression of the placard and the test reports, and they are still the author's numbers.

## 3. ACL "hero" doctrine

**Rowan.** `SelectNextEngageManoeuvre` in `Acmman.cpp` picks the manoeuvre.

**Fork.** If the ACL hero switch is on, `ma_acl_hero_fly` replaces that choice with a compiled-in copy of `ma_period1.acl` (`SRC/H/MA_ACL_HERO.H`): doctrine `hero` for UN fighters and `hero_red` for MiGs. Mode 4 applies it to every fighter. Bombers (`AEROBATIC_LOW`) stay on Rowan. `MA_ACL_HERO=<file>:<doctrine>` loads a file instead. `MA_ACL_HERO_ID` can limit it to the player's seat, one id, UN, or Red. `MA_ACL_MIN_SKILL` can require a skill floor.

**Switch.** `MA_ACL_HERO=on` (also `builtin` or `1`). Unset, `off`, or `0` is Rowan.

**Preset.** Enhanced turns the doctrine on. Classic leaves it off.

**Why.** `c46853a` (2026-11-03), "ACL hero: sabre_ma14 is the default for every UN AI fighter (PO 11-03)". The comment in `Acmman.cpp` records a later widening: "mode 4 = all: Shaw flies both sides (PO 11-04)". `MA_ACL_HERO.H` cites a Yalu rules-of-engagement limit, a Soviet Pyongyang–Wonsan limit, Shaw p.227, and the Soviet *gruppa prikrytiya*. Geography is taken from map UIDs. A crosser trait is stored per pilot. The commit says a quick-mission check (QM 4, skill 12, start 5) matched the old explicit opt-in: 2:0, same lost and shoot traces.

No issue or pull request records a review of this. The rationale is the PO quotes in the commit and the citations in the header.

**Assessment.** Historical intent, implemented as a replacement AI. The geography and the pair structure are argued from period practice. The manoeuvre weights are the author's doctrine file, tuned in a long census (`MA-KILL-RATIO-1` and the later ACL commits), not a transcription of a manual.

## 4. Shaw picture, BFM, and the Sabre period

**Rowan.** The same manoeuvre picker as section 3. No Shaw picture.

**Fork.** `ma_shaw_on()` in `Acmsimpl.cpp` gates a layer ported from the author's Battle of Britain work and from Robert L. Shaw, *Fighter Combat: Tactics and Maneuvering* (Naval Institute Press, 1985). When the master switch is on:

- `ma_shaw_bfm_on()` defaults on. `MA_NO_SHAW_BFM=1` hands the choice back to Rowan. `ma_shaw_bfm()` returns −1 ("Rowan decides") unless Shaw is on, BFM is on, and the pilot is a hero, or the Sabre-period rules apply, or the MiG-period rules apply, or the jet-versus-prop rule applies.
- `ma_sabre_period()` defaults on inside Shaw. Comments cite Shaw p.209 and Korean Sabre practice: stay fast, bounce, drag the MiG down. `MA_NO_SABRE_PERIOD=1` turns the period rules off. `MA_SABRE_PERIOD_ACE=1` limits them to aces. `MA_SABRE_PERIOD_SHARE=1` restores skill shares. `MA_SABRE_CLIMB=1` restores the old nose-high climb. `MA_SABRE_FAR_YOYO=1` restores a far yo-yo. The comment cites a census of `CLIMBATSUSTAINEDTURNSPEED` at 24–74% of the fight.
- Comments also cite Shaw ch.1 (visual acquisition near 6 km), ch.2 p.49 (Thyng), ch.4 (energy versus angles), ch.7 (the singleton), p.92, p.227; Ian Anderson, "Dogfighting"; the MiG Alley manual `MigAlley/DOC`, "MiG15 vs F86 Sabre", pp.49–53; and a community strategy guide.
- `ma_shaw_steer_on()` is opt-in (`MA_SHAW_STEER=1`). `0c80cfa` says the Battle of Britain census did not show steering helping, so it stays off.
- `ma_mig_period()` is opt-in (`MA_MIG_PERIOD=1`), marked WIP. `ma_jet_prop()` is opt-in (`MA_JET_PROP=1`). `ma_sabre_blink()` is opt-in (`MA_SABRE_BLINK=1`).

**Switch.** `MA_SHAW=1`, and not `MA_NO_SHAW`. The fork's default was on unless `MA_NO_SHAW=1`.

**Preset.** Enhanced turns Shaw on, so BFM and the Sabre period run unless their own opt-outs are set. Classic sets `MA_NO_SHAW_BFM` and `MA_NO_SABRE_PERIOD`.

**Why.** The layer was built across many commits, not one. The choice itself is `3aa8c6a` (2026-10-21), "SHAW-BFM-1: Shaw, not Rowan, chooses hero pilots' manoeuvres (port of bob)", and `f92afc1`, "SHAW-BFM-1: hero Sabre v MiG-15 doctrine from MigAlley/DOC; the Sabre pilot never tires". Later census commits revise individual rules (for example `71fcbe7`, the hero MiG's offensive fallback becomes the tracking turn). `bd682ae` (2026-11-04) is "Shaw (ACL) flies to each pilot's skill; per-pilot QM skill; period constraints; fog of war".

**Assessment.** Historical intent, a new AI. Shaw is a real tactics book and the page cites are specific, but the code is the author's encoding of those pages plus kill-ratio experiments. Turning the whole layer on changes who wins fights. It is not a bug fix of a Rowan formula.

## 5. AI hunt

**Rowan.** At aircraft creation the aggression, threat, and first-tactic fields are not given hunt orders. On a real Win32 run they were zero because fresh pages were zero (see section 6). Nothing then set fighters to search the whole map.

**Fork.** `Persons3.cpp` sets fighters to `BANDITANYWHERE`. UN fighters get `AL_ATTACKANYTHING`. MiGs get `AL_SPLITFORCE`, except an ace or a hero, who gets `AL_ATTACKANYTHING`.

**Switch.** `MA_AI_HUNT=1`, and not `MA_NO_AI_HUNT`, and not `MA_NO_AI_ZEROINIT`. The fork's default was on, with `MA_NO_AI_HUNT=1` as the opt-out.

**Preset.** Enhanced turns hunt on. Classic leaves it off. Hunt is ignored while `MA_NO_AI_ZEROINIT` is active.

**Why.** `b6e64c6` (2026-10-31), "PO 10-31 historical AI defaults and skill mix: fighters start BANDITANYWHERE; UN AL_ATTACKANYTHING, MiG AL_SPLITFORCE (Ace/Hero AL_ATTACKANYTHING)". The comment says the PO asked "what is most historically accurate?" and then "yes, use that". It points at `bb82747` for the zero-init interaction. No manual is cited for these particular enum values.

**Assessment.** Historical intent, chosen enums. "MiGs were vectored and Sabres were on the hunt" is a fair description of the war. Mapping that onto `BANDITANYWHERE` and `AL_ATTACKANYTHING` is a design choice, and it changes when fights start. Left off so Rowan remains the default.

## 6. Uninitialised AI fields

**Rowan / Win32.** `new AirStruc` has no constructor for `aggressionlevel`, `threatlevel`, or `firsttactic`. Win32 handed out zeroed pages, so they read as zero. The linux heap does not.

**Fork.** `Persons3.cpp` writes `aggressionlevel = 0`, `threatlevel = 0`, `firsttactic = TACTIC_NULL` at creation. The comment says that without this, Blue aircraft held junk levels (45..255) and junk first tactics, which `SPOTTED` and `ACMMAN` then read.

**Switch.** `MA_NO_AI_ZEROINIT=1` leaves the junk in place.

**Preset.** Enhanced zeros the fields. Classic sets `MA_NO_AI_ZEROINIT`, which also blocks hunt.

**Why.** `87e8203` (2026-10-31), "MA-QM-AL-UNINIT: zero the AI aggression/threat/first-tactic fields at aircraft creation". The comment is the rationale. No historical source. The same commit introduced `MA_MIG_SLASH` as opt-in; that slash attack stays off unless the variable is set.

**Assessment.** Bug fix. The interesting behavior is the hunt in section 5, which stays off.

## 7. Pilot fatigue

**Rowan.** No pilot-strength model. AI pulls whatever the manoeuvre asks.

**Fork.** `ma_fatigue_on()` in `Acmsimpl.cpp`. Fatigue `F` from 0 to 1 grows with sustained G and with the share of the pilot's strength on the stick. Aileron force is modelled as `k * (IAS / 400 mph)^2`. The comment's coefficients: F-86 `k = 0.15` (hydraulic boost), MiG-15 `k = 1.3`, MiG-15bis `k = 1.0` (aileron booster, heavy unboosted elevator), everyone else `1.0`. MiGs also pay rudder work against adverse yaw while rolling. Tired means less stick force and a lower G tolerance: base 5.4 G, F-86 plus 1 G for the G-suit, minus 0.8 G times `(tiring − 1)`, minus `F`. A fresh pilot may pull 1.5 G more for a short tracking pull. In `MANOEUVRE_LOWALT` the limits stand aside so a tired MiG can still pull out. The player never tires. Each pilot's `tiring` rate is a hash of his id, 0.8..1.25.

**Switch.** `MA_NO_FATIGUE=1` turns fatigue off, and theory of mind with it.

**Preset.** Enhanced leaves fatigue on. Classic sets `MA_NO_FATIGUE`.

**Why.** `4012347` added it opt-in (`MA_AI_FATIGUE=1`). `19998b3` (2026-10-17), "PILOT-MODEL-1 49c/49d: MA fatigue on by default (PO 10-17 opt-out), theory of mind ported from BoB", records the PO line "make the ma improvements (fatigue, theory of mind) opt-out". The comment quotes the PO: the MiG-15 is much more tiring than the F-86's hydraulic controls, and "in a mig15, you're always fighting the wicked handling, e.g. adverse yaw". It cites Shaw on boosted ailerons and Shaw p.377 (~5 G sustained, a G-suit adds ~1 G, USAF Sabre pilots wore them in Korea). The model is ported from the author's Battle of Britain code (`MOVEALL.CPP`).

Later census commits changed the model because the first version wrecked MiG kills. `801432a`: the sustained-G cap cut MiG kills from 9 to 4 in a four-seed quick mission, so a short extra 1.5 G was added. `8b76570`: tired MiGs flew into the ground in the low-altitude pull-out (QM 9: 6 MiGs lost, all in `LOWALT`, against 1 with fatigue off), so the emergency pull-out ignores the cap.

**Assessment.** Historical-accuracy model with author coefficients. Boosted Sabre controls, an unboosted MiG elevator, and a G-suit are real. The constants 0.15, 1.3, 5.4, and the 1.5 G burst are the author's, fitted so the census still produced fights. It is on because the PO asked for opt-out, and this port has not reversed that.

## 8. Theory of mind

**Rowan.** No per-bandit memory.

**Fork.** `ma_tom_on()` in `Acmsimpl.cpp`. Each AI pilot stores, for the bandit he can see: time in contact, the bandit's turn rate against his own when both pull hard, and roll crispness (peak roll rate now against his fresh rate). Skill scales how fast the model sharpens: novice 0.4, regular 0.7, veteran 0.85, ace 1.0. `SelectNextEngageManoeuvre` uses it: he fights like a better pilot against a bandit he has learned, presses a tiring one, and drops a defence that keeps failing. It does not read the bandit's internal state.

**Switch.** `MA_NO_TOM=1`. It also stays off when fatigue is off, because `ma_tom_on()` requires `ma_fatigue_on()`.

**Preset.** Enhanced leaves this on. Classic turns it off.

**Why.** Same commit as fatigue, `19998b3`. The comment says it was ported from Battle of Britain `bdg_tom_*`, and cites Shaw p.180 for angular gains per turn. The PO line is the same opt-out sentence as section 7. No Korean after-action report is cited for "drop a defence that keeps failing."

**Assessment.** Taste. The visibility limit (he only knows what he can see) is a fair simulation rule. The learning rates and the effect on manoeuvre choice are the author's, carried over from another title.

## 9. Seeing, and not tracking what is hidden

These five switches are all on. Each removes a case where Rowan let an AI pilot act on a target he could not see, or where the author added a period cockpit limit.

### AI line of sight

**Rowan.** Spotting is range and aspect. Once a pilot is in combat he reads the target's true position every frame. `ai.unfriendly` is kept; a 1 Aug 2000 change that cleared it mid-combat was dead-coded (comment: "CSB 1Aug00").

**Fork.** `ma_ai_sees` in `Msgai.cpp`. If the line of sight stays blocked longer than a grace period (1 s novice .. 3 s hero, sim time), the pilot flies `MANOEUVRE_LOOKROUND` until he sees it again, then chooses afresh. The player's jet is exempt. `ai.unfriendly` is still kept.

**Switch.** `MA_NO_AI_VIS=1`.

**Why.** `d370a9d` (2026-10-28), "AI-VIS-1: AI pilots never spot or keep tracking a bogie they cannot see (port of bob 5d6cf14)". The comment's example: a MiG followed the player south for 10 minutes while he hugged the ground behind hills. `f0f0394` fixed a follow-on bug: the census MiG is shape `CMIG15` (289), so the vision rule never applied until that shape was mapped to `MIG15`.

**Assessment.** Bug fix.

### Terrain masking

**Rowan.** No terrain test on the sight line.

**Fork.** Sample the ground every 300 m (4 to 64 samples). The last 250 m at each end is skipped so a jet on the deck is not hidden by its own patch. Unloaded ground reads 0 (sea level), so missing data never hides anyone.

**Switch.** `MA_NO_TERRAIN_LOS=1`.

**Why.** The comment above the sampler in `Msgai.cpp` is the rationale (the same hill-hugging example). No separate "why" beyond that comment was fetched. No manual is cited.

**Assessment.** Bug fix.

### MiG cage and rear view

**Rowan.** A MiG pilot's spotting does not know about the headrest or the windscreen bars.

**Fork.** Rear sector blocked (`MA_NO_VIS_MIGREAR=1` turns that off). The comment records a census swing, kr20 on at 7:13 versus kr21 off at 0:25, 32 fights, same binary. Forward cage: two or more aircraft within 45 degrees of the nose and 3 km, and one of them is treated as hidden behind a bar. One aircraft ahead can be seen by moving the head. A 1–3 s grace still applies. `MA_NO_VIS_MIGCAGE=1` turns the cage off. An older comment in the same function still says "Opt-in `MA_VIS_MIGCAGE=1`"; the code that runs is the opt-out, and the inline note says "PO 10-30: on by default".

**Why.** `187eca8` introduced the cage as opt-in. `9c58bc9` (2026-10-31), "PO 10-31 defaults: MiG cage, inner world, padlock line of sight; NR-23 at ~850 rds/min; awareness at first hit", turned it on. The PO line in the comment: "the MiG's forward view is also compromised when there are multiple aircraft in the forward quadrant. It's like looking through a cage with very thick bars."

**Assessment.** Historical-accuracy fix for the cockpit, with a threshold (45 degrees, 3 km, two aircraft) the author chose. The rear-view rule moved the kill ratio a long way in the author's own census, so it is also a balance change.

### Red GCI

**Rowan.** A flight with no target has to spot one.

**Fork.** A Red flight with no target is told where UN strike aircraft are (class below fighter: B-29, B-26, F-80, F-84). Sabres are not reported. The player's own spotting is unchanged.

**Switch.** `MA_NO_GCI=1`.

**Why.** `654068f`, "MA-CENSUS-STRIKE-1: Red flights without a target are told by ground radar where the UN strike aircraft are". The comment: PO 10-31, Red flights were radar-directed scrambles, and without this the QM 8 top cover never spotted B-29s 4 km below.

**Assessment.** Historical intent (MiGs were GCI-directed onto bombers) and a mission fix. The filter "report bombers and fighter-bombers, never Sabres" is the author's rule for that mission.

### Sabre lookout

**Rowan.** A pilot commits to a manoeuvre for up to 20 s and watches his current target.

**Fork.** An AI Sabre, on a skill timer (hero 0.5 s, ace 1, veteran 2, regular 3, poor 5, novice 8), checks each MiG he can see. If the most dangerous one is within 6 s of a gun solution (nose within 30 degrees, close to 700 m at the present closure; 2 s if he himself is on a shot), he decides again. A MiG within 60 degrees of his nose is ignored, because the first version of this broke Sabre attacks: lead-aim frames fell from 623 to 29. He also re-decides when he is below 150 m/s in the climb with a MiG in sight. MiGs are unchanged. What he does next is still Shaw, the period layer, or Rowan.

**Switch.** `MA_NO_SABRE_LOOKOUT=1`.

**Why.** `d8d4e16` (2026-10-29), "MA-SABRE-SA-1: AI Sabre pilots keep a lookout during any manoeuvre". The comment quotes PO 10-29: "improve the sabre pilot's situational awareness. Don't just blindly apply rules." The census example is `CLIMBATSUSTAINEDTURNSPEED`, 12–39% of the fight, and the player's seat shot down in it at 86 m/s.

**Assessment.** Taste, driven by a measured failure. A lookout is historically right. The timers and the 6 s / 60 degree gates are the author's, revised once because the first cut stopped Sabres shooting.

### Support, awareness, inner world

**Mutual support.** `ma_ai_support` in `Msgai.cpp`. A regular-or-better pilot who is not himself about to be shot warns a partner who has a bandit on his tail, inside a skill-scaled reach (3 km at regular, up to 12 km at hero). `MA_NO_SUPPORT=1` turns it off. `8575321` (2026-11-01), "MA-AI-AWARE-1 s2: mutual support — an unaware pilot with a bandit on his tail is warned". No manual citation in the commit subject. **Taste.**

**Awareness.** `MA_NO_AWARE=1` turns off a reaction at the first hit. `9c58bc9` lists "awareness at first hit" among the PO 10-31 defaults. The comment at the flag says the PO turned it on. A full commit body for the reaction itself was not pulled past that subject. **Bug / taste:** Rowan did not wake a pilot who had just been hit; the size of the reaction is the author's.

**Inner world.** `ma_inner_tick`. Fear, a character drawn for `CHAR_MRAVERAGE` from the pilot id, and a "firefighter" state that suppresses break calls. `MA_NO_INNER=1` turns it off. The comment says "PO 10-31: on by default". `187eca8` says hits have to reach the pilot's fear because `AircraftDamaged` was a stub, and the firefighter needs fear before the loss. Panic (freeze, panic break, eject) is a later opt-in, `5395eb2`, and stays off. **Taste.** The fear value exists so other author systems have something to read. It is not a Rowan morale change by itself, but it is on, and other on-by-default systems consult it.

## 10. MiG head-on cannon

**Rowan.** The head-on offset sets up a lead turn. It does not fire.

**Fork.** A MiG (`MIG15` or `CMIG15`) that meets its target head-on between 2500 m and 500 m points the gun line at the lead (AoA added on top of the flight path) and `AutoShoot` may fire inside 1100 m. Inside 500 m, Rowan's offset and the pass resume.

**Switch.** `MA_NO_HEADON_GUNS=1` in both `Acmai.cpp` and `Acmsimpl.cpp`.

**Preset.** Enhanced leaves this on. Classic turns it off.

**Why.** `fa639b9` added it opt-in. `4c9646e` (2026-11-01), "MA-AI-HEADON-1 s2: MiGs take the head-on cannon shot (default on)". The comment quotes PO 11-01: "why didn't the migs shoot in the initial head-on merge?" A trace of three fights found 527 MiG head-on frames, none inside 400 m, and zero shots. It cites Shaw ch.1: in a head-on guns pass "the best defense ... may be to fire first", and chicken "is probably not advisable if the opponent has a more lethal gun system." The comment's argument for the MiG taking the shot is the 37 mm plus two 23 mm against the Sabre's .50 calibre guns. An earlier aim pointed the flight path at the target and sat 6–7 degrees low; s2 aims the gun line.

**Assessment.** Bug fix plus a historical argument. Zero shots in 527 head-on frames is a hole in Rowan's merge. The 2500 / 1100 / 500 m window is the author's, justified by Shaw's "fire first" and by the MiG's heavier guns, not by a gunnery table.

## 11. Engine damage that grows

### Seize

**Rowan.** Engine damage is set by hits and does not grow. An engine at `BS_DAMLV2` (heavy smoke, fire light) ran indefinitely at the ~47% thrust cap.

**Fork.** From `BS_DAMLV2`, damage increases by 0.7 per second. 170 reaches `BS_DEAD` (seized) in about two minutes. Worse hits get there sooner. Deterministic, no random roll. Every aircraft, including the player's.

**Switch.** `MA_NO_ENGINE_SEIZE=1`.

**Preset.** Enhanced leaves this on. Classic turns it off.

**Why.** `5a67b4a` (2026-11-01), "MA-ENGINE-SEIZE-1: a heavily smoking engine seizes within ~2 min". The comment quotes PO 11-01: "if a mig is smoking heavily, its engine should lock up within minutes at the most. Right now smoking migs just fly and fly as if nothing were wrong." No maintenance manual is cited for 0.7 per second or for two minutes. "Within minutes" is the PO's bound; two minutes is the author's choice inside it.

**Assessment.** Realism fix with a chosen time constant. Rowan never modelled progressive failure. The direction matches the PO's complaint. The stopwatch does not.

### `AircraftDamaged()`

**Rowan.** The function is stubbed to `FALSE` (`//DeadCode RJS 21Apr99` sits above the stub). Disengage, go home, "don't pick a new bogey", and "send the cripple home" never see a damaged aircraft.

**Fork.** Returns true when `ENGINELEFTIN >= BS_DAMLV2` (heavy smoke or seized).

**Switch.** `MA_NO_AC_DAMAGED=1`.

**Why.** `a3e0232` (2026-11-01), "MA-ENGINE-SEIZE-1 s2: damaged aircraft break off and go home; a dead engine low down bails out". The comment: PO 11-01, smoking MiGs flew on for 10 minutes, and the stub meant Rowan's own damage reactions never ran.

**Assessment.** Bug fix. It turns Rowan's existing reactions back on at a damage level the author picked (`BS_DAMLV2`), which is the same level the seize timer starts from.

### Dead-stick bail

**Rowan.** A seized aircraft glides.

**Fork.** In combat, below about 600 m above the ground, a seized engine (`ENGINELEFTIN == BS_DEAD`) selects Rowan's `MANOEUVRE_BAILOUT`.

**Switch.** `MA_NO_DEADSTICK_BAIL=1`.

**Why.** The comment in `Msgai.cpp` is the whole rationale, tied to the seize follow-up. No altitude from a manual. The ~600 m figure is the author's.

**Assessment.** Taste, hung on the seize. Using Rowan's bailout manoeuvre is consistent. The altitude is not documented.

## 12. Fuel and going home

### Strike package at bingo

**Rowan.** At bingo the AI leader radios. The Rendezvous reply under that call is an empty stub, so a strike package keeps attacking until it is dry.

**Fork.** `Automove.cpp`. When every fighter in the leader's flights is short of fuel (the same `AEROBATIC_LOW` exclusion as `FuelShort`) and the route still has a Target waypoint, the group goes to its Regroup waypoint on `AUTO_FOLLOWWP`, the same steps as the player's own regroup order.

**Switch.** `MA_NO_BDG_BINGO=1`.

**Preset.** Enhanced leaves this on. Classic turns it off.

**Why.** `86f8b33` (2026-10-15), "BDG bingo RTB: an AI strike group whose fighters are all at bingo regroups and goes home". The comment calls it BDG 0.85F "Fighter-Bombers not returning to base" (`PATCH-PORT-1`). BDG is the community patch the player is expected to have installed over 1.23. The author treated that patch's behavior as the correction of Rowan's stub.

**Assessment.** Bug fix. The empty rendezvous reply is a Rowan stub. Copying the player's regroup path is a reasonable way to fill it. The rule "all fighters, not the bombers" is the BDG rule as the author restated it.

### Bingo tick

**Rowan.** `TimeToChangeToDisengage` calls `FuelShort` (60 s reserve) only when the manoeuvre is `SELECT`. A long fight rarely passes through `SELECT`, so a short fighter stays in the fight.

**Fork.** Every 10 s of sim time, a short AI fighter is sent to `SELECT` so Rowan's own disengage path runs. Globals are saved around `FuelShort` the way Rowan saves them. Already going home, diving or climbing for home, bailing out, spinning, or running for friendlies is left alone.

**Switch.** `MA_NO_BINGO_TICK=1`.

**Why.** The comment in `Acmman.cpp` (`MA-ENGAGE-1` s2) is the rationale. It sits next to a pairs-trace block; the commit that introduced the tick was not given a subject of its own in the log slice read for this note (`5b0ad3c` mentions "QM arrival fuel + bingo tick" among other fixes). The why in the source is the missed `SELECT`.

**Assessment.** Bug fix. It does not invent a new fuel rule. It calls Rowan's `FuelShort` on a timer because the original call site is rarely reached.

## 13. Guns

### NR-23 rate of fire

**Rowan.** Shape data: 10 cs per shell. With two guns sharing a shell event that is 600 rounds per minute.

**Fork.** 7 cs per shell, 857 rounds per minute, in both the AI (`Acmai.cpp` `FireABullet`) and the player's guns (`Transite.cpp`).

**Switch.** `MA_NR23_ROWAN=1` restores 10 cs.

**Preset.** Enhanced uses 7 cs. Classic sets `MA_NR23_ROWAN`.

**Why.** `9c58bc9` and the comment at `Acmai.cpp`: "MA-GUNRATE-1 (PO 10-30: match history): the NR-23KM fired ~850 rds/min". No manual page is quoted in the comment. 7 cs is the integer delay that lands nearest 850.

**Assessment.** Historical-accuracy fix. 850-class cyclic rate for the NR-23 is the standard published figure. 857 versus 850 is the frame quantum.

### AI ammunition

**Rowan.** Each burst subtracts one round. The comment says no AI aircraft ever ran dry. A MiG's 320 × 23 mm and 80 × 37 mm became hundreds of trigger pulls. Counting one shell as one round the other way (the first GUNRATE attempt) gave an AI Sabre 1800 × 6, about 90 s of fire against a historical ~15 s, and the NR-23s about 16 s against ~6–8 s.

**Fork.** A burst spends `usemburst` times the virtual-gun count: Sabre 6, MiG NR-23 pair 2, N-37 1. `MA_AI_AMMO_SHELL=1` spends one per shell instead.

**Switch.** `MA_AI_AMMO_ROWAN=1` restores the single decrement.

**Preset.** Enhanced spends the burst. Classic sets `MA_AI_AMMO_ROWAN`.

**Why.** `8a86c13` (2026-10-30), "MA-GUNRATE-1: AI guns spend one round per gun each shell stands for (historical magazines)". The comment states the PO asked for historical magazines and gives the 15 s / 6–8 s comparison. Those durations are the author's arithmetic on the magazine sizes, not a quoted burst-limit from a gunnery manual.

**Assessment.** Bug fix plus history. Subtracting one round per burst is not a magazine. The virtual-gun multiplier matches how the hit test fans one shell across several guns, which is the right pairing. The "historical seconds of fire" are the author's check, not an independent source in the commit.

### MiG virtual-gun damage

**Rowan.** The hit test fans each stream across `classtype->noGuns`. The MiG's `noGuns` is 4. After the port gave the MiG two streams (N-37 and NR-23), each stream was counted as four guns: the comment says five times the Sabre's damage per burst.

**Fork.** N-37 stream: 1 virtual gun. NR-23 stream: 2. The same split is used when spending ammunition (section above).

**Switch.** `MA_NO_GUNFIX=1` restores `noGuns` for both the hit test and the ammo split.

**Preset.** Enhanced uses 1 and 2. Classic sets `MA_NO_GUNFIX`.

**Why.** The comment in `Transite.cpp` (`MA-KILLRATIO-1`, census kr2 on 10-28: 0.61 versus 0.27 strength). `d00a62c` is "MA-KILLRATIO-1: each MiG gun stream fans over the guns it stands for (N-37 1, NR-23 2), not noGuns=4 each". The trigger was the author's own cannon split (`MA-CANNON-1`) double-counting guns Rowan had stored as a single `noGuns`.

**Assessment.** Bug fix. The 1-and-2 split matches the real installation (one 37 mm, two 23 mm). It also changes damage, which is why the census is in the comment.

## 14. Quick-mission skill spread

**Rowan.** A quick mission assigns one combat skill to every pilot in a flight. In the campaign, a MiG pilot's skill is his regiment's skill minus `rnd(6)`. UN pilots have individual records.

**Fork.** In a quick mission the flight skill is spread per pilot, with a fixed sequence so census runs repeat: MiG offsets `{0, −3, −1, −5, −2, −4}` (mean −2.5, the comment calls this Rowan's campaign rule), UN offsets `{0, +2, −1, +3, −3, +1, −2}` (mean 0). Clamped to 0..`SKILL_MAX`. The sequence is not `Math_Lib.rnd`.

**Switch.** `MA_SKILL_SPREAD=0` gives the whole flight one skill.

**Preset.** Enhanced spreads skill. Classic sets `MA_SKILL_SPREAD=0`.

**Why.** The comment in `Persons3.cpp`: `SKILL-2 (PO 11-04 "I want variation in pilot ability on both sides, with sabre having higher average skill")`. `b6e64c6` is the commit that first put a skill mix in with the hunt defaults. `bd682ae` later tied Shaw to per-pilot skill. No historical source is cited for the UN ±3 window. The MiG 0..5 spread is explicitly Rowan's campaign draw, with the random call replaced by a table.

**Assessment.** Taste, with one Rowan rule reused. The PO asked for variation and for Sabres to average higher. Applying the campaign's MiG penalty in quick missions does that. The UN table is chosen so the mean stays on the flight's skill. It changes who is the ace in a four-ship, including under Rowan manoeuvres, because this switch is on while Shaw is off.

## 15. Padlock line of sight

**Rowan.** The padlock view stays on its target.

**Fork.** `Viewsel.cpp` drops the padlock when the line of sight to the target is blocked. A related BDG behavior, `MA_NO_BDG_PCENEMY`, lets the padlock prefer an enemy; that opt-out is separate and also defaults to the BDG behavior (on unless `MA_NO_BDG_PCENEMY=1`).

**Switch.** `MA_NO_PADLOCK_LOS=1` restores Rowan's padlock.

**Preset.** Enhanced releases the padlock. Classic sets `MA_NO_PADLOCK_LOS`.

**Why.** `9c58bc9` turned it on with the other PO 10-31 defaults, but that commit edited a `VIEWSEL.CPP` twin that is not compiled. `22874c0` (2026-10-31), "MA-PADLOCK-LOS-1: padlock line-of-sight release into the COMPILED Viewsel.cpp", is the commit that actually runs. `a472a9a` records the author noticing that about 50 files under `SRC/` are not compiled. No historical source. The rationale is that a padlock on a hidden target is the same class of bug as AI-VIS-1, on the player's view.

**Assessment.** Bug fix. It is player-view behavior, included because it changes what the player can track, not because it changes the flight model.

## 16. Group disengage

**Rowan.** Regroup / Disengage sets `TOPCOVER` on the group leader and expects the others to copy him.

**Fork.** `usermsg.cpp` writes the order onto every AI aircraft in the group: drop the target, fly `TOPCOVER`, then Rowan's `AllOnTopCover` / `AllBreakOff` reforms them. A 60 s hold (`ma_regroup_hold`) stops them picking a new bogey. A pilot's own defence is left alone.

**Switch.** `MA_NO_GROUP_DISENGAGE=1`.

**Preset.** Enhanced leaves this on. Classic turns it off.

**Why.** The comment quotes PO 11-01: Regroup / Disengage had "no effect". When the player leads, nothing reads the player's AI fields. A test (`MA_TEST_RCMD`, 10 s after Regroup) left aircraft 4097 and 4098 on their targets; only one of three AI aircraft left the fight.

**Assessment.** Bug fix. The order the UI already offers did not reach the wingmen. The 60 s hold is the author's addition so they do not instantly re-acquire.

## Switches the author left off

These differ from Rowan only when set. Both presets leave them unset. Panic is `MA_ACL_PANIC`.

| Switch | What it does | Why it exists | Where |
| --- | --- | --- | --- |
| `MA_SHAW_STEER=1` | The Shaw plan steers the free member of an element, at most once per 30 s | `0c80cfa`: the BoB census did not show it helping, so it was made opt-in | `Acmsimpl.cpp` |
| `MA_SABRE_BNZ=1` | A Sabre boom-and-zoom rule inside the doctrine | `66ed4b7`, PO 10-18: if MiGs scored with bounce attacks, that behavior should be visible | `Acmsimpl.cpp` |
| `MA_MIG_SLASH=1` | An opt-in MiG slashing pass | Introduced beside the zero-init fix, `87e8203`, and left opt-in | `Persons3.cpp` |
| `MA_SABRE_CLIMB=1`, `MA_SABRE_FAR_YOYO=1` | Put back climb and far-yo-yo choices the period layer removed | Census: Sabres were spending the fight in a nose-high climb | `Acmsimpl.cpp` |
| Panic (`5395eb2`) | Freeze, panic break, eject | Commit subject: "fear made concrete". Marked opt-in. The inner-world fear it would read is already on | `Msgai.cpp` / `Acmman.cpp` |

`MA_AI_ENERGY`, element tactics (`MA_SABRE_ELEMENT`, `MA_ELEMENT`, `MA_PAIRS`), `MA_MIG_PERIOD`, `MA_JET_PROP`, and `MA_SABRE_BLINK` are further opt-in doctrine experiments in the same files. Their commit subjects describe census kill-ratio trials. They are off, and this note does not restate each weight. Read the comment above the `getenv` before enabling one: several were left off because the author's own census got worse.

## What the presets do

`enhanced` is the startup default. It turns on the Mach bands, the ACL doctrine, Shaw, and AI hunt, and it leaves the rest of the summary table the way the fork shipped them.

`classic` writes the opt-out for every row, including the bug fixes. Use it for the comparison in `docs/PARITY.md`. An `MA_*` value you set yourself is left alone, so one switch can be put back without leaving the preset.
