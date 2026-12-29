# Corresponding dependency source — publisher checklist

These public source locations and checksums are from official project
releases or exact Git source tags/commits. Attach unchanged source archive
copies under the publisher's control to the same public binary release;
include build instructions and complete matching Studio application source.
Do not present this list alone as proof that redistribution conditions
have been fulfilled. Qt specifically advises that a link to its upstream
source service is not by itself sufficient to fulfil the source-provision
obligation: https://www.qt.io/faq/qt-open-source-licensing.

| Dependency | Official corresponding source archive |
|---|---|
| Mbed TLS 3.6.6 complete release with framework | https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.6/mbedtls-3.6.6.tar.bz2 |
| PawnIOLib 2.0.0 pinned archived source | https://codeload.github.com/namazso/PawnIOLib/tar.gz/aef64eb8810d93791dd24d8c318db2e3b119b264 |
| PawnIO.Modules 0.2.11 | https://codeload.github.com/namazso/PawnIO.Modules/tar.gz/refs/tags/0.2.11 |
| libusb 1.0.27 | https://github.com/libusb/libusb/releases/download/v1.0.27/libusb-1.0.27.tar.bz2 |
| HIDAPI-hotplug 0.15.0 pinned source | https://gitlab.com/OpenRGBDevelopers/hidapi-hotplug/-/archive/238df449ecc0a56a70a3c8f4ebf46bb46857af27/hidapi-hotplug-238df449ecc0a56a70a3c8f4ebf46bb46857af27.tar.gz |
| QtBase 6.8.3 | https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.tar.xz |
| Qt5Compat 6.8.3 | https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qt5compat-everywhere-src-6.8.3.tar.xz |
| QtSvg 6.8.3 (if Qt6Svg.dll or SVG plugin included) | https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtsvg-everywhere-src-6.8.3.tar.xz |
| QtImageFormats 6.8.3 (if deployed imageformat plugins from that module) | https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtimageformats-everywhere-src-6.8.3.tar.xz |

Further Qt modules/plugins require their exact source and license notices if
present in the actual artifact. Vendor DLLs such as Microsoft's redistributable
runtime are governed by their own redistribution terms rather than GPL source
provision obligations. Explicitly verify the corresponding REDIST list for the
actual VS2022 toolchain, do not bundle non-redistributable or preview files.

Mbed TLS 3.2.1's old Apache-2.0-only headers conflict with a GPL-2.0-only
combined work under the GNU/Apache license compatibility analysis. The
pinned-source build selects the GPL-2.0-or-later alternative introduced in
later Mbed TLS releases. Preserve each OpenRGB file's actual SPDX identifier
rather than blanket-relicensing upstream code. Qt's license choices must be
checked against actual deployed modules, not inferred from an SDK name.

Primary references:
* https://www.gnu.org/licenses/quick-guide-gplv3.html
* https://apache.org/licenses/LICENSE-2.0.html
* https://www.qt.io/development/open-source-lgpl-obligations
* https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files
