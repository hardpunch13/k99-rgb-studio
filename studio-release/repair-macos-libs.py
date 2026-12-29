#!/usr/bin/env python3
"""Bundle residual Homebrew .dylibs which macdeployqt did not relocate.

Never rewrite the original application or any system/SDK/Homebrew files.
Only allow copies from explicitly supplied toolchain prefixes.
"""
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path

app = Path(sys.argv[1]).resolve()
allowed = [Path(p).resolve() for p in sys.argv[2:]]
exe_dir = app / "Contents/MacOS"
fw = app / "Contents/Frameworks"
fw.mkdir(exist_ok=True)
main = exe_dir / "OpenRGB"
SYSTEM = ("/usr/lib/", "/System/Library/")

def run(*args):
    return subprocess.check_output(args, text=True, stderr=subprocess.STDOUT)

def is_under(path, root):
    try:
        path.resolve().relative_to(root)
        return True
    except ValueError:
        return False

def expand(path, loader):
    for prefix, root in (("@loader_path/", loader), ("@executable_path/", exe_dir)):
        if path.startswith(prefix):
            return root / path[len(prefix):]
    return Path(path) if path.startswith("/") else None

def rpaths(binary):
    return [p for item in re.findall(
        r"cmd LC_RPATH\s+cmdsize \d+\s+path (.*?) \(offset \d+\)",
        run("otool", "-l", str(binary)))
        if (p := expand(item, binary.parent)) is not None]

def refs(binary):
    return re.findall(r"^\s+(.*?) \(compatibility version ",
                      run("otool", "-L", str(binary)), re.MULTILINE)

def update(*args):
    output = run("install_name_tool", *args)
    if output.strip():
        print(output.strip())

def dylib_id(binary):
    # For executables otool -D prints the filename only.
    lines = run("otool", "-D", str(binary)).splitlines()
    return lines[1].strip() if len(lines) > 1 else None

seen = set()
while True:
    binaries = [p for p in app.rglob("*") if not p.is_symlink() and p.is_file()
                and p not in seen and "Mach-O" in run("file", "-b", str(p))]
    if not binaries:
        break
    for binary in binaries:
        seen.add(binary)
        identity = dylib_id(binary)
        if identity and identity.startswith("/") and not identity.startswith(SYSTEM):
            if is_under(binary, fw):
                update("-id", "@rpath/" + binary.relative_to(fw).as_posix(), str(binary))
            else:
                update("-id", "@loader_path/" + binary.name, str(binary))
        for ref in refs(binary):
            if ref == dylib_id(binary) or ref.startswith(SYSTEM):
                continue
            if ref.startswith("@rpath/"):
                suffix = ref[len("@rpath/"):]
                candidates = [p / suffix for p in rpaths(binary) + rpaths(main)]
            else:
                p = expand(ref, binary.parent)
                candidates = [p] if p is not None else []
                # Qt framework references retain their relative framework path.
                suffix = (ref.split("/Frameworks/", 1)[-1]
                          if ".framework/" in ref and "/Frameworks/" in ref
                          else Path(ref).name)
                if ".framework/" in ref and "/" in suffix:
                    parts = ref.split("/")
                    index = next((i for i,part in enumerate(parts) if part.endswith(".framework")), None)
                    if index is not None:
                        suffix = "/".join(parts[index:])
            if any(p.is_file() and is_under(p, app) for p in candidates):
                continue
            # It may be installed by macdeployqt but lack the particular rpath.
            local = fw / suffix
            if not (local.is_file() and is_under(local, app)):
                if not suffix.endswith(".dylib") or "/" in suffix:
                    raise RuntimeError(f"Unresolved framework/library: {binary}: {ref}")
                candidates += [p / "lib" / suffix for p in allowed]
                src = next((p for p in candidates if p.is_file() and
                            any(is_under(p, root) for root in allowed)), None)
                if src is None:
                    raise RuntimeError(f"No permitted toolchain library for {binary}: {ref}")
                local = fw / suffix
                shutil.copy2(src, local, follow_symlinks=True)
                os.chmod(local, local.stat().st_mode | 0o200)
                print(f"Bundled {suffix}")
            target = "@loader_path/" + os.path.relpath(local, binary.parent)
            update("-change", ref, target, str(binary))
print("Residual toolchain dylib relocation passed")
