# Release build kit

## Native builds and CI (no real hardware required for these checks)

The source snapshot contains the fully applied Studio 2.3.1 changes and tests.
No existing installation, vendor software, or original keyboard is required
to compile it. Git metadata is required by upstream qmake; if the ZIP was
extracted outside a repository, create a local repo and a commit first. Preserve
the entire source tree, including dotfiles and bundled dependencies.

Use GitHub Actions under a repository you control. The platform build workflows
are manually executable (Actions > workflow > Run workflow) and run on
native runners. They upload workflow artifacts, not public Releases.
All jobs must complete before calling a binary build successful.
See the workflows and platform scripts for exact build dependencies.
Keep the source paired with each binary; CLI may still report the embedded
upstream OpenRGB version 1.1.

## macOS (local)

If Studio 2.3.1 is already installed on the current Mac and built with
Homebrew Qt, package its existing standalone application safely:

```bash
bash studio-release/package-macos.sh "$HOME/Applications/K99V3 RGB Studio.app" "$HOME/Downloads/K99-release"
```

This stages a separate copy; it does not overwrite your working app or settings.
If building from source instead, install matching native tools:

```bash
brew install qt hidapi libusb mbedtls@3 pkgconf
bash studio-release/build-macos.sh
```

This produces an architecture-specific drag-and-drop DMG, verifies
dynamic references, checks the code signature, runs a version smoke check
with hardware detection disabled, and writes a SHA-256 checksum.
It is an ad-hoc signed beta. Apple Developer ID and Apple notarization are
separate future release steps. Use native arm64 and Intel runners separately;
do not label a DMG universal without verifying its actual architectures.

## Hardware-free checks

```bash
bash studio-release/test.sh
```

Run the platform-specific checks and the test suite. For physical hardware,
obtain optional community feedback; compile/launch success does not establish
USB/RF/keypress compatibility or identical visual effects.

## Windows x64

Use the native GitHub Actions Windows workflow or, with MSVC 2022 and
Qt 6.8.3 msvc2022_64 installed, run `packaging\windows\build-x64.cmd`
with `QT_ROOT_DIR` pointing to the matching Qt kit (Python 3.12+ and CMake required). The script builds pinned Mbed TLS 3.6.6 and PawnIOLib from the included source archives before compiling Studio. Windows x86 is not supported. The output is a portable
ZIP with app-local runtime dependencies and its SHA-256 checksum. See
[Windows instructions](../packaging/windows/README-WINDOWS.md).

## Linux amd64

Debian 13 with Qt 6.8.2 is the initial tested compilation target. Install the
build dependencies from [the Linux workflow](../.github/workflows/k99-linux-build.yml)
then run qmake6 and make as shown. Package using
`bash packaging/linux/package-deb.sh . dist`. See
[Linux instructions](../packaging/linux/README-linux.md).

The final source contains the Linux-specific udev warning change already
applied. Do not apply `linux-udev-awareness.patch` again.

## CI — one button

Choose **Build all Studio beta packages** in GitHub Actions and click
**Run workflow**. Individual jobs for Apple Silicon, Intel Mac, Windows x64
and Debian 13 amd64 upload their artifacts, never publish a Release. A
failed job remains a blocker for its platform; download successful artifacts
only after reviewing their logs.

The public K99-focused build omits the unrelated E1.31 (sACN) controller and libe131 linkage. The K99 engine, UI, and transport code are unchanged.
