# Community beta build status — 30 Dec 2026

**[Public release v2.3.1](../../releases/tag/beta-v2.3.1)**

| Platform | Native validation | Publication |
|---|---|---|
| Debian 13 amd64 | Compile, package, ELF dependency closure, CLI and headless GUI startup passed | [Download .deb](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_amd64.deb) |
| Windows x64 | MSVC 2022 and Qt 6.8.3 native compile; 32 PE binaries checked; CLI and GUI startup passed | [Download ZIP](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_windows-x64-beta.zip) |
| macOS Apple Silicon | Native compilation, 18 Mach-O dependency closure, ad-hoc signature, GUI startup and DMG integrity passed | [Download arm64 DMG](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_macOS_arm64_beta.dmg) |
| macOS Intel | Native compilation, dependency closure, ad-hoc signature, GUI startup and DMG integrity passed | [Download x86_64 DMG](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_macOS_x86_64_beta.dmg) |

### Verified published artifacts

- Debian 13 x64: [CI run](https://github.com/hardpunch13/k99-rgb-studio/actions/runs/52598624818). Package SHA-256 `0594274a20bd8b2ee05d8e31ab007e650d8003f5f5475fac9e153c88ccc5844b`. Exact matching app source: `dcdaf6e`.
- Windows x64: [CI run](https://github.com/hardpunch13/k99-rgb-studio/actions/runs/52604049488). ZIP SHA-256 `817203e7158b36bfefad9e55a9cb792c81351ca055e8f0ea723bd19c1c8de6cb`. Exact matching app source: `b564b6d`. Native dependencies were checked; the release includes pinned native dependency source archives and the exact Qt 6.8.3 source archives plus their hashes.
- macOS Apple Silicon: [CI run](https://github.com/hardpunch13/k99-rgb-studio/actions/runs/52620602932). DMG SHA-256 `7603412cdd95e1939f557660db8c3f0a7482bca9875cbf5c3f2c8aab545f4e7d`. Exact matching app source: `aa45a4e`. Official Qt 6.8.3, HIDAPI 0.16.0, libusb 1.0.30 and Mbed TLS 3.6.8 source archives and provenance are in the release. Ad-hoc signed, not notarized.
- macOS Intel: [CI run](https://github.com/hardpunch13/k99-rgb-studio/actions/runs/52620602932). DMG SHA-256 `fc2dc166ceeec32444eb7897e26b3bab80a260b28fbf8e598ea5ceb231b4ef4c`. Same exact app source `aa45a4e`, Qt SDK and native dependency source archives as Apple Silicon; architecture-specific provenance and SHA-256 files included. Ad-hoc signed, not notarized.
- Hardware-independent controller suite: 13 C++ tests and 2 UI/source regression checks passed on Linux.

All four published distribution binaries are community betas and have **not** been validated on physical K99 V3 hardware. Studio 2.3.1 was owner-tested as a locally built Apple Silicon Mac app. All four public package downloads were verified against the corresponding SHA-256 hashes. K99 lighting/transport code is unchanged by these packaging fixes.

The CLI reports upstream OpenRGB 1.1. Use the architecture-specific package and the SHA-256 manifest published in the release. Report device/OS details in Issues; do not post personal data.
