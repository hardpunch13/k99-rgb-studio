#include "MCHOSEK99V3Transport.h"
#include "MCHOSEK99V3Protocol.h"
#include <cassert>
#include <iostream>
using namespace k99v3;
int main() {
    assert(MatchConfig(0x3837,0x2020,L"MCHOSE K99 V3",1,0));
    assert(MatchConfig(0x3837,0x3033,L"MCHOSE K99 V3 2.4G",1,0));
    assert(!MatchConfig(0x3837,0x3033,L"MCHOSE K87S 2.4G",1,0));
    assert(!MatchConfig(0x3837,0x3033,L"MCHOSE K99 V3",1,0));
    assert(!MatchConfig(0x3837,0x3033,nullptr,1,0));
    assert(!MatchConfig(0x3837,0x3033,L"MCHOSE K99 V3 2.4G",1,6));
    assert(!MatchConfig(0x3837,0x3033,L"MCHOSE K99 V3 2.4G",12,1));
    assert(!MatchConfig(0x3837,0x3033,L"MCHOSE K99 V3 2.4G",65392,113));
    assert(!MatchConfig(0x3837,0x3033,L"MCHOSE K99 V3 2.4G",65329,116));
    assert(!MatchConfig(0x3837,0x201f,L"MCHOSE K99 V3",1,0));
    assert(!MatchConfig(0x3838,0x3033,L"MCHOSE K99 V3 2.4G",1,0));
    assert(ReportDelay(WirelessPID,5)==10 && ReportDelay(WirelessPID,99)==20 && ReportDelay(WirelessPID,12)==12);
    // Exact 54-byte color chunks from Arthur's working receiver M HUB trace.
    constexpr std::array<std::array<uint8_t,54>,8> data={{
        {91,30,171,48,13,102,51,14,107,54,15,113,58,15,120,73,20,148,59,16,123,0,0,0,201,146,255,49,13,103,48,13,102,52,14,109,0,0,0,63,17,131,55,15,114,58,16,121,62,16,129,46,13,98},
        {46,13,99,48,13,102,56,15,117,58,16,121,52,14,110,56,15,117,47,13,100,45,13,96,46,13,98,48,13,101,51,14,107,63,17,131,51,14,107,53,15,112,53,15,112,46,13,98,46,13,98,46,13,98},
        {50,14,105,60,16,126,48,13,102,0,0,0,65,17,133,47,13,100,47,13,100,48,13,102,48,13,102,0,0,0,0,0,0,0,0,0,52,14,110,49,13,103,48,13,101,47,13,100,52,14,109,60,16,126},
        {61,16,127,73,20,147,55,15,114,51,14,107,53,14,111,71,19,145,62,16,128,60,16,126,58,16,121,59,16,123,57,15,119,56,15,118,54,15,113,52,14,110,185,121,252,0,0,0,56,15,118,59,16,122},
        {58,16,121,55,15,114,54,15,113,51,14,108,49,14,104,49,14,104,52,14,109,56,15,118,64,17,132,63,17,131,104,37,188,55,15,116,51,14,108,50,14,105,56,15,118,54,15,113,62,16,129,104,37,188},
        {105,37,191,71,19,145,122,46,212,0,0,0,59,16,123,59,16,123,59,16,122,65,17,133,63,17,130,0,0,0,0,0,0,60,16,126,60,16,126,62,16,129,0,0,0,63,17,130,78,23,153,117,44,206},
        {169,102,243,53,14,111,60,16,125,62,16,128},
        {60,16,125,62,16,128}
    }};
    constexpr std::array<unsigned,8> checks={226,123,37,72,50,149,198,24};
    Frame frame{};
    for(unsigned i=0;i<8;i++) for(unsigned j=0;j<54;j++) frame[Offsets[i]+j]=data[i][j];
    for(unsigned i=0;i<8;i++) {
        const auto p=Packet(frame,Offsets[i]);
        assert(p[0]==0&&p[1]==85&&p[2]==221&&p[3]==0&&p[4]==checks[i]&&p[5]==54);
        assert(p[6]+256u*p[7]==Offsets[i]&&p[8]==0&&p[63]==0&&p[64]==0);
        for(unsigned j=0;j<54;j++) assert(p[9+j]==data[i][j]);
    }
    std::cout<<"PASS: exact 8 wireless packets, shared-receiver/other collections rejected, RF pacing bounds\n";
}
