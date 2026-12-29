#include "MCHOSEK99V3PortableInput.h"
#include "MCHOSEK99V3InputMap.h"
#include <cassert>
#include <iostream>
#include <tuple>
#include <set>
int main() {
    using namespace k99v3;
    assert(MakeCodeUsage(0x1e).usage==0x04); // A physical key
    assert(MakeCodeUsage(0x1d).usage==0xe0);
    assert(MakeCodeUsage(0x1d,true).usage==0xe4);
    assert(MakeCodeUsage(0x38).usage==0xe2);
    assert(MakeCodeUsage(0x38,true).usage==0xe6);
    assert(MakeCodeUsage(0x5b,true).usage==0xe3);
    assert(MakeCodeUsage(0x5c,true).usage==0xe7);
    assert(MakeCodeUsage(0x1c,true).usage==0x58);
    assert(MakeCodeUsage(0x1c).usage==0x28);
    assert(MakeCodeUsage(0x48,true).usage==0x52);
    assert(MakeCodeUsage(0x48).usage==0x60);
    assert(MakeCodeUsage(0x10,true).page==12);
    assert(MakeCodeUsage(0x10,true).usage==0xb6);
    assert(MakeCodeUsage(0x22,true).usage==0xcd);
    assert(MakeCodeUsage(0x30,true).usage==0xe9);
    assert(MakeCodeUsage(0x2e,true).usage==0xea);
    assert(!MakeCodeUsage(0x2a,true)); // false Shift for PrintScreen
    assert(!MakeCodeUsage(0x1d,false,true)); // Pause sequence
    assert(!MakeCodeUsage(65535));
    assert(EvdevUsage(103).usage==0x52);
    assert(EvdevUsage(96).usage==0x58);
    assert(EvdevUsage(125).usage==0xe3);
    assert(EvdevUsage(126).usage==0xe7);
    assert(EvdevUsage(164).page==12&&EvdevUsage(164).usage==0xcd);
    assert(EvdevUsage(224).usage==0x70&&EvdevUsage(225).usage==0x6f);
    assert(!EvdevUsage(272)); // BTN_LEFT (mouse)
    assert(!AllowedInputUsage({12,0x123}));
    assert(!AllowedInputUsage({0xff00,0x01}));
    assert(!AllowedInputUsage({7,0x99}));
    assert(CanonicalUsage(7,EvdevUsage(126).usage,PhysicalLayout::Mac)==0xe6);
    assert(CanonicalUsage(12,EvdevUsage(164).usage,PhysicalLayout::Mac)==0x41);
    // Every one of our physical mapped usages has a supported Windows scan
    // or Linux evdev code (except firmware-only Fn).
    std::set<unsigned> win,linux_usages;
    for(unsigned n=0;n<128;++n)for(bool e:{false,true}) {
        auto u=MakeCodeUsage(n,e);
        if(u.page==7)win.insert(u.usage);
    }
    for(unsigned n=0;n<768;++n){ auto u=EvdevUsage(n);if(u.page==7)linux_usages.insert(u.usage); }
    for(auto usage:KeyUsages)if(usage){assert(win.count(usage));assert(linux_usages.count(usage));}
    PortableHeld state;
    using E=std::tuple<unsigned,unsigned,bool>;
    std::vector<E> events;
    auto emit=[&](unsigned p,unsigned u,bool d){events.emplace_back(p,u,d);};
    state.State(1,{7,4},true,emit);
    state.State(1,{7,4},true,emit); // duplicate
    state.State(2,{7,4},true,emit); // same key from another verified collection
    state.State(1,{7,4},false,emit);
    assert(events.size()==1);
    state.State(2,{7,4},false,emit);
    state.State(2,{7,4},false,emit);
    state.State(3,{12,0xcd},true,emit);
    state.State(3,{12,0xcd},false,emit);
    state.State(4,{0xff,255},true,emit);
    assert(events==(std::vector<E>{{7,4,true},{7,4,false},{12,0xcd,true},{12,0xcd,false}}));
    state.State(1,{7,4},true,emit);state.Clear();
    state.State(1,{7,4},false,emit); // no phantom release after reset
    assert(events.size()==5);
#if defined(__linux__)
    using namespace portable_detail;
    namespace fs=std::filesystem;
    assert(NumberedName("hidraw12","hidraw")&&!NumberedName("hidraw","hidraw")&&!NumberedName("hidraw../","hidraw"));
    assert(NumberedName("event5","event")&&!NumberedName("event5foo","event"));
    assert(SameUsbIdentity("3837","3033","MCHOSE K99 V3 2.4G",WirelessPID));
    assert(!SameUsbIdentity("3837","3033","MCHOSE OTHER 2.4G",WirelessPID));
    assert(!SameUsbIdentity("3837","3033","MCHOSE K99 V3 2.4G",WiredPID));
    char templatePath[]="/tmp/k99-portable-input-XXXXXX";
    const auto p=mkdtemp(templatePath);assert(p);
    const fs::path base=p;
    auto usb=[&](fs::path root,const char* product) {
        fs::create_directories(root/"interface/hid/input/event0");
        std::ofstream(root/"idVendor")<<"3837\n";
        std::ofstream(root/"idProduct")<<"3033\n";
        std::ofstream(root/"product")<<product<<"\n";
    };
    usb(base/"port1","MCHOSE K99 V3 2.4G");
    usb(base/"port2","MCHOSE K99 V3 2.4G");
    usb(base/"port3","MCHOSE Other 2.4G");
    assert(UsbParent(base/"port1/interface/hid",WirelessPID)==base/"port1");
    assert(UsbParent(base/"port1/interface/hid/input/event0",WirelessPID)==base/"port1");
    assert(UsbParent(base/"port2/interface/hid/input/event0",WirelessPID)!=base/"port1");
    assert(UsbParent(base/"port3/interface/hid/input/event0",WirelessPID).empty());
    assert(UsbParent(base/"port1/interface/hid/input/event0",WiredPID).empty());
    assert(UsbParent(base/"missing",WirelessPID).empty());
    fs::remove_all(base);
    // Fail-closed on unverified paths; nothing outside selected device read.
    PortableInput input;
    assert(!input.Open(WirelessPID,"/dev/input/event0"));
    assert(!input.Open(WirelessPID,"/dev/hidraw999999"));
    assert(!input.Poll(0,emit));
#endif
    std::cout<<"PASS portable input: all mapped keyboard usages, consumer controls, repeats/duplicate suppression, strict selected physical identity and fail-closed paths\n";
}
