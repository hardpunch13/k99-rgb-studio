<div align="center">

<img src="assets/hero.png" alt="K99 V3 RGB Studio 2.3.1 — stylized keyboard displaying a frame from the Studio C++ effect engine" width="100%">

**An independent, open-source RGB studio for the MCHOSE K99 V3.**

**v2.3.1 · Community Beta** · USB + 2.4 GHz · GNU GPL-2.0-or-later

[**Download macOS Apple Silicon**](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_macOS_arm64_beta.dmg) · [**Download macOS Intel**](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_macOS_x86_64_beta.dmg) · [**Download Windows x64**](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_windows-x64-beta.zip) · [**Download Debian 13 x64**](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_amd64.deb) · [**All Releases**](../../releases/tag/beta-v2.3.1)

[**User Guide**](studio-release/BETA_README.md) · [**Build from Source**](studio-release/BUILD.md) · [**Report an Issue**](../../issues)

</div>

---

## Make your own lighting

Choose a perfectly still color, turn a keystroke into a moving light trail, or combine a live background with an independent reactive effect. Studio is a focused, community-built OpenRGB 1.1 fork that gives the compatible K99 V3 configuration interface an extensive **host-rendered** effects engine. There is no custom firmware to flash.

| **50** keyboard modes | **30** palette families | **504** layered combinations |
| :---: | :---: | :---: |
| Static, animated, and key-reactive effects | Adjust intensity and saturation to taste | 14 backgrounds × 36 reactive overlays |

### See the engine in motion

<table>
  <tr>
    <td width="50%" align="center">
      <img src="assets/starfield.gif" alt="Starfield, Supernova palette; animated simulation" width="100%"><br>
      <sub><b>Starfield</b> — Supernova palette</sub>
    </td>
    <td width="50%" align="center">
      <img src="assets/ripple.gif" alt="Ripple Burst, Ultraviolet palette with Omni direction; animated simulation" width="100%"><br>
      <sub><b>Ripple Burst</b> — outward from each simulated press</sub>
    </td>
  </tr>
  <tr>
    <td colspan="2" align="center">
      <img src="assets/composer.gif" alt="Matrix Rain backdrop with independent Neon Echo reaction; animated simulation" width="75%"><br>
      <sub><b>Layered Effect Composer</b> — Matrix Rain + Neon Echo</sub>
    </td>
  </tr>
</table>

