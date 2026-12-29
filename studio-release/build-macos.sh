#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
[[ "$(uname -s)" == Darwin ]] || { echo "Native macOS toolchain required." >&2; exit 1; }
qt="${QT_PREFIX:-${QT_ROOT_DIR:-}}"
[[ -n "$qt" && -d "$qt" ]] || { echo "Set QT_PREFIX to official Qt 6.8.3 SDK." >&2; exit 1; }
export QT_PREFIX="$qt"
qmake="$qt/bin/qmake"
[[ -x "$qmake" ]] || qmake="$qt/bin/qmake6"
[[ -x "$qmake" ]] || { echo "Install the official Qt 6.8.3 SDK." >&2; exit 1; }
export PKG_CONFIG_PATH="$(brew --prefix hidapi)/lib/pkgconfig:$(brew --prefix libusb)/lib/pkgconfig:$(brew --prefix mbedtls@3)/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export SOURCE_DATE_EPOCH="$(git log -1 --format=%ct)"
# Preserve upstream qmake's revision metadata requirements.
git tag -l release_1.1 | grep -qx release_1.1 || git tag release_1.1 HEAD
lrelease="$qt/bin/lrelease"
[[ -x "$lrelease" ]] || lrelease="$qt/libexec/lrelease"
[[ -x "$lrelease" ]] || { echo "Install the matching Qt tools (lrelease)." >&2; exit 1; }
[[ "$("$qmake" -query QT_VERSION)" == 6.8.3 ]] || { echo "Expected Qt 6.8.3." >&2; exit 1; }
"$lrelease" -version
"$qmake" OpenRGB.pro CONFIG+=release "QT_TOOL.lrelease.binary=$lrelease" "QMAKE_APPLE_DEVICE_ARCHS=$(uname -m)"
# Qt 6.8.3 qmake's embedded-translation resource can be scheduled before
# its generated .qm inputs on parallel macOS builds. Generate them explicitly
# before make so the RCC resource always has its exact source translations.
mkdir -p .qm
for ts in qt/i18n/OpenRGB_*.ts; do
    [[ -f "$ts" ]] || { echo "No Studio translations found." >&2; exit 1; }
    qm=".qm/$(basename "$ts" .ts).qm"
    "$lrelease" "$ts" -qm "$qm"
    [[ -s "$qm" ]] || { echo "Missing generated translation: $qm" >&2; exit 1; }
done
jobs="$(sysctl -n hw.ncpu)"
[[ "$jobs" -le 6 ]] || jobs=6
make -j"$jobs"
"$root/studio-release/package-macos.sh" "$root/OpenRGB.app" "${1:-$root/dist}"
