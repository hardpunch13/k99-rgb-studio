#include "MCHOSEK99V3Effects.h"
#include <cassert>
#include <iostream>
#include <set>
using namespace k99v3;
static Color pix(const Frame& f,int slot){return {f[slot*3],f[slot*3+1],f[slot*3+2]};}
static constexpr int kinds[]={StaticGlow,Breathing,SpectrumCycle,SpectrumWave,GradientFlow,GradientReactive,RippleBurst,KeyComet,LivingAurora,MatrixRain,Starfield};
int main(){
    using namespace std::chrono;
    Effects e;
    const auto t=Effects::Time{}+seconds(10);
    e.Reset(t);
    const auto a=Layout[43].slots[0], space=Layout[70].slots[0];
    assert(Rainbow(0)==(Color{255,0,0}));
    assert(Rainbow(.5)==(Color{0,255,255}));
    assert(Complement({100,30,190})==(Color{120,190,30}));
    assert(Complement(Complement({100,30,190}))==(Color{100,30,190}));
    for(auto k:kinds){
        e.kind=k; e.brightness=100; e.speed=5; e.direction=1; e.Reset(t);
        const auto initial=e.Render(t);
        bool has_nonzero=false;
        for(auto n:initial) if(n) has_nonzero=true;
        assert(has_nonzero);
        for(std::size_t i=0;i<KeyCount;++i) {
            auto c=pix(initial,Layout[i].slots[0]);
            for(int slot:Layout[i].slots) if(slot>=0) assert(pix(initial,slot)==c);
        }
        // All unused device LED slots remain zero.
        std::set<int> used;
        for(auto& k9:Layout) for(int s:k9.slots) if(s>=0) used.insert(s);
        for(int s=0;s<128;++s) if(!used.count(s)) assert(pix(initial,s)==(Color{0,0,0}));
        e.brightness=0; const auto dark=e.Render(t+milliseconds(271));
        for(auto n:dark) assert(n==0);
        e.brightness=100;
        // Each autonomous animation changes over time.
        if(k!=StaticGlow&&k!=RippleBurst&&k!=KeyComet) {
            assert(initial!=e.Render(t+milliseconds(413))||initial!=e.Render(t+milliseconds(1271)));
        }
        if(NeedsInput(k)) {
            e.Reset(t); const auto idle=e.Render(t);
            e.Press(0x04,t); e.Press(0x2C,t);
            auto hit=e.Render(t);
            assert(pix(hit,a)!=pix(idle,a));
            for(int slot:Layout[70].slots) assert(pix(hit,slot)==pix(hit,space));
            auto after=e.Render(t+seconds(4));
            for(auto press:e.presses) assert(press==Effects::Time{});
            e.Reset(t); assert(after==e.Render(t+seconds(4)));
        }
        for(unsigned speed:{1u,10u}) for(unsigned dir:{0u,1u,2u,3u}) {
            e.speed=speed;e.direction=dir;e.Reset(t);
            for(int i=0;i<30;++i) {
                if(NeedsInput(k)&&i%3==0)e.Press(0x04,t+milliseconds(i*100));
                auto f=e.Render(t+milliseconds(i*100));
                assert(f.size()==384);auto report=Packet(f,330);assert(report[1]==0x55&&report[2]==0xDD);
            }
        }
        std::cout<<"PASS mode 0x"<<std::hex<<k<<std::dec<<"\n";
    }
    e.kind=GradientReactive; e.speed=5;e.direction=1;e.trail_ms=1200;e.Reset(t);
    auto idle=e.Render(t);
    e.Press(0x04,t);auto hit=e.Render(t);
    assert(pix(hit,a)==Complement(pix(idle,a)));
    e.trail_ms=250;e.Render(t+milliseconds(300));assert(e.presses[43]==Effects::Time{});
    e.kind=GradientFlow;e.Reset(t);e.speed=1;auto slow=e.Render(t+milliseconds(1000));e.speed=10;assert(slow!=e.Render(t+milliseconds(1000)));
    e.direction=0;assert(slow!=e.Render(t+milliseconds(1000)));
    e.kind=RippleBurst;e.trail_ms=2200;e.Reset(t);e.Press(0x04,t);
    auto ring0=e.Render(t);auto ring1=e.Render(t+milliseconds(350));assert(ring0!=ring1);
    e.kind=KeyComet;e.Reset(t);e.Press(0x04,t);e.tail_cells=1;auto shortTail=e.Render(t+milliseconds(350));e.tail_cells=8;assert(shortTail!=e.Render(t+milliseconds(350)));
    std::cout<<"PASS: 11 modes; palettes, 0% brightness, timing, complement, directions, trail width/length, expiry, LED isolation\n";
}