The images above are **hardware-free simulations generated from the actual Studio C++ frame renderer** with deterministic synthetic keypresses and illustrative keycaps. They are not photographs, UI screenshots, or calibrated predictions of LED appearance. [Reproduce the previews](#reproduce-the-previews).

## What's inside

- **Reactive lighting:** 36 reactive overlays, including fading keys, ripples, moving comets, fireworks, spirals, heat accumulation and hold-and-fade.
- **Color Palettes:** 30 curated color families, adapted to each effect's color roles, with live swatches and separate intensity and saturation controls. Existing manual color selection stays available.
- **Press direction:** 32 propagating effects support **Left · Right · Up · Down · Omni (from the pressed key)** and **Original**. Key-local effects do not offer irrelevant directions. Hybrid modes can control their background and press directions independently.
- **Layered Effect Composer:** mix independent background and reaction effects, each with its own speed and colors. Control reaction strength, overall brightness, trail lifetime and applicable direction; automatic complementary press color is optional.
- **Save profiles:** preserve colors, modes, and Composer settings in named software profiles. Existing Studio mode names and IDs remain stable.
- **Desktop convenience:** quick colors, temporary Keyboard Lights Off/On from the tray, autostart, idle fade, and automatic reconnect. Temporary blackout applies to the host-rendered main keys, not independent native accessory LEDs.
- **Separate native zones:** read and explicitly apply supported Status Bar and Ambient lighting settings through the native configuration interface, separately from main-key host-rendered effects.

## Get Studio

This is a **community beta**, not a firmware installer or an official MCHOSE product. The [v2.3.1 community beta release](../../releases/tag/beta-v2.3.1) is live with verified packages for macOS Apple Silicon and Intel, Windows x64, and Debian 13 amd64. Only download the package matching your platform. If a package is not shown in Releases, it has not been published; the source and build kit are available in this repository.

| Platform | Download / status | Validation and install notes |
| --- | --- | --- |
| macOS Apple Silicon | [arm64 DMG](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_macOS_arm64_beta.dmg) | Native build, dependency closure, signature, GUI startup and DMG integrity passed. Ad-hoc signed / not notarized. Studio was previously owner-tested as a local build; see the [user guide](studio-release/BETA_README.md). |
| macOS Intel | [x86_64 DMG](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_macOS_x86_64_beta.dmg) | Native build, dependency closure, signature, GUI startup and DMG integrity passed. Ad-hoc signed / not notarized; physical keyboard validation is still required. |
| Windows x64 | [Portable ZIP](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_windows-x64-beta.zip) | Native build, dependency closure and GUI launch passed. Experimental on physical hardware; extract the **whole** ZIP, then run OpenRGB.exe. |
| Linux amd64 | [Debian 13 .deb](../../releases/download/beta-v2.3.1/K99V3_RGB_Studio_2.3.1_amd64.deb) | Native executable and package compiled; headless launch and CLI smoke checks passed. Physical keyboard validation is still required. |

The current native build and publication report is available in [Build status](studio-release/BUILD_STATUS.md). A successful compile or a headless launch does **not** establish working USB/RF device detection or reactive input on physical hardware. Only install packages for your platform and architecture, and compare the SHA-256 checksum provided with each published binary.

### Quick start

1. Close M HUB, stock OpenRGB, and other apps driving your keyboard lighting.
2. Connect the compatible K99 V3 by USB **or** its 2.4 GHz receiver. When testing RF, disconnect the USB data cable.
3. Launch Studio and select your K99 V3. Match **Physical keyboard mode (LED mapping)** to the keyboard's hardware Mac/Windows layout setting.
4. Choose a mode and open **Color Palettes...**. Set intensity and saturation before clicking a palette to apply.
5. For independent background + reaction effects, open **Layered Effect Composer...**, enable it, and select each layer.
6. Save a named profile once the result looks right. Use the tray for quick colors or temporary lights off/on while Studio keeps running.

For macOS, enable **Input Monitoring** for Studio if you want reactive effects, then fully quit and reopen the app. Beta packages may be ad-hoc signed/not notarized on macOS, or unsigned on Windows. Do not globally disable operating-system security checks. Linux users should install the supplied narrowly scoped K99 udev rules; do not run the GUI as root.

## Complete mode catalog

<details>
<summary><b>50 modes — exact Studio labels and what they do</b></summary>

### Foundation modes (13)

| # | Mode | Behavior |
|---:|---|---|
| 1 | Direct | Individual key colors; optional uniform fill |
| 2 | Dual Color Reactive (Mac) | Two-color fading key reaction; legacy name retained for profiles |
| 3 | Static Glow | Steady color across the keyboard |
| 4 | Breathing | Smooth pulse between two colors |
| 5 | Spectrum Cycle | Rainbow through time |
| 6 | Spectrum Wave | Moving rainbow field |
| 7 | Gradient Flow | Two-color traveling gradient |
| 8 | Gradient Reactive - Auto Complement | A moving gradient with complementary press flashes |
| 9 | Ripple Burst | Expanding pulse from the pressed key |
| 10 | Key Comet Trail | Moving comet with an adjustable trailing length |
| 11 | Living Aurora | Animated aurora with soft touch glow |
| 12 | Matrix Rain | Flowing streaks through the keyboard |
| 13 | Starfield | Individual twinkling stars |

### Additional reactive modes (31)

| # | Mode | Behavior |
|---:|---|---|
| 14 | Matrix Rain Reactive | Moving rain plus a reactive echo |
| 15 | Starfield Reactive | Twinkling background with a local constellation burst |
| 16 | Aurora Shockwave | Aurora backdrop with an expanding shockwave |
| 17 | Reactive Spectrum | Moving spectrum and a short complementary halo |
| 18 | Ember Heatmap | Repeated presses build decaying heat and a local halo |
| 19 | Fire Spread | Flickering ignition plumes |
| 20 | Ice Crystal Bloom | Radiating crystalline spokes |
| 21 | Ocean Echo | Damped water-like waves |
| 22 | Plasma Spiral | Rotating spiral lobes |
| 23 | Lightning Trace | Zigzag paths and branching bolts |
| 24 | Circuit Trace | Angular routes with perpendicular branches |
| 25 | Cross Pulse | Impulses along crossing axes |
| 26 | Column Pulse | Expanding elastic pillar |
| 27 | Row Sweep | Paired moving heads |
| 28 | Rainbow Ripple | Broken rainbow ring with spiral wake |
| 29 | Neon Echo | Three staggered neon echoes |
| 30 | Negative Pulse | Darkening shadow with a soft rim |
| 31 | Pixel Shock | Expanding square pulses |
| 32 | Diamond Wave | Angular diamond bands with luminous corners |
| 33 | Twin Comet | Two traveling comet trails |
| 34 | Key Bloom | Defined, expanding petals |
| 35 | Hold and Fade | Accent stays while held, fades after release |
| 36 | Diagonal Streak | Diagonal light streaks |
| 37 | Rain Cascade | Multiple delayed droplets |
| 38 | Orbiting Sparks | Rotating and dispersing sparks |
| 39 | Fireworks | Multiple expanding sparks |
| 40 | Magnetic Field | Curved field arcs |
| 41 | Pulse Grid | Phased checkerboard pulses |
| 42 | Reactive Sand | Descending / outward scattering grains |
| 43 | Reactive Zen | Soft, calming field response |
| 44 | Reactive Waveform | Traveling sine-wave response |

### Additional autonomous modes (6)

| # | Mode | Behavior |
|---:|---|---|
| 45 | Diagonal Prism | Three-color diagonal traveling prism |
| 46 | Center Out | Symmetric bands from the center |
| 47 | Scanner | Ping-pong scanner with a glow trail |
| 48 | Firefly Drift | Drifting luminous particles |
| 49 | Polar Vortex | Rotating angular color field |
| 50 | Ocean Tide | Layered rolling surf |

</details>

## The 30 palette families

<details>
<summary><b>Browse every named color combination</b></summary>

| Family group | Curated combinations |
|---|---|
| Purple | Ultraviolet · Cyberpunk Gold · Grape & Lime |
| Water | Electric Ocean · Lagoon & Coral · Sapphire & Amber |
| Ember | Inferno · Blue Flame · Crimson & Ice |
| Nature | Forest & Gold · Toxic Matrix · Jungle & Orchid |
| Cosmic | Nebula · Cosmic Plasma · Supernova |
| Neon | Synthwave · Laser Arcade · Neon Tokyo |
| Frost | Arctic Spark · Frozen Berry · Glacier & Copper |
| Sunset | Miami Sunset · Papaya Sky · Cherry & Mint |
| Circuit | Glitch Green · Photon Grid · Red Alert |
| Sand | Golden Hour · Saffron & Teal · Desert Rose |

A palette's specific RGB colors depend on the selected effect's roles; the same family can supply a shadow, a field, or a highlight. Identical projected palettes are deduplicated. Fixed-spectrum modes use speed/brightness presets instead of misleading editable RGB slots. **Intensity** controls RGB output while **saturation** changes the colorfulness of the palette; neither requires changing the palette family.

</details>

## Compatibility and known limits

| | Supported scope / caveat |
|---|---|
| **Keyboard** | MCHOSE K99 V3 with matching GLW RGB configuration interface. Other revisions or variants are not verified. |
| **USB** | VID:PID **3837:2020**, product MCHOSE K99 V3 |
| **2.4 GHz** | VID:PID **3837:3033**, product MCHOSE K99 V3 2.4G |
| **Bluetooth** | Not supported |
| **Multiple keyboards** | One active K99 keyboard at a time; wired configuration takes priority |
| **Host effects** | Studio must remain running for animations and key reactions; they are not flashed into keyboard memory |
| **Idle & other zones** | Hardware-sleep stream pause is experimental; native status/accessory zones are independent |
| **Physical mapping** | Match the Mac/Windows hardware layout setting. Fn is not a portable keyboard usage. |
| **Input/privacy** | Reactive input is used for lighting and idle; key text and input history are not saved or sent. The OpenRGB base retains optional SDK/network features; only enable them intentionally. |

Studio is focused on the K99 V3. The public build omits the unrelated legacy E1.31 (sACN) network LED controller; it is not intended as a full replacement for upstream OpenRGB.

As with upstream OpenRGB, software talks directly to hardware configuration interfaces. Read the upstream [hardware warning and project documentation](README.OpenRGB.md). No manufacturer affiliation, firmware bundling, or manufacturing guarantees are implied. Native zone edits are separate explicit operations, not writes performed on each animation frame.

## Build, test, contribute

- [Build instructions](studio-release/BUILD.md) and [current beta build status](studio-release/BUILD_STATUS.md)
- [Beta user and feedback guide](studio-release/BETA_README.md)
- [Portable reactive input validation](studio-release/PORTABLE_INPUT_VALIDATION.md)
- [Hardware-independent test results](studio-release/test-results-linux.txt)

Run the hardware-independent suite from the repository root:

```bash
bash studio-release/test.sh
```

This suite checks frame encoding, LED isolation, transport pacing, reactive state, palettes, 160 direction trajectories, 504 Composer combinations and other regression cases. It does not replace physical keyboard tests.

Please use [Issues](../../issues) for feedback. Include your OS, version and architecture, Studio version, USB/RF connection, VID/PID/product name, expected behavior, actual behavior, and reproduction steps. Avoid posting serial numbers, raw keystrokes or personal data.

### Reproduce the previews

The illustration generator uses Studio's own C++17 effect/composition headers. No keyboard, HID access, or firmware commands are involved.

```bash
python3 -m pip install Pillow
python3 tools/render_previews.py --source .
```

See [the renderer](tools/render_previews.cpp) and [the image/animation generator](tools/render_previews.py). The colors and timings originate in the actual simulated RGB frames; geometry, keycap shading and lighting glow are illustrative.

## Credits and license

**Project idea, product direction and physical testing:** [Arthur (@hardpunch13)](https://github.com/hardpunch13)
**Implementation:** Rocket (ChatGPT), working together with Arthur.

Built on [OpenRGB](https://openrgb.org/) 1.1 and the work of its contributors, upstream commit 8e16de27858cf2be6af54a33ce003df74cb9fd3e. Original copyright notices and [upstream README](README.OpenRGB.md) are preserved.

Project code is licensed under the **GNU General Public License, version 2 or later**. See [LICENSE](LICENSE) and [third-party license information](studio-release/THIRD_PARTY.md). Any distributed binaries must be accompanied by the exact corresponding source and build scripts under applicable license terms.

This project is independent and is not affiliated with or endorsed by MCHOSE or the upstream OpenRGB project.
