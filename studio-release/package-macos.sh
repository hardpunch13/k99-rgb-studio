#!/usr/bin/env bash
# Package a clean copy of an already-built Studio app; never modify the installed app.
set -euo pipefail
version=2.3.1
root="$(cd "$(dirname "$0")/.." && pwd)"
[[ "$(uname -s)" == Darwin ]] || { echo "macOS is required to create a DMG." >&2; exit 1; }
input="${1:-$HOME/Applications/K99V3 RGB Studio.app}"
output="${2:-$PWD/dist}"
[[ -x "$input/Contents/MacOS/OpenRGB" ]] || { echo "Missing OpenRGB executable: $input" >&2; exit 1; }
if ! strings "$input/Contents/MacOS/OpenRGB" | grep -F 'K99 V3 RGB Studio | 2.4 GHz GLW' >/dev/null; then
    echo "Expected the custom K99 Studio executable, not stock OpenRGB." >&2; exit 1
fi
if [[ "$(basename "$input")" == "K99V3 RGB Studio.app" ]]; then
    existing=$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$input/Contents/Info.plist")
    [[ "$existing" == "$version" ]] || { echo "Expected installed Studio $version; found $existing" >&2; exit 1; }
fi
mkdir -p "$output"
output="$(cd "$output" && pwd)"
qt="${QT_PREFIX:-${QT_ROOT_DIR:-}}"
[[ -n "$qt" && -d "$qt" ]] || { echo "Set QT_PREFIX to official Qt 6.8.3 SDK." >&2; exit 1; }
deploy="${MACDEPLOYQT:-$qt/bin/macdeployqt}"
if [[ ! -x "$deploy" && -x "$qt/libexec/macdeployqt" ]]; then deploy="$qt/libexec/macdeployqt"; fi
[[ -x "$deploy" ]] || { echo "Set MACDEPLOYQT to the matching QtBase macdeployqt tool." >&2; exit 1; }
arch="$(uname -m)"
lipo "$input/Contents/MacOS/OpenRGB" -verify_arch "$arch"
name="K99V3_RGB_Studio_${version}_macOS_${arch}_beta"
dest="$output/$name.dmg"
[[ ! -e "$dest" ]] || { echo "Refusing to overwrite $dest" >&2; exit 1; }
stage="$(mktemp -d "${TMPDIR:-/tmp}/k99-release.XXXXXXXX")"
trap 'rm -rf "$stage"' EXIT
disk="$stage/disk"
mkdir "$disk"
app="$disk/K99V3 RGB Studio.app"
/usr/bin/ditto "$input" "$app"
plist="$app/Contents/Info.plist"
set_plist() {
    /usr/libexec/PlistBuddy -c "Set :$1 $2" "$plist" 2>/dev/null ||
        /usr/libexec/PlistBuddy -c "Add :$1 string $2" "$plist"
}
set_plist CFBundleIdentifier local.k99v3.rgbstudio
set_plist CFBundleName "K99V3 RGB Studio"
set_plist CFBundleDisplayName "K99V3 RGB Studio"
set_plist CFBundleShortVersionString "$version"
set_plist CFBundleVersion "$version"
# Qt may need two deployment passes to follow dependencies of platform plugins.
# Supply Homebrew search paths for HIDAPI, USB and the mbedTLS v3 runtime.
# A clean build must not have a previous broad Qt deployment embedded.
# Qt Virtual Keyboard is GPLv3-only and is not required by Studio.
for directory in "$app/Contents/Frameworks" "$app/Contents/PlugIns"; do
    [[ ! -d "$directory" || -z "$(ls -A "$directory")" ]] ||
        { echo "Use a fresh, undeployed build for a public package." >&2; exit 1; }
done
# Qt 6.8.3 macdeployqt does not accept -no-codesign; signing is disabled by default.
# Sign the final repaired and verified bundle explicitly below.
deploy_args=(-always-overwrite -no-plugins "-libpath=$qt/lib")
for formula in hidapi libusb mbedtls@3; do
    formula_prefix="$(brew --prefix "$formula")"
    deploy_args+=("-libpath=$formula_prefix/lib")
