#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-2.0-or-later
# Debian 13 amd64 package for an already-built K99 V3 RGB Studio Qt6 executable.
set -euo pipefail
if [[ $# != 2 ]]; then echo "Usage: $0 SOURCE_DIR OUTPUT_DIR" >&2; exit 64; fi
src=$(realpath "$1")
mkdir -p "$2"
out=$(realpath "$2")
here=$(cd -- "$(dirname -- "$0")" && pwd)
[[ -f "$src/openrgb" && -x "$src/openrgb" ]] || { echo "Missing built executable: $src/openrgb" >&2; exit 1; }
readelf -h "$src/openrgb" | grep 'Advanced Micro Devices X86-64' >/dev/null || { echo 'Expected amd64 Linux ELF' >&2; exit 1; }
readelf -d "$src/openrgb" | grep 'libQt6Core.so.6' >/dev/null || { echo 'Expected Qt6 build' >&2; exit 1; }
readelf -d "$src/openrgb" | grep 'libhidapi-hidraw.so.0' >/dev/null || { echo 'Expected hidraw backend, not libusb HIDAPI' >&2; exit 1; }
if readelf -d "$src/openrgb" | grep -E '\((RPATH|RUNPATH)\)' >&2; then
  echo 'Unexpected RPATH/RUNPATH: this distribution package must use system libraries.' >&2; exit 1
fi
stage=$(mktemp -d)
chmod 0755 "$stage"
trap 'rm -rf -- "$stage"' EXIT
install -Dm755 "$src/openrgb" "$stage/usr/bin/k99v3-rgb-studio"
strip --strip-unneeded "$stage/usr/bin/k99v3-rgb-studio"
install -Dm644 "$here/60-k99v3-rgb-studio.rules" "$stage/usr/lib/udev/rules.d/60-k99v3-rgb-studio.rules"
install -Dm644 "$here/k99v3-rgb-studio.desktop" "$stage/usr/share/applications/k99v3-rgb-studio.desktop"
install -Dm644 "$src/qt/org.openrgb.OpenRGB.png" "$stage/usr/share/icons/hicolor/128x128/apps/k99v3-rgb-studio.png"
install -Dm644 "$src/LICENSE" "$stage/usr/share/doc/k99v3-rgb-studio/LICENSE"
install -Dm644 "$src/debian/copyright" "$stage/usr/share/doc/k99v3-rgb-studio/copyright"
install -Dm644 "$here/README-linux.md" "$stage/usr/share/doc/k99v3-rgb-studio/README-linux.md"
mkdir -p "$stage/DEBIAN"
cat > "$stage/DEBIAN/control" <<CONTROL
Package: k99v3-rgb-studio
Version: 2.3.1~beta1
Architecture: amd64
Maintainer: K99 V3 RGB Studio community build <noreply@example.invalid>
Section: utils
Priority: optional
Installed-Size: $(du -sk -- "$stage" | cut -f1)
Depends: libc6 (>= 2.41), libstdc++6 (>= 14), libgcc-s1, libqt6core6t64 (>= 6.8.2), libqt6dbus6 (>= 6.8.2), libqt6gui6 (>= 6.8.2), libqt6widgets6 (>= 6.8.2), qt6-qpa-plugins (>= 6.8.2), libusb-1.0-0, libhidapi-hidraw0 (>= 0.14), libmbedtls21, libmbedcrypto16, libmbedx509-7, udev
Recommends: qt6-wayland
Homepage: https://openrgb.org/
Description: Unofficial K99 V3 RGB lighting studio (OpenRGB fork)
 K99 V3 RGB Studio is a community-built OpenRGB fork with experimental
 MCHOSE K99 V3 wired and 2.4 GHz receiver lighting effects and profiles.
 This package targets Debian 13 amd64, not every Linux distribution.
CONTROL
for hook in postinst postrm; do
cat > "$stage/DEBIAN/$hook" <<'HOOK'
#!/bin/sh
set -e
# Reconnect the attached K99 or receiver after installation/removal.
# Reload the rules only; avoid a generic device trigger on unrelated hardware.
if command -v udevadm >/dev/null 2>&1; then
  udevadm control --reload-rules >/dev/null 2>&1 || true
fi
exit 0
HOOK
chmod 0755 "$stage/DEBIAN/$hook"
done
artifact="$out/K99V3_RGB_Studio_2.3.1_amd64.deb"
dpkg-deb --root-owner-group -Zxz --build "$stage" "$artifact"
dpkg-deb --info "$artifact"
(cd "$out"; sha256sum "$(basename "$artifact")" > "$(basename "$artifact").sha256")
