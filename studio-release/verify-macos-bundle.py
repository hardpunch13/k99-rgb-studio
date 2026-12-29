#!/usr/bin/env python3
"""Reject unbundled Mach-O libraries in an app prior to signing."""
import re
import platform
import subprocess
import sys
from pathlib import Path

app = Path(sys.argv[1]).resolve()
main = app / "Contents/MacOS/OpenRGB"
exe_dir = main.parent
frameworks = app / "Contents/Frameworks"
SYSTEM = ("/usr/lib/", "/System/Library/")

def run(*args):
    return subprocess.check_output(args, text=True, stderr=subprocess.STDOUT)

def within(p):
    try:
        p.resolve().relative_to(app)
        return True
    except ValueError:
        return False

def expand(path, loader):
    if path.startswith("@loader_path/"):
        return loader / path[len("@loader_path/"):]
    if path.startswith("@executable_path/"):
        return exe_dir / path[len("@executable_path/"):]
    if path.startswith("/"):
        return Path(path)
    return None

def rpaths(binary):
    out = run("otool", "-l", str(binary))
    result = []
    for p in re.findall(r"cmd LC_RPATH\s+cmdsize \d+\s+path (.*?) \(offset \d+\)", out):
        expanded = expand(p, binary.parent)
        if expanded is not None and within(expanded):
            result.append(expanded)
    return result

def dependencies(binary):
    out = run("otool", "-L", str(binary))
    # Includes dylib install name, which must also be relocatable for packaging.
    return re.findall(r"^\s+(.*?) \(compatibility version ", out, re.MULTILINE)

main_rpaths = rpaths(main)
errors = []
count=0
for binary in app.rglob("*"):
    if binary.is_symlink():
        if not within(binary):
            errors.append(f"External symlink: {binary.relative_to(app)}")
        continue
    if not binary.is_file():
        continue
    if "Mach-O" not in run("file", "-b", str(binary)):
        continue
    count+=1
    try:
        run("lipo", str(binary), "-verify_arch", platform.machine())
    except subprocess.CalledProcessError:
        errors.append(f"Incompatible architecture: {binary.relative_to(app)}")
    for dep in dependencies(binary):
        if dep.startswith(SYSTEM):
            continue
        if dep.startswith("@rpath/"):
            candidates = [p / dep[len("@rpath/"):] for p in rpaths(binary)+main_rpaths]
        else:
            p = expand(dep, binary.parent)
            candidates = [p] if p is not None else []
        if not any(within(candidate) and candidate.is_file() for candidate in candidates):
            errors.append(f"{binary.relative_to(app)}: {dep}")
if not count:
    errors.append("No Mach-O objects found")
if errors:
    print("Non-portable or missing dynamic library references:", *errors, sep="\n", file=sys.stderr)
    sys.exit(1)
print(f"Verified bundled dynamic references ({count} Mach-O files)")
