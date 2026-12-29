"""Package an actual native Windows build. Run only after qmake + windeployqt."""
from __future__ import annotations

import hashlib
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
SCRIPTS = Path(__file__).resolve().parent
NAME = "K99V3_RGB_Studio_2.3.1_windows-x64-beta"

def digest(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest()

def verify_amd64(path: Path) -> None:
    with path.open("rb") as f:
        if f.read(2) != b"MZ":
            raise ValueError(f"{path}: missing DOS PE signature")
        f.seek(0x3C)
        pos, = struct.unpack("<I", f.read(4))
        f.seek(pos)
        sig = f.read(4)
        machine, = struct.unpack("<H", f.read(2))
        if sig != b"PE\0\0" or machine != 0x8664:
            raise ValueError(f"{path}: not a Windows AMD64 PE (machine 0x{machine:04x})")

def run(args: list[str], cwd: Path, **kwargs):
    print("+", subprocess.list2cmdline(args), flush=True)
    return subprocess.run(args, cwd=cwd, check=True, **kwargs)

def dependencies(path: Path) -> set[str]:
    cp = run(["dumpbin.exe", "/nologo", "/dependents", str(path)], ROOT,
             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
             encoding="utf-8", errors="replace", timeout=60)
    # DUMPBIN lists each direct dependency on its own indented line.
    names = {m.group(1).lower() for m in re.finditer(
        r"(?im)^\s+([^\s]+\.dll)\s*$", cp.stdout)}
    if not names:
        raise RuntimeError(f"No DLL imports parsed for {path}\n{cp.stdout}")
    return names

def redist_dir() -> Path:
    prefix = os.environ.get("VCToolsRedistDir", "")
    if prefix:
        direct = Path(prefix) / "x64" / "Microsoft.VC143.CRT"
        if direct.is_dir():
            return direct
    # VS build environment exposes VCINSTALLDIR. Never pull CRT from System32.
    vc = Path(os.environ["VCINSTALLDIR"])
    candidates = sorted((vc / "Redist/MSVC").glob("*/x64/Microsoft.VC143.CRT"),
                        key=lambda p: tuple(int(x) for x in p.parents[1].name.split(".")
                                            if x.isdigit()), reverse=True)
    if not candidates:
        raise RuntimeError("Visual Studio's redistributable x64 MSVC CRT directory missing")
    return candidates[0]

def copy_required(src: Path, dst: Path) -> None:
    if not src.is_file():
        raise FileNotFoundError(f"Package input missing: {src}")
    shutil.copy2(src, dst)

def check_import_closure(stage: Path, qt_bin: Path) -> None:
    # Validate that native DLLs in the package are all x64 and dependencies
    # are either explicitly shipped or Windows system DLLs. A missing Qt DLL
    # can be recovered from the same exact installed Qt SDK, never elsewhere.
    system32 = Path(os.environ["SYSTEMROOT"]) / "System32"
    scanned: set[Path] = set()
    while True:
        candidates = sorted(p for p in stage.rglob("*")
                            if p.is_file() and p.suffix.lower() in {".dll", ".exe"})
        pending = [p for p in candidates if p not in scanned]
        if not pending:
            break
        for p in pending:
            verify_amd64(p)
            scanned.add(p)
            for dep in sorted(dependencies(p)):
                if (stage / dep).is_file() or (p.parent / dep).is_file():
                    continue
                if dep.startswith(("api-ms-win-", "ext-ms-win-")):
                    continue
                if dep.startswith("qt6") and (qt_bin / dep).is_file():
                    print(f"Adding SDK dependency {dep}", flush=True)
                    copy_required(qt_bin / dep, stage / dep)
                    continue
                # A redistributable CRT must be app-local, not merely installed
                # on the runner. Fail closed if one was omitted by the build.
                if dep.startswith(("vcruntime", "msvcp", "concrt", "vcomp")):
                    raise RuntimeError(f"Missing app-local MSVC dependency {dep} for {p.name}")
                if (system32 / dep).is_file():
                    continue
                raise RuntimeError(f"Missing runtime dependency {dep} for {p.name}")

def smoke_environment(source: dict[str, str]) -> dict[str, str]:
    # Windows variable names are case-insensitive, but a copied Python dict is not.
    env = {key.upper(): value for key, value in source.items()
           if not key.upper().startswith(("QT_", "QML", "QT6_", "QTDIR"))}
    root = Path(env["SYSTEMROOT"])
    env["PATH"] = os.pathsep.join(map(str, (root / "System32", root)))
    return env

def smoke(stage: Path) -> None:
    # Ensure no installed Qt or build tools rescue an incomplete deployment.
    # A disposable config suppresses existing profiles; never detect hardware.
    env = smoke_environment(dict(os.environ))
    with tempfile.TemporaryDirectory(prefix="k99v3-config-") as directory:
        args = [str(stage / "OpenRGB.exe"), "--config", directory,
                "--nodetect", "--noautoconnect"]
        run([*args, "--version"], stage, env=env, timeout=30)
        run([*args, "--help"], stage, env=env, timeout=30)
        # Loading Qt's platform plugin is a separate smoke-test; no hardware
        # connected or enabled. Leave no GUI process running after the test.
        print("+ GUI startup smoke test (8 sec, no hardware)", flush=True)
        with subprocess.Popen([*args, "--gui"], cwd=stage, env=env) as proc:
            try:
                code = proc.wait(timeout=8)
                raise RuntimeError(f"GUI exited too early: {code}")
            except subprocess.TimeoutExpired:
                print("GUI remained running; stopping smoke process", flush=True)
            finally:
                if proc.poll() is None:
                    proc.terminate()
                    proc.wait(timeout=20)

def archive(stage: Path, out: Path) -> Path:
    target = out / (NAME + ".zip")
    tmp = target.with_suffix(".zip.tmp")
    try:
        with zipfile.ZipFile(tmp, "w", compression=zipfile.ZIP_DEFLATED,
                             compresslevel=6) as z:
            for file in sorted(stage.rglob("*")):
                if file.is_file():
                    z.write(file, NAME + "/" + file.relative_to(stage).as_posix())
        with zipfile.ZipFile(tmp) as z:
            bad = z.testzip()
            if bad is not None:
                raise RuntimeError(f"ZIP CRC check failed at {bad}")
        tmp.replace(target)
    finally:
        if tmp.exists():
            tmp.unlink()
    return target

def main() -> None:
    if os.name != "nt":
        raise RuntimeError("Native Windows packaging is not a Linux cross-compile.")
    qt_bin = Path(os.environ["QT_ROOT_DIR"]) / "bin"
    out = ROOT / "dist/windows"
    out.mkdir(parents=True, exist_ok=True)
    target = out / (NAME + ".zip")
    # Do not let a previous successful build mask failure in this run.
    if target.exists() or (out / "SHA256SUMS.txt").exists():
        raise RuntimeError("Clear previous dist/windows release artifacts first")
    with tempfile.TemporaryDirectory(prefix="k99v3-package-") as directory:
        stage = Path(directory) / NAME
        # Copy deployment, including all Qt plugin subfolders and upstream
        # prebuilt libusb/hidapi/PawnIO dependencies created by qmake.
        shutil.copytree(ROOT / "release", stage,
                        ignore=shutil.ignore_patterns("*.pdb", "*.lib", "*.exp",
                                                      "*.obj", "*.ilk", "*.qm"))
        # Explicitly ensure all upstream linked runtime dependencies are
        # present even if an old qmake copydata target missed them.
        for rel in [
            "dependencies/libusb-1.0.27/VS2019/MS64/dll/libusb-1.0.dll",
            "dependencies/hidapi-hotplug-win/x64/hidapi-hotplug.dll",
        ]:
            copy_required(ROOT / rel, stage / Path(rel).name)
        pawnio = Path(os.environ["K99_PAWNIO_WIN_ROOT"])
        copy_required(pawnio / "bin/PawnIOLib.dll", stage / "PawnIOLib.dll")
        for blob in sorted((ROOT / "dependencies/PawnIO/modules").glob("*.bin")):
            copy_required(blob, stage / blob.name)
        # Upstream also supplies these Qt modules for Effects plugin ABI
        # compatibility. Do not ship an actual plugin or install drivers.
        for dll in ("Qt6OpenGL.dll", "Qt6Core5Compat.dll"):
            copy_required(qt_bin / dll, stage / dll)
        for dll in sorted(redist_dir().glob("*.dll")):
            copy_required(dll, stage / dll.name)
        for required in ("OpenRGB.exe", "Qt6Core.dll", "Qt6Gui.dll", "Qt6Widgets.dll",
                         "platforms/qwindows.dll", "libusb-1.0.dll", "hidapi-hotplug.dll",
                         "PawnIOLib.dll", "vcruntime140.dll", "msvcp140.dll"):
            if not (stage / required).is_file():
                raise FileNotFoundError(f"Missing required deployment file {required}")
        (stage / "qt.conf").write_text("[Paths]\nPrefix=.\nPlugins=.\n",
                                      encoding="ascii")
        copy_required(ROOT / "LICENSE", stage / "LICENSE")
        upstream_readme = ROOT / "README.OpenRGB.md"
        if not upstream_readme.is_file():
            upstream_readme = ROOT / "README.md"
        copy_required(upstream_readme, stage / "OPENRGB-UPSTREAM-README.md")
        beta_readme = ROOT / "studio-release/BETA_README.md"
        if beta_readme.is_file():
            copy_required(beta_readme, stage / "BETA_README.md")
        for file in ("README-WINDOWS.md", "THIRD-PARTY-NOTICES.md",
                     "SOURCE-DEPENDENCIES.md", "SOURCE-DEPENDENCIES.sha256"):
            copy_required(SCRIPTS / file, stage / file)
        shutil.copytree(SCRIPTS / "licenses", stage / "licenses", dirs_exist_ok=True)
        # The exact installed SDK may already provide Qt's license texts.
        qt_licenses = qt_bin.parent / "LICENSES"
        if qt_licenses.is_dir():
            shutil.copytree(qt_licenses, stage / "licenses/Qt", dirs_exist_ok=True)
        # Preserve headers/readmes with redistribution notices where present.
        copy_required(ROOT / "dependencies/libusb-1.0.27/README.txt",
                      stage / "licenses/libusb-README.txt")
        copy_required(ROOT / "dependencies/hidapi-hotplug-win/include/hidapi.h",
                      stage / "licenses/hidapi-notice.h")
        copy_required(pawnio / "include/PawnIOLib.h",
                      stage / "licenses/PawnIO-notice.h")
        copy_required(ROOT / "dependencies/hueplusplus-1.2.0/LICENSE",
                      stage / "licenses/hueplusplus.txt")
        for name in ("LICENSE-PawnIOLib.txt", "SOURCE-PawnIOLib.txt"):
            copy_required(pawnio / name, stage / "licenses" / name)
        mbedtls = Path(os.environ["K99_MBEDTLS_WIN_ROOT"])
        for name in ("LICENSE-mbedtls-3.6.6.txt", "SOURCE-mbedtls-3.6.6.txt"):
            copy_required(mbedtls / name, stage / "licenses" / name)
        check_import_closure(stage, qt_bin)
        smoke(stage)
        # Git metadata identifies exact CI source. A source tree with local
        # changes may be built locally but is not a published release asset.
        commit = run(["git", "rev-parse", "HEAD"], ROOT, stdout=subprocess.PIPE,
                     text=True).stdout.strip()
        status = run(["git", "status", "--porcelain", "--untracked-files=no"],
                     ROOT, stdout=subprocess.PIPE, text=True).stdout
        (stage / "BUILDINFO.txt").write_text(
            f"Studio 2.3.1 Windows x64 beta\nQt 6.8.3 MSVC 2022\n"
            "Mbed TLS 3.6.6 (GPL-2.0-or-later option), rebuilt PawnIOLib 2.0.0.\n"
            f"Git commit: {commit}\nTracked source dirty: {'yes' if status.strip() else 'no'}\n"
            "Native build and hardware-free Windows loader/GUI smoke passed.\n"
            "Physical keyboard hardware not tested. Unsigned beta.\n", encoding="utf-8")
        target = archive(stage, out)
    (out / "SHA256SUMS.txt").write_text(f"{digest(target)}  {target.name}\n",
                                       encoding="ascii")
    print(f"Package ready: {target}", flush=True)

if __name__ == "__main__":
    try:
        main()
    except Exception as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        sys.exit(1)
