# Studio 2.0 portable input backend

Implemented files:
- `Controllers/MCHOSEK99V3Controller/MCHOSEK99V3PortableInput.h` (header-only platform backends)
- `Controllers/MCHOSEK99V3Controller/MCHOSEK99V3PortableInputMap.h` (raw physical usages)
- `tests/test_portable_input.cpp` (portable map + selected-device tests)

API: call `PortableInput::Open(pid, config_path)` from the worker on the selected reactive mode. Pass the original hidapi configuration collection path. Never call it for an unrelated transport. Call `Poll(timeout_ms, [](unsigned page, unsigned usage, bool pressed){ ... })` outside the transport mutex. Pass raw HID usages through the existing `CanonicalUsage(page,usage,physical_layout)` before lighting effects. No events are injected, grabbed, logged, saved, or forwarded. `Poll=false` means clear ephemeral held-state, close input and recover/reopen on a deliberate retry. `Close` on mode change and shutdown. Always execute Open/Poll/Close on the same thread.

Windows: Raw Input requires class registration to receive keyboard/media messages, even while the Studio app isn't focused. The app reads only a RAWINPUTHEADER for unrelated hardware. Payload is read only after membership in a fixed allowlist of keyboard or Consumer Control handles, all bound via SetupAPI/Configuration Manager to the *same physical USB ancestor* as the known configuration collection; the configuration collection's exact model identity is independently verified. Existing process-wide registrations are not overridden. Unsupported/reused/removed devices fail closed. No low-level/global keyboard hook. No scan-to-text conversion. Add `win32:LIBS += -lsetupapi -lcfgmgr32 -lhid -luser32` to qmake (MSVC pragmas provided). Compile and run on Windows SDK, then test physical USB/RF, other keyboard typing, concurrent apps, sleep/removal and media keys. Actual Windows compilation/hardware not available in Linux cloud.

Linux: supports hidapi **hidraw** path `/dev/hidrawN`, requires selected USB's exact product, vendor and product ID and same canonical physical USB ancestor for input endpoints. Verifies sysfs device number and evdev IDs post-open. Read-only nonblocking EV_KEY, no exclusive grabbing; no broad /dev/input scans of event payload. Unknown/failed paths and insufficient permissions fail closed. Use desktop-managed logind ACLs or model-specific device permissions, never world-readable event devices, sudo app or broad input group membership. libusb-only paths and Bluetooth are intentionally unsupported. Linux header and tests compile on g++ C++17; actual physical Linux hardware test remains necessary.

macOS: keep verified existing IOHID manager (both 1:6 interfaces, exact VID/PID/product). 

Validation run:
```bash
g++ -std=c++17 -Wall -Wextra -Werror -IControllers/MCHOSEK99V3Controller ../tests/test_portable_input.cpp -o /tmp/k99-portable-input-unit
/tmp/k99-portable-input-unit
```
PASS every supported physical key on both maps; consumer codes; repeated and duplicate reports; release/reset; strict identity across simulated same-model ports and mismatched model; invalid-path fail-closed. No Windows SDK or connected Linux keyboard available; never represent either backend as hardware-verified.
