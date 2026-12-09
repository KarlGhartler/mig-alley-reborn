Derivative work, 9 December 2026.

This tree starts from the community port at
https://github.com/sim-museum/mig_src branch `linux-port`
(commit d2bbd1f3f0bbb238c4771ca31aa1a3610bcd0dd3, November 2026),
itself based on the Rowan / Empire source release mirrored by
https://github.com/gondur/mig_src.

Changes in this derivative:

- Retail game binaries and data were removed from the tree and from
  history (`MigAlley.AppDir/`, including `drive_c`, `Mig.exe`, landscape
  and video files, and the patch binaries `patches/mig123.exe` and
  `patches/mig_085_f2.rar`).
- Case-only duplicate filenames and directory symlinks were collapsed
  so the source can be checked out on Windows.
- A CMake build produces a 32-bit Windows executable with MinGW.
- F-86E and MiG-15 Mach control bands, and the fighter AI that the
  linux-port had turned on by default, are Rowan's values again unless
  an environment variable opts into the changed behaviour.

The Empire source licence is in `MAlicense.txt`. That file names the
program "MiG Alley". `LICENSE.md` in this tree is the same Empire
clickwrap with the program name "Battle of Britain"; it came along
with the community port and is kept unchanged. `LICENCE.DOC` is the
original binary copy of the agreement.
