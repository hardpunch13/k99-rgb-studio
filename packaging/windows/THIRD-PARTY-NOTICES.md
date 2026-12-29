# Third-party notices — K99 V3 RGB Studio 2.3.1 Windows x64 beta

Independent OpenRGB fork, base revision
`8e16de27858cf2be6af54a33ce003df74cb9fd3e`.
Upstream: https://gitlab.com/CalcProgrammer1/OpenRGB

The matching complete Studio source, build scripts, dependency source
archives listed below, and their checksums must be provided with the public
binary release. Preserve the original license and source headers. Libraries
have their own licensing terms. The license copies in `licenses/` form
part of this notice. No guarantees of fitness or hardware compatibility
are made. This is a community beta, not manufacturer software.

## Native libraries (release build from source or original upstream binaries)

* **Mbed TLS 3.6.6 LTS:** Copyright the Mbed TLS Contributors.
  The official 3.6.6 archive contains the full framework and dual
  Apache-2.0 OR GPL-2.0-or-later licensing. This build selects the
  GPL-2.0-or-later option for the linked application. The original source
  is unmodified; the release build compiles static MSVC x64 /MD libraries.
  See `licenses/LICENSE-mbedtls-3.6.6.txt` and
  `licenses/SOURCE-mbedtls-3.6.6.txt`.
  Source release: https://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-3.6.6
* **PawnIOLib 2.0.0:** Copyright 2025 namazso (LGPL-2.1-or-later).
  Official archived source at commit
  `aef64eb8810d93791dd24d8c318db2e3b119b264`; rebuilt using native
  MSVC x64 rather than redistributing the older opaque upstream DLL.
  See `licenses/LICENSE-PawnIOLib.txt` and
  `licenses/SOURCE-PawnIOLib.txt`.
  Source: https://github.com/namazso/PawnIOLib/tree/aef64eb8810d93791dd24d8c318db2e3b119b264
* **PawnIO Modules 0.2.11:** selected unchanged official modules
  `SmbusIntelSkylakeIMC.bin`, `LedsValve.bin`, `SmbusNCT6793.bin`,
  `SmbusI801.bin`, `SmbusPIIX4.bin`, `LpcIO.bin`.
  LGPL-2.1 license text from publisher's binary archive; each of the
  six binaries matches the official release byte-for-byte.
  https://github.com/namazso/PawnIO.Modules/releases/tag/0.2.11
  These optional modules are not needed for USB/2.4 GHz keyboard use.
  No PawnIO kernel driver, installer, signing tool or service is bundled
  or installed by Studio.
* **libusb 1.0.27:** unchanged MSVC x64 DLL, LGPL-2.1-or-later; byte-for-byte
  match with the official libusb-1.0.27.7z archive.
  https://github.com/libusb/libusb/releases/tag/v1.0.27
  See `licenses/libusb-COPYING` and original readme notice.
* **HIDAPI-hotplug 0.15.0:** Alan Ott, Signal 11 Software and
  libusb/hidapi contributors; OpenRGBDevelopers fork.
  OpenRGB's binary update commit identifies the official
  `hidapi-hotplug-0.15.0` tag
  `238df449ecc0a56a70a3c8f4ebf46bb46857af27`; the two shipped headers
  match that pinned source exactly. We use the upstream's BSD-style
  licensing alternative; retain all license alternatives and copyright
  notices. Source:
  https://gitlab.com/OpenRGBDevelopers/hidapi-hotplug/-/tree/238df449ecc0a56a70a3c8f4ebf46bb46857af27
  The DLL is unchanged from the OpenRGB base; an independent signed binary
  release/checksum was not available from the fork's release API.

## Qt and Microsoft runtime

* **Qt 6.8.3**: dynamically linked. Open-source licensing alternatives
  are specified per module/file; core QtBase, QtWidgets, QWindows,
  QtSvg and Qt5Compat source examined provides the GPL-2.0-only option
  alongside LGPL-3.0-only/GPL-3.0-only (and commercial option).
  Use the applicable GPL-2.0 licensing choice for compatible Qt modules
  in this GPL application. Keep module/third-party notices and corresponding
  Qt source archive(s) associated with the distributed modules/plugins.
  The recipient may replace the Qt DLLs with compatible builds; no
  restriction on reverse engineering solely to debug modifications to
  the linked libraries is imposed here.
  https://doc.qt.io/qt-6.8/licensing.html
  https://download.qt.io/archive/qt/6.8/6.8.3/submodules/
* **Microsoft Visual C++ 2022 runtime:** unmodified x64 redistributable DLLs
  from the installed Visual Studio redistributable directory. Microsoft
  redistribution terms apply; they are not licensed under Studio's GPL.
  https://learn.microsoft.com/en-us/visualstudio/releases/2022/redistribution
  https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files

Other upstream dependencies, copyrights and attribution remain in the
complete matching source and upstream README. For the source archive
URLs and pinned checksums see SOURCE-DEPENDENCIES.sha256 and
SOURCE-DEPENDENCIES.md (maintain copies with the release).

## Scope

This notice identifies the verified Windows dependency set. Exact Qt
plugin payload and native CI build results must be checked before publishing;
include the actual corresponding source and notices for all included modules.
The original upstream prebuilt TLS 3.2.1 and PawnIOLib binaries are not used
or redistributed by the pinned-source Windows build.
