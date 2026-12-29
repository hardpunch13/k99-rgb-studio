// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Reactive.h"
namespace k99v3 {
enum class PhysicalLayout { Windows=0, Mac=1 };
// Translate reported HID usages back to the physical key positions in the
// experimentally mapped LED array. Do not send or modify OS key events.
inline unsigned CanonicalUsage(unsigned page,unsigned usage,PhysicalLayout layout) {
    if(page==12) {
        // Observed Consumer page reports + verified M HUB Mac row layout.
        // Windows firmware media layout has not been captured; stay conservative.
        if(layout!=PhysicalLayout::Mac) return 0;
        switch(usage) {
            case 0x70:return 0x3A; // F1 brightness -
            case 0x6F:return 0x3B; // F2 brightness +
            case 0xB6:return 0x40; // F7 previous
            case 0xCD:return 0x41; // F8 play/pause
            case 0xB5:return 0x42; // F9 next
            case 0xE2:return 0x43; // F10 mute
            case 0xEA:return 0x44; // F11 volume -
            case 0xE9:return 0x45; // F12 volume +
            default:return 0;     // notably 0xffffffff array release
        }
    }
    if(page!=7) return 0;
    if(layout==PhysicalLayout::Mac) {
        switch(usage) {
            case 0xE2:return 0xE3; // physical Win
            case 0xE3:return 0xE2; // physical Alt
            case 0xE7:return 0xE6; // physical right Alt
            default:break;
        }
    }
    return KeyForUsage(usage)>=0?usage:0;
}
}
