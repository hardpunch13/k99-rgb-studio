// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Reactive.h"
namespace k99v3 {
struct InputUsage {
    unsigned page=0, usage=0;
    explicit operator bool() const { return page!=0 && usage!=0; }
};
// IBM Set-1 make-code positions, independent of OS text layout.
// The Windows Raw Input API supplies Set-1 scan codes. Linux evdev's
// original KEY_* values share most nonextended positions, but extended
// positions are handled separately below.
inline InputUsage MakeCodeUsage(unsigned scan,bool extended=false,bool e1=false) {
    if(e1) return {}; // Pause is not present in the K99 V3 layout.
    if(extended) {
        switch(scan) {
            case 0x1C:return {7,0x58}; // keypad Enter
            case 0x1D:return {7,0xE4};
            case 0x35:return {7,0x54};
            case 0x38:return {7,0xE6};
            case 0x47:return {7,0x4A};
            case 0x48:return {7,0x52};
            case 0x49:return {7,0x4B};
            case 0x4B:return {7,0x50};
            case 0x4D:return {7,0x4F};
            case 0x4F:return {7,0x4D};
            case 0x50:return {7,0x51};
            case 0x51:return {7,0x4E};
            case 0x53:return {7,0x4C};
            case 0x5B:return {7,0xE3};
            case 0x5C:return {7,0xE7};
            // Common HID consumer scan codes. InputMap still decides
            // whether a physical Mac/Windows key position is known.
            case 0x10:return {12,0xB6}; // previous
            case 0x19:return {12,0xB5}; // next
            case 0x20:return {12,0xE2}; // mute
            case 0x22:return {12,0xCD}; // play/pause
            case 0x2E:return {12,0xEA};
            case 0x30:return {12,0xE9};
            default:return {};
        }
    }
    // Entries 0..0x58, zero = absent or unknown position.
    constexpr unsigned map[]={
        0,0x29,0x1E,0x1F,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2D,0x2E,0x2A,0x2B,
        0x14,0x1A,0x08,0x15,0x17,0x1C,0x18,0x0C,0x12,0x13,0x2F,0x30,0x28,0xE0,0x04,0x16,
        0x07,0x09,0x0A,0x0B,0x0D,0x0E,0x0F,0x33,0x34,0x35,0xE1,0x31,0x1D,0x1B,0x06,0x19,
        0x05,0x11,0x10,0x36,0x37,0x38,0xE5,0x55,0xE2,0x2C,0x39,0x3A,0x3B,0x3C,0x3D,0x3E,
        0x3F,0x40,0x41,0x42,0x43,0x53,0,0x5F,0x60,0x61,0x56,0x5C,0x5D,0x5E,0x57,0x59,
        0x5A,0x5B,0x62,0x63,0,0,0,0x44,0x45
    };
    return scan<sizeof(map)/sizeof(map[0])&&map[scan]?InputUsage{7,map[scan]}:InputUsage{};
}
inline bool AllowedInputUsage(InputUsage u) {
    if(u.page==7) return KeyForUsage(u.usage)>=0 || u.usage==0xE7;
    // Only the known consumer reports, not arbitrary HID functions.
    if(u.page!=12) return false;
    switch(u.usage) {
        case 0x70:case 0x6F:case 0xB6:case 0xCD:case 0xB5:
        case 0xE2:case 0xEA:case 0xE9:return true;
        default:return false;
    }
}
// evdev ABI KEY_* values (linux/input-event-codes.h). Keep this map
// portable so Windows builds and unit tests need no Linux headers.
inline InputUsage EvdevUsage(unsigned code) {
    switch(code) {
        case 96:return {7,0x58}; // KPENTER
        case 97:return {7,0xE4}; // RIGHTCTRL
        case 98:return {7,0x54}; // KPSLASH
        case 100:return {7,0xE6}; // RIGHTALT
        case 102:return {7,0x4A}; // HOME
        case 103:return {7,0x52};
        case 104:return {7,0x4B};
        case 105:return {7,0x50};
        case 106:return {7,0x4F};
        case 107:return {7,0x4D};
        case 108:return {7,0x51};
        case 109:return {7,0x4E};
        case 111:return {7,0x4C};
        case 113:return {12,0xE2};
        case 114:return {12,0xEA};
        case 115:return {12,0xE9};
        case 125:return {7,0xE3};
        case 126:return {7,0xE7};
        case 163:return {12,0xB5};
        case 164:return {12,0xCD};
        case 165:return {12,0xB6};
        case 224:return {12,0x70};
        case 225:return {12,0x6F};
        default:return MakeCodeUsage(code);
    }
}
}
