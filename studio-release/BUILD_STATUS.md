# Initial beta build status — 29 Dec 2026

- Linux Debian 13 amd64: compiled with Qt 6.8.2, HIDAPI hidraw 0.14,
  GCC C++17; qmake CONFIG release, QMAKE_CXXFLAGS_RELEASE=-O1 -DNDEBUG.
  1095 compilation units; real executable and Debian package produced.
  No missing ELF dependencies/RPATH; extracted package CLI version/help
  and headless GUI startup smoke passed with device detection/network
  disabled. Model-specific udev rules validated. No physical keyboard test.
  Package version 2.3.1~beta1, SHA-256:
  4bedadea5aa78cbbc7da7d857c4d2cb877b14eeb582c52e38ebea875efe2a95a
- macOS Apple Silicon: Studio 2.3.1 owner-tested as a locally built app;
  self-contained DMG packaging scripts prepared but not executed here.
- macOS Intel: native CI workflow prepared; not built/tested here.
- Windows x64: Qt 6.8.3/MSVC 2022 native build and portable packaging workflow
  prepared; packaging unit checks passed, native compiler/loader unverified here.
- Hardware-independent controller suite: 13 C++ tests and 2 UI/source
  regression checks passed on Linux.

The release source matches all files compiled for the Linux artifact; the only
additional source change relative to the Mac owner's 2.3.1 is the Linux-only
udev rule presence/message adjustment. Release documentation and build tools
are separate. The CLI reports upstream OpenRGB 1.1.

## Public build candidate
The public build verifies native binaries on public standard GitHub Actions runners. Windows now builds Mbed TLS 3.6.6 and PawnIOLib from pinned source; the unrelated legacy E1.31 controller is excluded on every platform. These are build/dependency changes only; K99 effect and transport source remains the owner-tested 2.3.1. Publication-ready binaries are pending successful native CI. The earlier local Debian package and private CI compile evidence do not certify the new public build.
