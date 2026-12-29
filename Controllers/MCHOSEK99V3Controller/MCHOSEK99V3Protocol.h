// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace k99v3 {
constexpr std::size_t KeyCount = 99;
constexpr std::size_t DeviceSlots = 128;
constexpr std::size_t FrameBytes = DeviceSlots * 3;
constexpr std::size_t ReportBytes = 65; // hidapi leading report ID 0
using Frame = std::array<std::uint8_t, FrameBytes>;
using Report = std::array<std::uint8_t, ReportBytes>;
struct KeySlots { std::array<int,3> slots; };
constexpr std::array<KeySlots,KeyCount> Layout = {{
    {{{0, -1, -1}}},
    {{{8, -1, -1}}},
    {{{16, -1, -1}}},
    {{{24, -1, -1}}},
    {{{32, -1, -1}}},
    {{{40, -1, -1}}},
    {{{48, -1, -1}}},
    {{{56, -1, -1}}},
    {{{64, -1, -1}}},
    {{{72, -1, -1}}},
    {{{80, -1, -1}}},
    {{{88, -1, -1}}},
    {{{96, -1, -1}}},
    {{{6, -1, -1}}},
    {{{1, -1, -1}}},
    {{{9, -1, -1}}},
    {{{17, -1, -1}}},
    {{{25, -1, -1}}},
    {{{33, -1, -1}}},
    {{{41, -1, -1}}},
    {{{49, -1, -1}}},
    {{{57, -1, -1}}},
    {{{65, -1, -1}}},
    {{{73, -1, -1}}},
    {{{81, -1, -1}}},
    {{{89, -1, -1}}},
    {{{97, -1, -1}}},
    {{{105, -1, -1}}},
    {{{2, -1, -1}}},
    {{{10, -1, -1}}},
    {{{18, -1, -1}}},
    {{{26, -1, -1}}},
    {{{34, -1, -1}}},
    {{{42, -1, -1}}},
    {{{50, -1, -1}}},
    {{{58, -1, -1}}},
    {{{66, -1, -1}}},
    {{{74, -1, -1}}},
    {{{82, -1, -1}}},
    {{{90, -1, -1}}},
    {{{98, -1, -1}}},
    {{{106, -1, -1}}},
    {{{3, -1, -1}}},
    {{{11, -1, -1}}},
    {{{19, -1, -1}}},
    {{{27, -1, -1}}},
    {{{35, -1, -1}}},
    {{{43, -1, -1}}},
    {{{51, -1, -1}}},
    {{{59, -1, -1}}},
    {{{67, -1, -1}}},
    {{{75, -1, -1}}},
    {{{83, -1, -1}}},
    {{{91, -1, -1}}},
    {{{107, -1, -1}}},
    {{{4, -1, -1}}},
    {{{20, -1, -1}}},
    {{{28, -1, -1}}},
    {{{36, -1, -1}}},
    {{{44, -1, -1}}},
    {{{52, -1, -1}}},
    {{{60, -1, -1}}},
    {{{68, -1, -1}}},
    {{{76, -1, -1}}},
    {{{84, -1, -1}}},
    {{{92, -1, -1}}},
    {{{108, -1, -1}}},
    {{{5, -1, -1}}},
    {{{13, -1, -1}}},
    {{{21, -1, -1}}},
    {{{37, 53, 61}}},
    {{{77, -1, -1}}},
    {{{85, -1, -1}}},
    {{{101, -1, -1}}},
    {{{86, -1, -1}}},
    {{{109, -1, -1}}},
    {{{87, -1, -1}}},
    {{{95, -1, -1}}},
    {{{14, -1, -1}}},
    {{{22, -1, -1}}},
    {{{30, -1, -1}}},
    {{{38, -1, -1}}},
    {{{15, -1, -1}}},
    {{{23, -1, -1}}},
    {{{31, -1, -1}}},
    {{{78, -1, -1}}},
    {{{54, -1, -1}}},
    {{{62, -1, -1}}},
    {{{70, -1, -1}}},
    {{{55, -1, -1}}},
    {{{63, -1, -1}}},
    {{{71, -1, -1}}},
    {{{79, -1, -1}}},
    {{{94, -1, -1}}},
    {{{102, -1, -1}}},
    {{{110, -1, -1}}},
    {{{103, -1, -1}}},
    {{{111, -1, -1}}},
    {{{29, -1, -1}}}
}};
constexpr std::array<unsigned,8> Offsets = {{0,54,108,162,216,270,324,330}};
inline void SetKey(Frame& frame, std::size_t key, uint8_t r, uint8_t g, uint8_t b) {
    if (key >= KeyCount) return;
    for (int slot : Layout[key].slots) {
        if (slot < 0 || slot >= static_cast<int>(DeviceSlots)) continue;
        frame[slot*3] = r; frame[slot*3+1] = g; frame[slot*3+2] = b;
    }
}
inline Report Packet(const Frame& frame, unsigned offset) {
    Report p{};
    // Only the eight offsets actually observed in M HUB.
    if (offset+54 > FrameBytes) return p;
    p[1]=0x55; p[2]=0xDD; p[3]=0; p[5]=54;
    p[6]=offset&0xff; p[7]=(offset>>8)&0xff;
    for (unsigned i=0;i<54;++i) p[9+i]=frame[offset+i];
    unsigned sum=0;
    for (unsigned i=5;i<p.size();++i) sum+=p[i];
    p[4]=sum&0xff;
    return p;
}
} // namespace k99v3
