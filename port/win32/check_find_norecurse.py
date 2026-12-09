"""Fail if the Windows file-search symbols call readdir or opendir.

libmingwex readdir() calls _findfirst32. If that symbol is our function and
it calls readdir, startup overflows the stack (0xc00000fd).
"""
import subprocess
import sys

exe = sys.argv[1]
nm = subprocess.check_output(["i686-w64-mingw32-nm", exe], text=True, errors="replace")
syms = {}
for line in nm.splitlines():
    parts = line.split()
    if len(parts) >= 3 and parts[1] == "T":
        syms[parts[2]] = int(parts[0], 16)

ordered = sorted((addr, name) for name, addr in syms.items())
watch = ["__findfirst32", "__findnext32", "__findclose", "_FindFirstFileA", "_FindNextFileA", "_FindClose"]
banned = [name for name in ("_readdir", "_opendir", "_closedir") if name in syms]
missing = [name for name in watch if name not in syms]
if missing:
    sys.stderr.write("missing symbols: %s\n" % ", ".join(missing))
    sys.exit(1)

def span(start):
    end = start + 0x2000
    for addr, _name in ordered:
        if addr > start:
            return end if addr - start > 0x2000 else addr
    return end

failed = False
for name in watch:
    start = syms[name]
    end = span(start)
    dump = subprocess.check_output(
        ["i686-w64-mingw32-objdump", "-d",
         "--start-address", "0x%x" % start,
         "--stop-address", "0x%x" % end, exe],
        text=True, errors="replace")
    for bad in banned:
        token = "<%s>" % bad
        if token in dump:
            sys.stderr.write("%s calls %s\n" % (name, bad))
            failed = True
if failed:
    sys.exit(1)
print("file-search symbols do not call readdir/opendir")
