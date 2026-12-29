#include "MCHOSEK99V3Zones.h"
#include <cassert>
#include <iostream>
using namespace k99v3;
int main() {
    // Genuine RF captures: before, tail, both ACKs, after. Flow + automatic colors.
    const std::array<uint8_t,64> before={170,5,0,200,56,0,0,0,80,2,170,187,3,1,0,1,0,22,0,1,1,5,0,255,0,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,100,0,2,6,0,1,1,0,255,255,255,0,2,84,2,0,0,0,255,0,16,16,16,16};
    const std::array<uint8_t,64> tail={170,5,0,192,8,56,0,0,16,16,16,16,16,16,16,16};
    const std::array<uint8_t,64> ack0={170,6,0,189,56,0,0,0,80,2,170,187,3,1,0,1,0,22,0,1,1,5,0,255,0,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,100,0,2,6,0,1,1,0,255,255,255,0,0,74,2,1,0,255,0,0,16,16,16,16};
    const std::array<uint8_t,64> ack1={170,6,0,137,56,8,0,0,0,22,0,1,1,5,0,255,0,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,100,0,2,6,0,1,1,0,255,255,255,0,0,74,2,1,0,255,0,0,16,16,16,16,16,16,16,16,16,16,16,16};
    const std::array<uint8_t,64> after={170,5,0,189,56,0,0,0,80,2,170,187,3,1,0,1,0,22,0,1,1,5,0,255,0,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,100,0,2,6,0,1,1,0,255,255,255,0,0,74,2,1,0,255,0,0,16,16,16,16};
    std::vector<uint8_t> v;
    Config c{};
    assert(NativeReply(before.data(),64,5,0,56,v));
    std::copy(v.begin(),v.end(),c.begin());
    assert(NativeReply(tail.data(),64,5,56,8,v));
    std::copy(v.begin(),v.end(),c.begin()+56);
    auto old=c;
    auto ambient=DecodeZone(c,NativeZone::Ambient);
    assert(ambient&&ambient->effect==2&&ambient->brightness==84&&!ambient->rainbow);
    assert(EncodeZone(c,NativeZone::Ambient,{0,74,2,true,{255,0,0}}));
    for(unsigned n=0;n<64;n++)if(n<44||n>51||n==48) assert(c[n]==old[n]);
    const auto p0=NativePacket(6,0,56,c.data()),p1=NativePacket(6,8,56,c.data()+8);
    assert(p0[4]==189&&p1[4]==137);
    for(unsigned i=1;i<64;i++){assert(p0[i+1]==ack0[i]);assert(p1[i+1]==ack1[i]);}
    assert(NativeReply(ack0.data(),64,6,0,56,v)&&std::equal(v.begin(),v.end(),c.begin()));
    assert(NativeReply(ack1.data(),64,6,8,56,v)&&std::equal(v.begin(),v.end(),c.begin()+8));
    Config actual{};
    assert(NativeReply(after.data(),64,5,0,56,v));std::copy(v.begin(),v.end(),actual.begin());
    assert(NativeReply(tail.data(),64,5,56,8,v));std::copy(v.begin(),v.end(),actual.begin()+56);
    assert(actual==c);
    assert(DecodeZone(actual,NativeZone::Ambient)->rainbow);
    assert(DecodeZone(actual,NativeZone::Ambient)->effect==0);
    // RF and USB use the same validated profile schema; no claim that extra zone LED indices are addressable.
    std::cout<<"PASS: actual RF Flow change, both exact write ACKs, readback, unrelated bytes unchanged\n";
}
