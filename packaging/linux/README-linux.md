# K99 V3 RGB Studio 2.3.1 beta — Debian Linux amd64

Unofficial, community-built OpenRGB fork for the MCHOSE K99 V3; not an MCHOSE product. The package is built for Debian 13 (trixie) amd64 with Qt 6.8 and HIDAPI hidraw. Other Linux distributions/architectures are **not verified** and may require a source build; this is not a universal AppImage. The K99 V3 hardware/device discovery and live effects still need real Linux community testing.

## Install

From the directory containing the `.deb`:

```sh
sudo apt install ./K99V3_RGB_Studio_2.3.1_amd64.deb
```

Disconnect and reconnect the keyboard or 2.4 GHz receiver, then launch **K99 V3 RGB Studio** from your desktop or run `k99v3-rgb-studio`. Run as your regular user. Do **not** run the application as root, add yourself to the general `input` group, or change permissions of all `/dev/input/event*` nodes. Close MCHOSE M HUB / OpenRGB or other RGB software before use. If no keyboard is found, launch Studio again after reconnecting it or use its manual rescan action: this package uses standard HIDAPI hidraw rather than the optional hotplug extension.

The package installs `60-k99v3-rgb-studio.rules` under `/usr/lib/udev/rules.d`. It tags only matching K99 V3 wired / 2.4 GHz USB product names and IDs, allowing access for the active local seat. Reactive modes use read-only events belonging to the matching physical USB parent; if input access is unavailable, the rest of the lighting features can still be tried. Bluetooth is not supported. An unrelated upstream I2C warning is possible on systems lacking I2C permissions; neither the K99 RGB protocol nor reactive modes need access to those buses.

Do not start upstream OpenRGB and Studio concurrently; they can contend for the same USB device. The package does not install a system-wide service or change upstream OpenRGB files. Studio's own configuration directory is `${XDG_CONFIG_HOME:-$HOME/.config}/K99V3 RGB Studio`.

## Uninstall

Disable **Start at Login** in Studio first, then:

```sh
sudo apt remove k99v3-rgb-studio
```

User profiles are deliberately retained. Reconnect the keyboard/receiver to drop any prior transient udev ACLs. If Studio is unable to start for you to disable its autostart, remove only Studio's corresponding desktop entry from `~/.config/autostart/`.

## Build and license

Use the exact corresponding source provided with this release. In Debian 13, install `build-essential git pkg-config qt6-base-dev qt6-base-dev-tools qt6-l10n-tools qmake6 libusb-1.0-0-dev libhidapi-dev libmbedtls-dev` and run `qmake6 OpenRGB.pro && make -j$(nproc)` in the source directory. Use `packaging/linux/package-deb.sh` to stage the compiled binary and same udev rules. The project is GPL-2.0-or-later and includes upstream notices; Qt, HIDAPI and the other dependency packages are installed via your distribution package manager.
