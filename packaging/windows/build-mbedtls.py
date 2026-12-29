"""Build exact Mbed TLS 3.6.6 LTS static x64 libraries from official source."""
from __future__ import annotations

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
VERSION = "3.6.6"
URL = "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.6/mbedtls-3.6.6.tar.bz2"
SHA256 = "8fb65fae8dcae5840f793c0a334860a411f884cc537ea290ce1c52bb64ca007a"
WORK = ROOT / ".build-windows" / ("mbedtls-" + VERSION)

def run(args: list[str], **kwargs):
    print("+", subprocess.list2cmdline(args), flush=True)
    return subprocess.run(args, cwd=ROOT, check=True, **kwargs)

def verify_qmake() -> None:
    makefiles = [ROOT / "Makefile", ROOT / "Makefile.Release"]
    generated = "\n".join(p.read_text(encoding="utf-8", errors="replace")
                          for p in makefiles if p.is_file())
    normalized = re.sub(r"/+", "/", generated.replace("\\", "/")).lower()
    for path in ("mbedtls-3.6.6/install/include", "mbedtls-3.6.6/install/lib",
                 "pawniolib-aef64eb/install/include", "pawniolib-aef64eb/install/lib",
                 "pawniolib-aef64eb/install/bin/pawniolib.dll"):
        if path not in normalized:
            raise RuntimeError(f"qmake did not select pinned dependency path: {path}")
    if "mbedtls-3.2.1/" in normalized:
        raise RuntimeError("qmake selected legacy Mbed TLS 3.2.1 input")
    print("qmake Makefile verified: exact Mbed TLS and PawnIOLib build paths")

def main() -> None:
    if os.name != "nt" or os.environ.get("VSCMD_ARG_TGT_ARCH", "").lower() != "x64":
        raise RuntimeError("Run under the native Visual Studio 2022 x64 toolchain")
    if sys.version_info < (3, 12):
        raise RuntimeError("Python 3.12+ required for safe tar extraction")
    if WORK.exists():
        raise RuntimeError(f"Stale Mbed TLS build directory: {WORK}; use a fresh checkout")
    WORK.mkdir(parents=True)
    archive = WORK / ("mbedtls-" + VERSION + ".tar.bz2")
    bundled = ROOT / "third-party-sources" / archive.name
    if bundled.is_file():
        shutil.copy2(bundled, archive)
    else:
        with urllib.request.urlopen(URL, timeout=120) as resp, archive.open("wb") as out:
            shutil.copyfileobj(resp, out)
    actual = hashlib.sha256(archive.read_bytes()).hexdigest()
    if actual != SHA256:
        raise RuntimeError(f"Mbed TLS archive SHA256 mismatch: {actual}")
    with tarfile.open(archive, "r:bz2") as z:
        z.extractall(WORK, filter="data")
    src = WORK / ("mbedtls-" + VERSION)
    build = WORK / "build"
    install = WORK / "install"
    if not (src / "framework/CMakeLists.txt").is_file() and not (src / "framework/scripts").is_dir():
        raise RuntimeError("Expected complete release archive with matching framework submodule")
    run(["cmake", "-S", str(src), "-B", str(build), "-G", "Visual Studio 17 2022",
         "-A", "x64", "-DCMAKE_INSTALL_PREFIX=" + str(install),
         "-DCMAKE_INSTALL_LIBDIR=lib", "-DENABLE_PROGRAMS=OFF", "-DENABLE_TESTING=OFF",
         "-DUSE_STATIC_MBEDTLS_LIBRARY=ON", "-DUSE_SHARED_MBEDTLS_LIBRARY=OFF",
         "-DMSVC_STATIC_RUNTIME=OFF", "-DCMAKE_POLICY_DEFAULT_CMP0091=NEW",
         "-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreadedDLL"])
    run(["cmake", "--build", str(build), "--config", "Release", "--parallel", "2"])
    run(["cmake", "--install", str(build), "--config", "Release"])
    header = (install / "include/mbedtls/build_info.h").read_text(encoding="utf-8")
    if '#define MBEDTLS_VERSION_STRING         "3.6.6"' not in header:
        raise RuntimeError("Wrong Mbed TLS headers in install prefix")
    if "GPL-2.0-or-later" not in header:
        raise RuntimeError("Wrong Mbed TLS license era")
    for lib in ("mbedcrypto.lib", "mbedtls.lib", "mbedx509.lib"):
        path = install / "lib" / lib
        if not path.is_file() or path.stat().st_size < 4096:
            raise RuntimeError(f"Missing static release library: {path}")
        cp = run(["dumpbin.exe", "/nologo", "/directives", str(path)],
                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
                 encoding="utf-8", errors="replace", timeout=120)
        output = cp.stdout.upper()
        if 'DEFAULTLIB:"MSVCRT"' not in output and "DEFAULTLIB:MSVCRT" not in output:
            raise RuntimeError(f"Cannot verify dynamic /MD CRT in {lib}")
        if 'DEFAULTLIB:"LIBCMT"' in output or "DEFAULTLIB:LIBCMT" in output:
            raise RuntimeError(f"Unexpected static /MT CRT in {lib}")
    # Package exact original licensing terms and a provenance note; the
    # publisher must also make this corresponding source archive available.
    shutil.copy2(src / "LICENSE", install / "LICENSE-mbedtls-3.6.6.txt")
    (install / "SOURCE-mbedtls-3.6.6.txt").write_text(
        f"Mbed TLS {VERSION} (copyright Mbed TLS Contributors)\n"
        f"Source: {URL}\nSHA256: {SHA256}\n"
        "GPL-2.0-or-later licensing option selected for combined GPL application.\n"
        "Static native release libraries: MSVC 2022 x64, /MD.\n"
        "Build script: packaging/windows/build-mbedtls.py\n", encoding="utf-8")
    print(f"Mbed TLS {VERSION} installed: {install}", flush=True)

if __name__ == "__main__":
    try:
        if sys.argv[1:] == ["--verify-qmake"]:
            verify_qmake()
        else:
            main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
