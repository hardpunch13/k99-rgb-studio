#include "MCHOSEK99V3Compositor.h"
#include <cassert>
#include <iostream>
#include <set>

using namespace k99v3;
using namespace std::chrono;
static const auto T = Compositor::Time{} + seconds(10);

static Color read(const Frame& f,std::size_t key){
    const auto slot=static_cast<std::size_t>(Layout[key].slots[0]);
    return {f[slot*3],f[slot*3+1],f[slot*3+2]};
}
static void validFrame(const Frame& frame) {
    std::set<int> used;
    for(std::size_t i=0;i<KeyCount;++i) {
        const auto c=read(frame,i);
        for(int p:Layout[i].slots) if(p>=0) {
            assert(used.insert(p).second);
            assert(frame[p*3]==c[0]&&frame[p*3+1]==c[1]&&frame[p*3+2]==c[2]);
        }
    }
    for(std::size_t i=0;i<DeviceSlots;++i) if(!used.count(static_cast<int>(i))) {
        assert(frame[i*3]==0&&frame[i*3+1]==0&&frame[i*3+2]==0);
    }
}
static CompositorSettings config() {
    CompositorSettings s;
    s.background.kind=StaticGlow;
    s.background.palette[0]={40,70,100};
    s.foreground.kind=DualReactive;
    s.foreground.palette[0]={220,120,40};
    s.foreground.palette[1]={30,200,220};
    return s;
}

int main() {
    auto s=config();
    Compositor c;
    c.Configure(s,T);
    auto idle=c.Render(T);
    assert((read(idle,0)==Color{40,70,100}));
    c.Press(0x29,T);
    auto hit=c.Render(T);
    assert((read(hit,0)==Color{220,120,40}));
    assert(read(hit,98)==read(idle,98));
    assert(c.Render(T+milliseconds(800))==idle);

    s.blend=50;
    c.Configure(s,T+seconds(1)); c.Press(0x29,T+seconds(1));
    assert((read(c.Render(T+seconds(1)),0)==Color{130,95,70}));
    s.blend=0;
    c.Configure(s,T+seconds(1));
    assert(c.Render(T+seconds(1))==idle);
    s.blend=100; s.brightness=0;
    c.Configure(s,T+seconds(1));
    assert(c.Render(T+seconds(1))==Frame{});
    s.brightness=50;
    c.Configure(s,T+seconds(1));
    assert((read(c.Render(T+seconds(1)),0)==Color{110,60,20}));

    s=config(); s.auto_complement=true;
    c.Configure(s,T+seconds(2)); c.Press(0x29,T+seconds(2));
    assert(read(c.Render(T+seconds(2)),0)==Complement(Color{40,70,100}));

    // Invalid usages cannot affect lighting. Space has 3 slots, not a split trail.
    c.Reset(T); c.Press(0,T); c.Press(0xFFFF,T);
    assert(c.Render(T)==idle);
    c.Press(0x2C,T); c.Press(0x29,T); auto both=c.Render(T);
    assert(read(both,70)==read(both,0)); validFrame(both);

    s=config(); s.foreground.kind=KeyHold;
    c.Configure(s,T); c.Press(0x29,T);
    const auto hold=c.Render(T+seconds(2));
    assert(read(hold,0)!=read(idle,0));
    c.Release(0x29,T+seconds(2));
    assert(read(c.Render(T+seconds(2)+milliseconds(400)),0)!=read(idle,0));
    assert(c.Render(T+seconds(3))==idle);
    c.Press(0x29,T+seconds(4));
    assert(c.Render(T+seconds(35))==idle);

    // Every autonomous background is exactly unchanged until a press, independent
    // of which validated foreground effect is chosen.
    std::size_t combinations=0;
    for(int background:BackgroundKinds) for(int foreground:ForegroundKinds) {
        auto setup=config(); setup.background.kind=background; setup.foreground.kind=foreground;
        Compositor on, off; off.Configure(setup,T); on.Configure(setup,T);
        const auto now=T+milliseconds(253);
        const auto reference=off.Render(now);
        assert(on.Render(now)==reference);
        on.Press(0x29,now);
        auto touched=on.Render(now+milliseconds(70));
        auto reference_touched=off.Render(now+milliseconds(70));
        if(touched==reference_touched){ std::cerr<<"no delta bg="<<std::hex<<background<<" fg="<<foreground<<"\n";std::abort();}
        auto expired=now+milliseconds(801);
        if(foreground==KeyHold) {
            on.Release(0x29,now+milliseconds(100));
            expired+=milliseconds(100);
        }
        assert(on.Render(expired)==off.Render(expired));
        validFrame(touched); ++combinations;
    }

    // Local effects respect a black accent, do not black out the whole board.
    s=config(); s.foreground.kind=RippleBurst; s.foreground.palette[0]={0,0,0};
    c.Configure(s,T); c.Press(0x29,T);
    auto dark=c.Render(T);
    assert((read(dark,0)==Color{0,0,0}));
    assert(read(dark,98)==read(idle,98));
    assert(dark!=Frame{});
    s.blend=50; c.Configure(s,T);
    assert((read(c.Render(T),0)==Color{20,35,50}));
    // The true alpha is independent of the chosen accent luminance. Compare
    // the white witness against a dark-color overlay on an unrelated backdrop.
    auto witness=s; witness.background.palette[0]={0,0,0};
    witness.foreground.palette[0]={255,255,255}; witness.blend=100;
    Compositor alpha; alpha.Configure(witness,T); alpha.Press(0x29,T);
    auto mask=alpha.Render(T+milliseconds(70));
    s.foreground.palette[0]={6,30,12}; c.Configure(s,T);
    auto composite=c.Render(T+milliseconds(70));
    bool partial=false;
    for(std::size_t k=0;k<KeyCount;++k) {
        const double a=read(mask,k)[0]/255.0;
        if(a>0&&a<1) partial=true;
        for(unsigned ch=0;ch<3;++ch) {
            const auto ideal=static_cast<int>(std::lround(s.background.palette[0][ch]*(1-a*.5)+s.foreground.palette[0][ch]*a*.5));
            assert(std::abs(static_cast<int>(read(composite,k)[ch])-ideal)<=1);
        }
    }
    assert(partial);

    s=config(); s.foreground.kind=ReactiveZen;
    c.Configure(s,T); c.Press(0x29,T);
    assert(read(c.Render(T),98)==read(idle,98));

    // Clamp invalid values; configure at the clock epoch must not lose presses.
    s=config(); s.background.kind=-1; s.foreground.kind=2;
    s.foreground.speed=0; s.background.direction=42; s.foreground.trail_ms=-5;
    s.foreground.tail_cells=100; s.foreground.ripple_width=-1; s.blend=255;
    c.Configure(s,T);
    const auto& normalized=c.Settings();
    assert(normalized.background.kind==GradientFlow&&normalized.foreground.kind==RippleBurst);
    assert(normalized.foreground.speed==1&&normalized.background.direction==3);
    assert(normalized.foreground.trail_ms==250&&normalized.foreground.tail_cells==8&&normalized.foreground.ripple_width==1);
    assert(normalized.blend==100);
    s=config(); c.Configure(s,Compositor::Time{}); c.Reset(Compositor::Time{});
    c.Press(0x29,Compositor::Time{}); assert(read(c.Render(Compositor::Time{}),0)==s.foreground.palette[0]);

    std::cout<<"PASS: "<<combinations<<" background/foreground combinations, exact idle and expiry, alpha blend, complement, black accent, key hold, space slots, clamping\n";
}
