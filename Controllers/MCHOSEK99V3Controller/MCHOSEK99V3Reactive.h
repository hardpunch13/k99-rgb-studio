// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Protocol.h"
#include <algorithm>
#include <chrono>
namespace k99v3 {
// USB HID keyboard page 0x07, ordered by tested logical LED map.
// Fn is a firmware key and has no portable keyboard usage.
constexpr std::array<unsigned, KeyCount> KeyUsages = {{
    0x29, 0x3A,0x3B,0x3C,0x3D,0x3E,0x3F,0x40,0x41,0x42,0x43,0x44,0x45,0x4C,
    0x35,0x1E,0x1F,0x20,0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x2D,0x2E,0x2A,
    0x2B,0x14,0x1A,0x08,0x15,0x17,0x1C,0x18,0x0C,0x12,0x13,0x2F,0x30,0x31,
    0x39,0x04,0x16,0x07,0x09,0x0A,0x0B,0x0D,0x0E,0x0F,0x33,0x34,0x28,
    0xE1,0x1D,0x1B,0x06,0x19,0x05,0x11,0x10,0x36,0x37,0x38,0xE5,
    0xE0,0xE3,0xE2,0x2C,0xE6,0,0xE4,0x52,0x50,0x51,0x4F,
    0x4A,0x4D,0x4B,0x4E,0x53,0x54,0x55,0x56,0x5F,0x60,0x61,0x5C,0x5D,0x5E,0x57,
    0x59,0x5A,0x5B,0x62,0x63,0x58
}};
inline int KeyForUsage(unsigned usage) {
    if (!usage) return -1;
    auto it = std::find(KeyUsages.begin(),KeyUsages.end(),usage);
    return it==KeyUsages.end() ? -1 : static_cast<int>(it-KeyUsages.begin());
}
inline uint8_t ScaleBrightness(unsigned channel,unsigned percent) {
    return static_cast<uint8_t>((std::min(channel,255u)*std::min(percent,100u)+50u)/100u);
}
struct Reactive {
    using Clock = std::chrono::steady_clock;
    using Time = Clock::time_point;
    std::array<Time,KeyCount> expiry{};
    std::array<uint8_t,3> base{{100,30,190}}, accent{{255,190,40}};
    std::chrono::milliseconds duration{800};
    unsigned brightness=100;
    void Clear() { expiry.fill(Time{}); }
    void Press(unsigned usage,Time now) {
        const int i=KeyForUsage(usage);
        if(i>=0) expiry[static_cast<std::size_t>(i)]=now+duration;
    }
    Frame Render(Time now) const {
        Frame f{};
        const auto ms=std::max(1LL,static_cast<long long>(duration.count()));
        for(std::size_t i=0;i<KeyCount;++i) {
            const auto left=std::chrono::duration_cast<std::chrono::milliseconds>(expiry[i]-now).count();
            const auto w=std::clamp(static_cast<long long>(left),0LL,ms);
            auto mix=[&](std::size_t c){ return static_cast<uint8_t>((base[c]*(ms-w)+accent[c]*w+ms/2)/ms); };
            SetKey(f,i,ScaleBrightness(mix(0),brightness),ScaleBrightness(mix(1),brightness),ScaleBrightness(mix(2),brightness));
        }
        return f;
    }
};
}
