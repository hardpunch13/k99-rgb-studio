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
brew_prefix="$(brew --prefix)"
qt="${QT_PREFIX:-$(brew --prefix qt)}"
deploy="${MACDEPLOYQT:-$qt/bin/macdeployqt}"
[[ -x "$deploy" ]] || { echo "Set MACDEPLOYQT to the matching Qt macdeployqt tool." >&2; exit 1; }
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
deploy_args=(-always-overwrite -no-codesign "-libpath=$brew_prefix/lib")
for formula in hidapi libusb mbedtls@3; do
    formula_prefix="$(brew --prefix "$formula")"
    deploy_args+=("-libpath=$formula_prefix/lib")
done
"$deploy" "$app" "${deploy_args[@]}"
"$deploy" "$app" "${deploy_args[@]}"
[[ -f "$app/Contents/PlugIns/platforms/libqcocoa.dylib" ]] ||
    { echo "Missing Qt Cocoa platform plugin." >&2; exit 1; }
# Catch any unbundled absolute dylib dependencies or unresolved @rpath references.
python3 "$root/studio-release/repair-macos-libs.py" "$app" "$brew_prefix" "$qt"     "$(brew --prefix hidapi)" "$(brew --prefix libusb)" "$(brew --prefix mbedtls@3)"
python3 "$root/studio-release/verify-macos-bundle.py" "$app"
mkdir -p "$app/Contents/Resources/Licenses"
cp "$root/LICENSE" "$app/Contents/Resources/Licenses/OpenRGB-GPL-2.0.txt"
cp "$root/studio-release/THIRD_PARTY.md" "$app/Contents/Resources/Licenses/"
cp "$root/studio-release/licenses/"* "$app/Contents/Resources/Licenses/"
cp "$root/studio-release/BETA_README.md" "$disk/README.txt"
# Record only build dependencies, not unrelated software on the packager's Mac.
formulas="$( { printf '%s\n' qt hidapi libusb mbedtls@3; brew deps --installed qt hidapi libusb mbedtls@3; } | sort -u )"
# Preserve notices installed with directly bundled libraries (and Qt dependencies).
for formula in $formulas; do
    brew list --versions "$formula" >> "$app/Contents/Resources/Licenses/build-packages.txt"
    prefix="$(brew --prefix "$formula")"
    [[ -d "$prefix" ]] || continue
    while IFS= read -r -d '' license; do
        relative="${license#"$prefix"/}"
        target="$app/Contents/Resources/Licenses/homebrew/$formula/$relative"
        mkdir -p "$(dirname "$target")"
        cp -L "$license" "$target"
    done < <(find -H "$prefix" -maxdepth 3 -type f \( -iname 'license*' -o -iname 'copying*' -o -iname 'notice*' -o -iname 'copyright' \) -print0)
done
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
echo "Built: $dest"
echo "Ad-hoc signed beta. NOT Developer ID signed/notarized."
