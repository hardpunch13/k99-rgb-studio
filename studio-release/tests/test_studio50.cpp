#include "MCHOSEK99V3Effects.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <set>
#include <unordered_set>
using namespace k99v3;
static Color pix(const Frame& f,int slot){return {f[slot*3],f[slot*3+1],f[slot*3+2]};}
static uint64_t hashFrame(uint64_t h,const Frame& f){ for(auto b:f){ h^=b;h*=1099511628211ULL; }return h; }
int main(){
    using namespace std::chrono;
    const auto t=Effects::Time{}+seconds(10);
    Effects e;
    const std::array<Color,3> samePalette={{{35,12,70},{70,190,230},{255,175,35}}};
    std::set<int> ids;
    std::set<std::string> names;
    std::set<uint64_t> patterns;
    std::set<int> used;
    for(auto& k:Layout)for(int slot:k.slots)if(slot>=0)used.insert(slot);
    int input_count=0;
    for(const auto& mode:ExtraModes){
        assert(ids.insert(mode.id).second && names.insert(mode.name).second);
        assert(mode.id>=MatrixReactive&&mode.id<=OceanTide&&mode.colors<=3);
        if(NeedsInput(mode.id))++input_count;
        e.kind=mode.id;e.palette=mode.palette;e.speed=4;e.direction=1;e.trail_ms=1100;e.brightness=100;e.Reset(t);
        const auto initial=e.Render(t);
        // Actual default palettes must provide visible color.
        bool any=false;for(auto b:initial)any|=b!=0;assert(any);
        if(NeedsInput(mode.id)){
            e.Press(0x04,t);e.Press(0x2C,t);
            auto first=e.Render(t);
            assert(first!=initial);
            if(mode.id==KeyHold)e.Release(0x04,t+milliseconds(150));
            if(mode.id==KeyHold)e.Release(0x2C,t+milliseconds(150));
            for(auto k:e.presses) (void)k;
        }
        // Hash normalized palette trajectories, ensuring different motion not just different colors.
        e.palette=samePalette;e.Reset(t);
        uint64_t h=1469598103934665603ULL;
        for(int frame=0;frame<24;++frame){
            auto now=t+milliseconds(frame*83);
            if(frame==1||frame==4){e.Press(0x04,now);e.Press(0x2C,now);}
            if(frame==7){e.Press(0x27,now);e.Release(0x04,now);e.Release(0x2C,now);}
            if(frame==11)e.Release(0x27,now);
            const auto f=e.Render(now);
            for(const auto& key:Layout){
                const auto color=pix(f,key.slots[0]);
                for(int slot:key.slots)if(slot>=0)assert(pix(f,slot)==color);
            }
            for(int slot=0;slot<128;++slot)if(!used.count(slot))assert(pix(f,slot)==(Color{0,0,0}));
            h=hashFrame(h,f);
        }
        assert(patterns.insert(h).second);
        e.brightness=0;const auto off=e.Render(t+seconds(2));for(auto b:off)assert(b==0);e.brightness=100;
        // A wide range of user settings and maximal simultaneous physical key presses.
        for(unsigned speed:{1u,10u}){
            e.speed=speed;e.direction=speed==1?0:3;e.trail_ms=speed==1?250:3000;e.tail_cells=speed==1?1:8;e.ripple_width=speed==1?1:4;
            e.Reset(t);
            for(auto usage:KeyUsages)if(usage)e.Press(usage,t);
            for(int frame=0;frame<20;++frame){
                const auto f=e.Render(t+milliseconds(frame*100));
                auto r=Packet(f,324);assert(r[1]==0x55&&r[2]==0xDD);
            }
            for(auto usage:KeyUsages)if(usage)e.Release(usage,t+seconds(2));
            e.Render(t+seconds(6));for(auto p:e.presses)assert(p==Effects::Time{});
        }
        std::cout<<"PASS "<<mode.name<<"\n";
    }
    assert(ids.size()==37&&input_count==31&&patterns.size()==37);
    // Verified previous effect: hold beyond normal trail and fade only after release.
    e.kind=KeyHold;e.palette=samePalette;e.brightness=100;e.trail_ms=800;e.Reset(t);
    e.Press(0x04,t);
    assert(pix(e.Render(t+seconds(2)),Layout[43].slots[0])==samePalette[1]);
    e.Release(0x04,t+seconds(2));
    assert(pix(e.Render(t+milliseconds(2400)),Layout[43].slots[0])!=samePalette[1]);
    assert(pix(e.Render(t+milliseconds(3000)),Layout[43].slots[0])==samePalette[0]);
    // Repeated strikes build heat with bounded ephemeral state.
    e.kind=EmberKeys;e.Reset(t);e.Press(0x04,t);auto h0=e.heat[43];e.Press(0x04,t+milliseconds(50));assert(e.heat[43]>h0&&e.heat[43]<=1);
    // Soft Ripple has neighboring illumination on the first frame and fully fades.
    e.kind=RippleBurst;e.palette=samePalette;e.trail_ms=1400;e.ripple_width=1;e.speed=5;e.Reset(t);e.Press(0x04,t);
    auto f=e.Render(t);assert(pix(f,Layout[44].slots[0])!=samePalette[0]);
    auto done=e.Render(t+seconds(2));assert(pix(done,Layout[44].slots[0])==samePalette[0]);
    std::cout<<"PASS: 37 additional unique normalized trajectories, 31 reactive, all keys, bounds, opt-in hold, gradual ripple, 50 total modes\n";
}
