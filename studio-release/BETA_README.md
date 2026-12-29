# K99 V3 RGB Studio 2.3.1 — community beta

Unofficial, independent GPL-licensed OpenRGB 1.1 fork focused on MCHOSE K99 V3.
Not endorsed by MCHOSE or the upstream OpenRGB team. No original vendor software
or firmware is bundled. Please read the original OpenRGB hardware warning.

## Compatibility

- K99 V3 with matching GLW RGB configuration interface: USB 3837:2020
  (product "MCHOSE K99 V3"), 2.4 GHz receiver 3837:3033
  (product "MCHOSE K99 V3 2.4G"); usage page 1, usage 0.
- Uses the current machine's HID path, not a stored serial number or specific
  USB port. Other hardware revisions and descriptor differences are not verified.
- One active K99 keyboard at a time; wired configuration takes priority if
  both USB and RF are present. Disconnect USB data when testing the receiver.
- Bluetooth is not supported.
- Studio 2.3.1 was owner-tested as a local Apple Silicon macOS build. Native
  public packages for Apple Silicon, Intel Mac, Windows x64 and Debian 13
  amd64 passed compilation, packaging and hardware-free launch checks.
  The published binaries still need community validation on real keyboards.
- Close M HUB, stock OpenRGB and any other RGB software before launching Studio.

## Start

macOS: choose the arm64 DMG for Apple Silicon or x86_64 DMG for Intel,
open the DMG and drag K99V3 RGB Studio to Applications. This beta is
ad-hoc signed, not Apple Developer ID signed/notarized; Gatekeeper can block it.
Do not globally disable Gatekeeper. For a trusted downloaded build, review the
normal macOS Privacy & Security approval flow if offered.
Reactive effects require enabling Input Monitoring for the application; then
quit completely and reopen. Only matched K99 input collections are read.

Windows: extract the entire portable ZIP to a normal folder. Run OpenRGB.exe;
do not run it directly inside the ZIP. Install the official Microsoft Visual
C++ x64 runtime if the application reports it missing. The beta is unsigned
and SmartScreen may show a prompt. Moving the folder after enabling autostart
requires updating the shortcut.

Linux: install the package for its named distribution (or follow the source
build directions). Use the supplied K99-specific udev rules for both the
configuration HID interface and selected reactive input event endpoints.
Do not run the GUI as root or grant access to all input devices.

## Highlights

50 host-rendered modes, 30 curated palette families, intensity and saturation,
direction controls where appropriate, reactive press propagation including
Omni, composable backdrop and press layers, idle fade, profile support, and
temporary Keyboard Lights Off/On from the tray. Off applies to the host-rendered
main keyboard LEDs, not independent native accessory/status zones.

Host-rendered animations require Studio to remain running. Physical layout
setting must match the hardware Mac/Windows layout mode. Reactive input is
used for lighting/idle only; no key text or input history is saved or sent.
The OpenRGB base retains optional SDK/network features; do not enable a server
unless you intend to use it.

Community feedback: report OS/build/architecture, USB vs RF, VID/PID/product,
whether standard effects and reactive effects work, what failed and how
to reproduce. Do not send personal files, serial numbers or raw keystrokes.

License: GNU General Public License, version 2 or later for project code.
See LICENSE, original upstream README, and THIRD_PARTY.md. A public binary
release must be accompanied by the exact corresponding source and build scripts.