done
# Qt's macdeployqt supports explicit extra executables. Stage only plugins
# required by this Widgets app (not every optional plugin in the Qt SDK).
stage_plugin() {
    local rel="$1" required="$2" source=""
    source="$qt/plugins/$rel"
    [[ -f "$source" ]] || source=""
    if [[ -z "$source" ]]; then
        [[ "$required" == no ]] && return 0
        echo "Missing required Qt plugin $rel" >&2; return 1
    fi
    mkdir -p "$app/Contents/PlugIns/$(dirname "$rel")"
    cp -L "$source" "$app/Contents/PlugIns/$rel"
    chmod u+w "$app/Contents/PlugIns/$rel"
    deploy_args+=("-executable=$app/Contents/PlugIns/$rel")
}
stage_plugin platforms/libqcocoa.dylib yes
stage_plugin styles/libqmacstyle.dylib no
for format in qgif qico qjpeg; do stage_plugin "imageformats/lib$format.dylib" no; done
stage_plugin iconengines/libqsvgicon.dylib no
stage_plugin imageformats/libqsvg.dylib no
mkdir -p "$app/Contents/Resources"
printf '[Paths]\nPrefix=.\nPlugins=PlugIns\n' > "$app/Contents/Resources/qt.conf"
# macdeployqt may auto-scan QML in cwd; run with the clean staging cwd.
(cd "$stage" && "$deploy" "$app" "${deploy_args[@]}" && "$deploy" "$app" "${deploy_args[@]}")
for framework in "$app"/Contents/Frameworks/*.framework; do
    case "$(basename "$framework")" in
      QtCore.framework|QtGui.framework|QtWidgets.framework|QtNetwork.framework|QtDBus.framework|QtOpenGL.framework|QtSvg.framework) ;;
      *) echo "Unexpected Qt framework: $framework" >&2; exit 1 ;;
    esac
done
# No optional OpenSSL backend, Qt Quick/PDF/Virtual Keyboard, or unrelated plugins.
[[ -z "$(find "$app/Contents/Frameworks" -name 'libssl*.dylib' -o -name 'libcrypto*.dylib')" ]] ||
    { echo "Unexpected bundled OpenSSL; dependency graph:" >&2; find "$app/Contents/Frameworks" "$app/Contents/PlugIns" -type f -print0 | while IFS= read -r -d '' f; do if /usr/bin/file -b "$f" | grep -q Mach-O; then otool -L "$f"; fi; done; exit 1; }
while IFS= read -r -d '' plugin; do
    case "${plugin#"$app/Contents/PlugIns/"}" in
      platforms/libqcocoa.dylib|styles/libqmacstyle.dylib|imageformats/libqgif.dylib|imageformats/libqico.dylib|imageformats/libqjpeg.dylib|iconengines/libqsvgicon.dylib|imageformats/libqsvg.dylib) ;;
      *) echo "Unexpected Qt plugin: $plugin" >&2; exit 1 ;;
    esac
done < <(find "$app/Contents/PlugIns" -type f -name '*.dylib' -print0)
[[ -f "$app/Contents/PlugIns/platforms/libqcocoa.dylib" ]] ||
    { echo "Missing Qt Cocoa platform plugin." >&2; exit 1; }
# Catch any unbundled absolute dylib dependencies or unresolved @rpath references.
python3 "$root/studio-release/repair-macos-libs.py" "$app" "$qt" "$(brew --prefix hidapi)" "$(brew --prefix libusb)" "$(brew --prefix mbedtls@3)"
python3 "$root/studio-release/verify-macos-bundle.py" "$app"
[[ -z "$(find "$app/Contents/Frameworks" -name 'libssl*.dylib' -o -name 'libcrypto*.dylib')" ]] || { echo "Unexpected OpenSSL after repair." >&2; exit 1; }
mkdir -p "$app/Contents/Resources/Licenses"
cp "$root/LICENSE" "$app/Contents/Resources/Licenses/OpenRGB-GPL-2.0.txt"
cp "$root/studio-release/THIRD_PARTY.md" "$app/Contents/Resources/Licenses/"
cp "$root/studio-release/licenses/"* "$app/Contents/Resources/Licenses/"
mkdir -p "$app/Contents/Resources/Licenses/Qt-6.8.3"
cp -R "$root/packaging/windows/licenses/Qt-6.8.3/qtbase" "$root/packaging/windows/licenses/Qt-6.8.3/qtsvg" "$app/Contents/Resources/Licenses/Qt-6.8.3/"
printf 'Qt official distribution: 6.8.3 mac clang_64 (universal SDK); native application architecture: %s\n' "$arch" > "$app/Contents/Resources/Licenses/qt-sdk.txt"
cp "$root/studio-release/BETA_README.md" "$disk/README.txt"
# Record only build dependencies, not unrelated software on the packager's Mac.
formulas="$( { printf '%s\n' hidapi libusb mbedtls@3; brew deps --installed hidapi libusb mbedtls@3; } | sort -u )"
# Preserve notices installed with directly bundled libraries (and Qt dependencies).
for formula in $formulas; do
    brew list --versions "$formula" >> "$app/Contents/Resources/Licenses/build-packages.txt"
    prefix="$(brew --prefix "$formula")"
    [[ -d "$prefix" ]] || continue
    metadata="$app/Contents/Resources/Licenses/homebrew/$formula"
    mkdir -p "$metadata"
    [[ ! -f "$prefix/INSTALL_RECEIPT.json" ]] || cp -L "$prefix/INSTALL_RECEIPT.json" "$metadata/"
    [[ ! -d "$prefix/.brew" ]] || cp -RL "$prefix/.brew" "$metadata/"
    while IFS= read -r -d '' license; do
        relative="${license#"$prefix"/}"
        target="$app/Contents/Resources/Licenses/homebrew/$formula/$relative"
        mkdir -p "$(dirname "$target")"
        cp -L "$license" "$target"
    done < <(find -H "$prefix" -maxdepth 3 -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' -o -iname 'copyright' \) -print0)
done
# List actual binaries separately from broader Homebrew dependency inventory.
find "$app/Contents/Frameworks" "$app/Contents/PlugIns" -type f -print0 |
while IFS= read -r -d '' binary; do
    if /usr/bin/file -b "$binary" | grep -q 'Mach-O'; then
        printf '%s\n' "${binary#"$app/Contents/"}"
    fi
done | sort > "$app/Contents/Resources/Licenses/bundled-binaries.txt"
cat "$app/Contents/Resources/Licenses/bundled-binaries.txt"
cat "$app/Contents/Resources/Licenses/build-packages.txt"
printf 'Git commit: %s\nQt official SDK 6.8.3\n' "$(git -C "$root" rev-parse HEAD)" > "$app/Contents/Resources/Licenses/BUILDINFO.txt"
# Beta gets only ad-hoc signing; no Apple notarization claims.
codesign --force --deep --sign - "$app"
codesign --verify --deep --strict --verbose=2 "$app"
plutil -lint "$plist"
# Dry run the actual bundled executable with fresh settings and no hardware probing.
mkdir "$stage/config"
env -u DYLD_LIBRARY_PATH -u DYLD_FRAMEWORK_PATH -u QT_PLUGIN_PATH \
    "$app/Contents/MacOS/OpenRGB" --nodetect --noautoconnect --config "$stage/config" --version
if [[ "${K99_CI_GUI_SMOKE:-0}" == 1 ]]; then
    python3 - "$app/Contents/MacOS/OpenRGB" "$stage" <<'PYSMOKE'
import os, subprocess, sys
from pathlib import Path
binary, stage = sys.argv[1:]
home=Path(stage)/"gui-home"
home.mkdir()
(Path(stage)/"gui-config").mkdir()
env={k:v for k,v in os.environ.items() if not k.startswith(("DYLD_", "QT_", "QML"))}
env["HOME"]=str(home)
env["XDG_CONFIG_HOME"]=str(home/"config")
p=subprocess.Popen([binary,"--nodetect","--noautoconnect","--config",stage+"/gui-config","--gui"],env=env)
try:
    result=p.wait(timeout=8)
    raise RuntimeError(f"GUI exited too early: {result}")
except subprocess.TimeoutExpired:
    print("GUI startup smoke passed (no hardware detection)")
finally:
    if p.poll() is None:
        p.terminate()
        try: p.wait(timeout=20)
        except subprocess.TimeoutExpired: p.kill(); p.wait()
PYSMOKE
fi
ln -s /Applications "$disk/Applications"
hdiutil create -quiet -volname "K99 V3 RGB Studio $version" -srcfolder "$disk" -format UDZO "$stage/$name.dmg"
hdiutil verify "$stage/$name.dmg"
mv "$stage/$name.dmg" "$dest"
(cd "$output" && shasum -a 256 "$name.dmg" > "$name.dmg.sha256")
# Keep build provenance accessible without mounting the DMG on a Mac.
{
    cat "$app/Contents/Resources/Licenses/BUILDINFO.txt"
    cat "$app/Contents/Resources/Licenses/qt-sdk.txt"
    printf '\nHomebrew packages:\n'
    cat "$app/Contents/Resources/Licenses/build-packages.txt"
    printf '\nActual bundled binaries:\n'
    cat "$app/Contents/Resources/Licenses/bundled-binaries.txt"
} > "$output/$name.bundle-manifest.txt"
tar -czf "$output/$name.source-provenance.tar.gz" -C "$app/Contents/Resources/Licenses" homebrew Qt-6.8.3 BUILDINFO.txt qt-sdk.txt build-packages.txt bundled-binaries.txt
echo "Built: $dest"
echo "Ad-hoc signed beta. NOT Developer ID signed/notarized."
