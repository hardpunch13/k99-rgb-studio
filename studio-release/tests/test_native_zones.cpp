#include "MCHOSEK99V3Zones.h"
#include <cassert>
#include <iostream>
using namespace k99v3;
int main() {
    // Genuine readback captured on the owner's K99 V3, not synthetic response.
    const std::array<uint8_t,64> before0={170,5,0,64,56,0,0,0,80,2,170,187,3,1,0,1,3,91,2,1,0,5,128,0,255,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,6,0,1,6,0,1,1,0,255,255,255,0,1,100,0,1,0,255,0,0,16,16,16,16};
    const std::array<uint8_t,64> tail={170,5,0,192,8,56,0,0,16,16,16,16,16,16,16,16};
    const std::array<uint8_t,64> ack0={170,6,0,50,56,0,0,0,80,2,170,187,3,1,0,1,3,91,2,1,0,5,128,0,255,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,6,0,1,6,0,1,1,0,255,255,255,0,2,84,2,0,0,0,255,0,16,16,16,16};
    const std::array<uint8_t,64> ack1={170,6,0,254,56,8,0,0,3,91,2,1,0,5,128,0,255,0,0,0,255,1,1,1,3,3,2,0,6,167,0,255,6,0,1,6,0,1,1,0,255,255,255,0,2,84,2,0,0,0,255,0,16,16,16,16,16,16,16,16,16,16,16,16};
    std::vector<uint8_t> v;
    Config c{};
    assert(NativeReply(before0.data(),64,5,0,56,v));
    std::copy(v.begin(),v.end(),c.begin());
    assert(NativeReply(tail.data(),64,5,56,8,v));
    std::copy(v.begin(),v.end(),c.begin()+56);
    const auto old=c;
    auto ind=DecodeZone(c,NativeZone::Indicator);
    auto amb=DecodeZone(c,NativeZone::Ambient);
    assert(ind&&amb&&ind->effect==3&&ind->brightness==3&&ind->speed==2);
    assert(amb->effect==1&&amb->brightness==100&&amb->speed==4&&amb->rainbow);
    assert(EncodeZone(c,NativeZone::Ambient,{2,84,2,false,{0,255,0}}));
    for(unsigned n=0;n<64;n++)if(n<44||n>51||n==48)assert(c[n]==old[n]);
    const auto packet0=NativePacket(6,0,56,c.data());
    const auto packet1=NativePacket(6,8,56,c.data()+8);
    assert(packet0[4]==50&&packet1[4]==254);
    for(unsigned i=1;i<64;i++) {
        assert(packet0[i+1]==ack0[i]);
        assert(packet1[i+1]==ack1[i]);
    }
    assert(NativeReply(ack0.data(),64,6,0,56,v)&&std::equal(v.begin(),v.end(),c.begin()));
    assert(NativeReply(ack1.data(),64,6,8,56,v)&&std::equal(v.begin(),v.end(),c.begin()+8));
    auto damaged=ack0;damaged[55]^=1;assert(!NativeReply(damaged.data(),64,6,0,56,v));
    assert(!NativeReply(ack1.data(),64,6,0,56,v));
    assert(!NativeReply(ack1.data(),63,6,8,56,v));
    assert(!NativeReply(ack1.data(),64,5,8,56,v));
    auto saved=c;
    assert(EncodeZone(c,NativeZone::Indicator,{2,75,3,false,{255,190,40}}));
    for(unsigned n=0;n<64;n++)if(n<24||n>31||n==28)assert(c[n]==saved[n]);
    assert(!EncodeZone(c,NativeZone::Ambient,{5,75,3,false,{0,0,0}}));
    assert(!EncodeZone(c,NativeZone::Ambient,{2,101,3,false,{0,0,0}}));
    assert(!EncodeZone(c,NativeZone::Ambient,{2,75,5,false,{0,0,0}}));
    for(unsigned profile=0;profile<4;profile++){
        auto r=NativePacket(5,profile*64,56);assert(r[2]==5);
        assert(NativePacket(5,profile*64+56,8)[2]==5);
        assert(NativePacket(6,profile*64+8,56,c.data()+8)[2]==6);
    }
    assert(NativePacket(4,0,56)[4]==56);
    assert(NativePacket(6,4,56,c.data())[1]==0);
    assert(NativePacket(0xF2,0,56,c.data())[1]==0);
    assert(NativePacket(5,256,56)[1]==0);
    assert(NativePacket(6,0,55,c.data())[1]==0);
    std::array<uint8_t,64> real_base{170,4,0,6,56,0,0,0,0,3,0,1,2,3,170,187};
    std::fill(real_base.begin()+16,real_base.end(),162);
    assert(NativeReply(real_base.data(),64,4,0,56,v));
    Base captured_base{};std::copy(v.begin(),v.end(),captured_base.begin());
    assert(ActiveProfile(captured_base)==0);
    Base b{};b[0]=1;b[1]=3;b[2]=2;b[3]=0;b[4]=1;b[5]=3;
    assert(ActiveProfile(b)==0);b[0]=3;assert(!ActiveProfile(b));
    b[0]=1;b[3]=2;assert(!ActiveProfile(b));
    std::cout<<"PASS: genuine K99 V3 readback/write ACKs, two zones, exact checksums, preserved non-zone bytes, profile validation and command allowlist\n";
}
