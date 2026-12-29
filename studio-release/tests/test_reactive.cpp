#include "MCHOSEK99V3Reactive.h"
#include <cassert>
#include <set>
#include <iostream>
using namespace k99v3;
static std::array<uint8_t,3> pixel(const Frame& f,int slot) { return {f[slot*3],f[slot*3+1],f[slot*3+2]}; }
int main() {
    std::set<unsigned> seen;
    for(std::size_t k=0;k<KeyCount;++k) if(KeyUsages[k]) {
        assert(seen.insert(KeyUsages[k]).second); assert(KeyForUsage(KeyUsages[k])==static_cast<int>(k));
    }
    assert(seen.size()==98 && KeyUsages[72]==0);
    assert(KeyForUsage(0)==-1 && KeyForUsage(0xFFFF)==-1);
    assert(KeyForUsage(0x29)==0 && KeyForUsage(0x04)==43 && KeyForUsage(0x2C)==70 && KeyForUsage(0x58)==98);
    Reactive effect;
    auto t=Reactive::Time{}+std::chrono::seconds(10);
    auto f=effect.Render(t);
    for(const auto& k: Layout) for(int slot:k.slots) if(slot>=0) assert(pixel(f,slot)==effect.base);
    effect.Press(0x2C,t); effect.Press(0x04,t);
    f=effect.Render(t);
    for(int slot:Layout[70].slots) assert(pixel(f,slot)==effect.accent);
    assert(pixel(f,Layout[43].slots[0])==effect.accent);
    assert(pixel(f,Layout[0].slots[0])==effect.base);
    auto mid=effect.Render(t+std::chrono::milliseconds(400));
    assert(pixel(mid,Layout[43].slots[0])==(std::array<uint8_t,3>{178,110,115}));
    effect.Press(0x04,t+std::chrono::milliseconds(400));
    f=effect.Render(t+std::chrono::milliseconds(800));
    assert(pixel(f,Layout[70].slots[0])==effect.base);
    assert(pixel(f,Layout[43].slots[0])==(std::array<uint8_t,3>{178,110,115}));
    assert(effect.Render(t+std::chrono::milliseconds(1200))==effect.Render(t+std::chrono::milliseconds(2000)));
    effect.Clear(); effect.brightness=0;
    f=effect.Render(t); for(auto b:f) assert(b==0);
    effect.brightness=50; f=effect.Render(t);
    assert(pixel(f,0)==(std::array<uint8_t,3>{50,15,95}));
    assert(ScaleBrightness(255,50)==128 && ScaleBrightness(255,150)==255 && ScaleBrightness(255,0)==0);
    std::cout<<"Reactive tests PASS: 98 standard key usages, fade, simultaneous keys, three Space LEDs, brightness.\n";
}
