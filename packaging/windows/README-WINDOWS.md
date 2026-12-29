# K99 V3 RGB Studio 2.3.1 — Windows x64 public beta

An independent, unofficial OpenRGB 1.1 fork for the MCHOSE K99 V3.
Windows 10/11 x64 are intended targets; this beta has not been validated on
physical Windows keyboard hardware. Bluetooth and other K99/K99 Pro
variants are not claimed to be supported.

## Run
1. Extract the **whole ZIP** to a writable folder. Do not run inside the ZIP.
2. Close MCHOSE M HUB, stock OpenRGB, and other RGB control tools.
3. Attach the K99 V3 by USB, or connect its 2.4 GHz receiver with the USB data
   cable disconnected.
4. Launch `OpenRGB.exe` as a normal user.
   The folder/package name and application window identify RGB Studio;
   the binary retains the upstream executable name for compatibility.
5. The first beta is unsigned; verify the archive checksum before running.
   The keyboard should not need a kernel driver, administrator permission,
   or Windows service. Do not install PawnIO just for the keyboard, do not
   rebind its HID driver with Zadig, and do not disable Windows security tools.

If animated effects work but key-reactive effects do not, check that the
hardware keyboard is in Windows mode, and report Windows build, USB vs
receiver, PID, Studio version and what failed. No key text or personal
input history is needed. Other USB devices should not trigger reactive
effects. App-local MSVC runtime DLLs are bundled when building with the
supported VS 2022 redistributable directory.

## Privacy and limitations
The application uses the upstream OpenRGB stack. Reactive modes use ephemeral
physical usages and only the selected keyboard's matched input collections.
No key text/history is persisted by the K99 V3 reactive code.
The beta does not add telemetry. Closing other RGB software is recommended
to avoid concurrent writes to the same hardware.

## Source and notices
See LICENSE and THIRD-PARTY-NOTICES.md. Obtain the matching full application
source (including build scripts) from the same public release as this ZIP.
