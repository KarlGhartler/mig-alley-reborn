"""Fail if a pointer-to-member typedef names __cdecl, __stdcall, or __fastcall.

MinGW member functions are thiscall: the callee reads this from ecx.
A __cdecl pointer-to-member pushes this and leaves ecx holding the
pointer's adjuster (often 0). The first Quick Mission then crashes in
ViewPoint::DrawInside at mov edx,[eax+0x7d] with this == NULL.
Linux ignores the keyword, so the upstream port never hit it.
"""
import pathlib
import re
import subprocess
import sys

root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".")
pat = re.compile(
    r"(?:__cdecl|__stdcall|__fastcall|_cdecl|_stdcall|_fastcall)"
    r"(?:\s+\w+)?"
    r"\s*::\s*\*"
)
skip = {".git", "build", "build-win"}
bad = []
for path in root.rglob("*"):
    if not path.is_file():
        continue
    if path.suffix.lower() not in {".h", ".hpp", ".cpp", ".cxx", ".c", ".cc"}:
        continue
    if any(part in skip for part in path.parts):
        continue
    text = path.read_text(errors="replace")
    # Drop block comments so a note about the bug is not a hit.
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    for i, line in enumerate(text.splitlines(), 1):
        code = line.split("//", 1)[0]
        if pat.search(code):
            bad.append("%s:%d: %s" % (path, i, line.strip()))

if bad:
    sys.stderr.write("pointer-to-member typedefs must not name a calling convention:\n")
    sys.stderr.write("\n".join(bad) + "\n")
    sys.exit(1)
print("pmf convention ok (%s)" % root)

if len(sys.argv) < 3:
    sys.exit(0)

exe = sys.argv[2]
nm = subprocess.check_output(["i686-w64-mingw32-nm", exe], text=True, errors="replace")
start = None
for line in nm.splitlines():
    parts = line.split()
    if len(parts) >= 3 and parts[-1].endswith("ControlViewDrawEv") and parts[1] == "T":
        start = int(parts[0], 16)
        break
if start is None:
    sys.stderr.write("ControlViewDraw not found in %s\n" % exe)
    sys.exit(1)
dump = subprocess.check_output(
    ["i686-w64-mingw32-objdump", "-d",
     "--start-address", "0x%x" % start,
     "--stop-address", "0x%x" % (start + 0x400), exe],
    text=True, errors="replace")
# The draw call is an indirect call. thiscall puts this in ecx (89 d1 / mov %edx,%ecx
# immediately before call *%eax). The broken cdecl form stored this at (%esp).
lines = [ln.strip() for ln in dump.splitlines() if "call" in ln and "*%" in ln]
indirect = [ln for ln in dump.splitlines() if re.search(r"\tcall\s+\*%", ln)]
if not indirect:
    sys.stderr.write("no indirect call in ControlViewDraw\n")
    sys.exit(1)
window = dump.split(indirect[-1])[0].splitlines()[-6:]
blob = "\n".join(window)
if "(%esp)" in blob and "mov" in blob:
    sys.stderr.write("ControlViewDraw still passes this on the stack:\n%s\n" % blob)
    sys.exit(1)
if not re.search(r"mov\s+%e[a-d]x,%ecx", blob):
    sys.stderr.write("ControlViewDraw indirect call does not load this into ecx:\n%s\n" % blob)
    sys.exit(1)
print("ControlViewDraw thiscall call ok")
