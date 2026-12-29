# Upstream and runtime dependencies

K99 V3 RGB Studio is based on OpenRGB 1.1 (upstream revision
8e16de27858cf2be6af54a33ce003df74cb9fd3e).
Original project and contributors: https://openrgb.org/
Source: https://gitlab.com/CalcProgrammer1/OpenRGB
Original GNU GPL license is in LICENSE. Original notices and source headers are
retained. See README.OpenRGB.md and debian/copyright for the upstream projects.

Runtime libraries differ by build/platform. Qt is dynamically linked and
distributed under the applicable Qt open-source licenses; license notices and
exact versions from the toolchain must be retained with the binary.
- Qt: https://download.qt.io/archive/qt/ ; https://www.qt.io/licensing/open-source-lgpl-obligations
- HIDAPI: https://github.com/libusb/hidapi (upstream OpenRGB includes its Windows hotplug variant)
- libusb: https://github.com/libusb/libusb
- Mbed TLS: https://github.com/Mbed-TLS/mbedtls
- Other upstream components are listed in README.OpenRGB.md and debian/copyright.

Before publishing binaries, preserve the platform-specific runtime license
notices and versions, and provide corresponding source for the code and
redistributed GPL/LGPL components in accordance with their respective licenses.
Do not redistribute unrelated proprietary drivers or vendor firmware.

For the public K99-focused build, the unrelated Apache-2.0-only libe131 dependency and its E1.31 controller are not linked. See [Windows notices](../packaging/windows/THIRD-PARTY-NOTICES.md), [dependency source checklist](../packaging/windows/SOURCE-DEPENDENCIES.md) and [included dependency source](../third-party-sources/README.md).
