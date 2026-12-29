// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Protocol.h"
#include <algorithm>
#include <optional>
#include <vector>

namespace k99v3 {
using Config = std::array<uint8_t,64>;
using Base = std::array<uint8_t,56>;
enum class NativeZone { Indicator, Ambient };
struct NativeSettings {
    unsigned effect, brightness, speed;
    bool rainbow;
    std::array<uint8_t,3> rgb;
};
inline unsigned ZoneOffset(NativeZone z) { return z==NativeZone::Indicator ? 24 : 44; }
inline bool Valid(const NativeSettings& s) { return s.effect<=4&&s.brightness<=100&&s.speed<=4; }
inline std::optional<NativeSettings> DecodeZone(const Config& cfg, NativeZone z) {
    auto o=ZoneOffset(z);
    if(cfg[o]>4||cfg[o+1]>100||cfg[o+2]>4||cfg[o+3]>1) return {};
    return NativeSettings{cfg[o],cfg[o+1],4u-cfg[o+2],cfg[o+3]!=0,{cfg[o+5],cfg[o+6],cfg[o+7]}};
}
inline bool EncodeZone(Config& cfg, NativeZone z, const NativeSettings& s) {
    if(!Valid(s)||!DecodeZone(cfg,z)) return false;
    auto o=ZoneOffset(z);
    cfg[o]=s.effect; cfg[o+1]=s.brightness; cfg[o+2]=4-s.speed; cfg[o+3]=s.rainbow?1:0;
    for(unsigned i=0;i<3;i++) cfg[o+5+i]=s.rgb[i];
    return true; // reserved byte o+4 remains untouched
}
// Ordered profile layout only: fail closed on unknown/legacy layouts. No profile switching.
inline std::optional<unsigned> ActiveProfile(const Base& b) {
    if(b[1]<1||b[1]>4||b[0]>=b[1]) return {};
    std::array<uint8_t,4> order{b[2],b[3],b[4],b[5]}, sorted=order;
    std::sort(sorted.begin(),sorted.end());
    if(sorted!=std::array<uint8_t,4>{0,1,2,3}) return {};
    return order[b[0]];
}
struct NativeSnapshot { unsigned profile=0; Config config{}; };
inline Report NativePacket(unsigned cmd,unsigned offset,unsigned size,const uint8_t* payload=nullptr) {
    Report p{};
    // Only vendor profile read/write commands. No arbitrary write interface.
    if(size==0||size>56||offset>255||offset+size>256) return p;
    if(cmd==4&&(offset!=0||size!=56||payload)) return p;
    if(cmd==5&&(payload||!((size==56&&offset%64==0)||(size==8&&offset%64==56)))) return p;
    if(cmd==6&&(!payload||size!=56||(offset%64!=0&&offset%64!=8))) return p;
    if(cmd!=4&&cmd!=5&&cmd!=6) return p;
    p[1]=0x55;p[2]=cmd;p[5]=size;p[6]=offset&255;p[7]=(offset>>8)&255;
    if(payload) std::copy_n(payload,size,p.begin()+9);
    unsigned sum=0; for(unsigned i=5;i<p.size();i++) sum+=p[i];p[4]=sum&255;
    return p;
}
// hidapi input on report-ID zero is normally 64 bytes; also accept explicit leading ID.
inline bool NativeReply(const uint8_t* data,std::size_t len,unsigned cmd,unsigned offset,unsigned requested,std::vector<uint8_t>& out) {
    if(len==65&&data[0]==0){++data;--len;}
    if(len!=64||data[0]!=0xAA||data[1]!=cmd||data[5]!=(offset&255)||data[6]!=(offset>>8))return false;
    unsigned checksum=0; for(unsigned i=4;i<64;i++)checksum+=data[i];
    if((checksum&255)!=data[3])return false;
    const unsigned size=data[4];
    if(size!=requested||size>56)return false;
    out.assign(data+8,data+8+size);
    return true;
}
} // namespace k99v3
