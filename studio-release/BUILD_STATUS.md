# Community beta build status — 29 Dec 2026

**[Public release v2.3.1](../../releases/tag/beta-v2.3.1)**

| Platform | Native validation | Publication |
|---|---|---|
| Debian 13 amd64 | Compile, package, ELF dependency closure, CLI and headless GUI startup passed | [Download .deb](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_amd64.deb) |
| Windows x64 | MSVC 2022 and Qt 6.8.3 native compile; 32 PE binaries checked; CLI and GUI startup passed | [Download ZIP](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_windows-x64-beta.zip) |
| macOS Apple Silicon | Locally built Studio 2.3.1 owner-tested on physical K99 V3. Initial native CI compile, bundled-library checks, GUI and DMG integrity passed | Public distribution build being verified |
| macOS Intel | Native distribution CI in progress | Pending |

### Verified published artifacts

- Debian 13 x64: [CI run](https://github.com/hardpunch13/k99-rgb-studio/actions/runs/52598624818). Package SHA-256 `0594274a20bd8b2ee05d8e31ab007e650d8003f5f5475fac9e153c88ccc5844b`. Exact matching app source: `dcdaf6e`.
- Windows x64: [CI run](https://github.com/hardpunch13/k99-rgb-studio/actions/runs/52604049488). ZIP SHA-256 `817203e7158b36bfefad9e55a9cb792c81351ca055e8f0ea723bd19c1c8de6cb`. Exact matching app source: `b564b6d`. Native dependencies were checked; the release includes pinned native dependency source archives and the exact Qt 6.8.3 source archives plus their hashes.
- Hardware-independent controller suite: 13 C++ tests and 2 UI/source regression checks passed on Linux.

Windows and Debian binaries are community betas and have **not** been validated on physical K99 V3 hardware. The public Mac builds are being checked for native startup, package integrity and dependency provenance. K99 lighting/transport code is unchanged by these packaging fixes.

The CLI reports upstream OpenRGB 1.1. Use the architecture-specific package and the SHA-256 manifest published in the release. Report device/OS details in Issues; do not post personal data.
