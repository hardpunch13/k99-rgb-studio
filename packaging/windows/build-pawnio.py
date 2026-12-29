"""Rebuild PawnIOLib v2.0.0 from pinned official source, without a driver."""
from __future__ import annotations

import ctypes
import hashlib
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tarfile
import urllib.request

ROOT = Path(__file__).resolve().parents[2]
COMMIT = "aef64eb8810d93791dd24d8c318db2e3b119b264"
URL = "https://codeload.github.com/namazso/PawnIOLib/tar.gz/" + COMMIT
SHA256 = "5702d018cdd056513927b1c128c4550404328bfe77110e73a6cc12faa271cca9"
WORK = ROOT / ".build-windows" / "pawniolib-aef64eb"
EXPECTED_EXPORTS = {"pawnio_close", "pawnio_execute", "pawnio_load",
                    "pawnio_open", "pawnio_version"}

def run(args: list[str], **kwargs):
    print("+", subprocess.list2cmdline(args), flush=True)
    return subprocess.run(args, cwd=ROOT, check=True, **kwargs)

def one_file(directory: Path, name: str) -> Path:
    candidates = list(directory.rglob(name))
    if len(candidates) != 1:
        raise RuntimeError(f"Expected one {name}; found {candidates}")
    return candidates[0]

def main() -> None:
    if os.name != "nt" or os.environ.get("VSCMD_ARG_TGT_ARCH", "").lower() != "x64":
        raise RuntimeError("Run under the native Visual Studio 2022 x64 toolchain")
    if sys.version_info < (3, 12):
        raise RuntimeError("Python 3.12+ required for safe tar extraction")
    if WORK.exists():
        raise RuntimeError(f"Stale PawnIOLib build directory: {WORK}; use a fresh checkout")
    WORK.mkdir(parents=True)
    archive = WORK / "PawnIOLib-aef64eb.tar.gz"
    bundled = ROOT / "third-party-sources" / archive.name
    if bundled.is_file():
        shutil.copy2(bundled, archive)
    else:
        with urllib.request.urlopen(URL, timeout=120) as resp, archive.open("wb") as out:
            shutil.copyfileobj(resp, out)
    actual = hashlib.sha256(archive.read_bytes()).hexdigest()
    if actual != SHA256:
        raise RuntimeError(f"PawnIOLib archive SHA256 mismatch: {actual}")
    with tarfile.open(archive, "r:gz") as z:
        z.extractall(WORK, filter="data")
    src = WORK / ("PawnIOLib-" + COMMIT)
    build = WORK / "build"
    install = WORK / "install"
    run(["cmake", "-S", str(src), "-B", str(build), "-G", "Visual Studio 17 2022",
         "-A", "x64", "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL"])
    # Do not build or package PawnIOUtil, setup, driver, signing tools or modules.
    run(["cmake", "--build", str(build), "--config", "Release", "--target",
         "PawnIOLib", "--parallel", "2"])
    dll = one_file(build, "PawnIOLib.dll")
    lib = one_file(build, "PawnIOLib.lib")
    output = run(["dumpbin.exe", "/nologo", "/exports", str(dll)],
                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                 encoding="utf-8", errors="replace", timeout=60).stdout
    exports = set(re.findall(r"(?m)^\s*\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(pawnio_\w+)\b", output))
    if exports != EXPECTED_EXPORTS:
        raise RuntimeError(f"Unexpected PawnIOLib ABI exports: {exports}")
    # Reuse the packaging helper for the exact PE architecture check.
    import package
    package.verify_amd64(dll)
    for name in ("bin", "lib", "include"):
        (install / name).mkdir(parents=True)
    shutil.copy2(dll, install / "bin/PawnIOLib.dll")
    shutil.copy2(lib, install / "lib/PawnIOLib.lib")
    shutil.copy2(src / "PawnIOLib/public/PawnIOLib.h", install / "include/PawnIOLib.h")
    shutil.copy2(src / "COPYING", install / "LICENSE-PawnIOLib.txt")
    # The source's version function writes a constant. This is the only DLL
    # export called here; no device access, driver, or privileged operation.
    pure = ctypes.WinDLL(str(install / "bin/PawnIOLib.dll"))
    pure.pawnio_version.argtypes = [ctypes.POINTER(ctypes.c_ulong)]
    pure.pawnio_version.restype = ctypes.c_long
    version = ctypes.c_ulong(0)
    if pure.pawnio_version(ctypes.byref(version)) != 0 or version.value != 0x00020000:
        raise RuntimeError(f"Unexpected PawnIOLib version: {version.value:#x}")
    (install / "SOURCE-PawnIOLib.txt").write_text(
        f"PawnIOLib 2.0.0 by namazso (LGPL-2.1-or-later)\n"
        f"Source commit: {COMMIT}\nSource: {URL}\nSHA256: {SHA256}\n"
        "Unmodified source; native Windows MSVC 2022 x64 build.\n"
        "ABI: five original pawnio_* exports; version verified without driver.\n"
        "Build script: packaging/windows/build-pawnio.py\n", encoding="utf-8")
    print(f"PawnIOLib 2.0.0 installed: {install}", flush=True)

if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
