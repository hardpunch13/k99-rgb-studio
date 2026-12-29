#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cd "$root"
[[ "$(uname -s)" == Darwin ]] || { echo "Native macOS toolchain required." >&2; exit 1; }
qt="${QT_PREFIX:-$(brew --prefix qtbase)}"
qmake="$qt/bin/qmake"
[[ -x "$qmake" ]] || qmake="$qt/bin/qmake6"
[[ -x "$qmake" ]] || { echo "Install Qt 6 via Homebrew." >&2; exit 1; }
export PKG_CONFIG_PATH="$(brew --prefix hidapi)/lib/pkgconfig:$(brew --prefix libusb)/lib/pkgconfig:$(brew --prefix mbedtls@3)/lib/pkgconfig:${PKG_CONFIG_PATH:-}"
export SOURCE_DATE_EPOCH="$(git log -1 --format=%ct)"
# Preserve upstream qmake's revision metadata requirements.
git tag -l release_1.1 | grep -qx release_1.1 || git tag release_1.1 HEAD
qttools="$(brew --prefix qttools)"
lrelease="$qttools/bin/lrelease"
[[ -x "$lrelease" ]] || lrelease="$qttools/libexec/lrelease"
[[ -x "$lrelease" ]] || { echo "Install the matching Qt tools (lrelease)." >&2; exit 1; }
"$qmake" -query QT_VERSION
"$lrelease" -version
"$qmake" OpenRGB.pro CONFIG+=release "QT_TOOL.lrelease.binary=$lrelease"
jobs="$(sysctl -n hw.ncpu)"
[[ "$jobs" -le 6 ]] || jobs=6
make -j"$jobs"
"$root/studio-release/package-macos.sh" "$root/OpenRGB.app" "${1:-$root/dist}"
