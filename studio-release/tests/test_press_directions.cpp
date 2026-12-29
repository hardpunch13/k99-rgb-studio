#include "MCHOSEK99V3CompositorSettings.h"
#include <cassert>
#include <chrono>
#include <iostream>
#include <set>
using namespace k99v3;

static double Difference(const Frame& a,const Frame& b,unsigned key) {
    const auto at=static_cast<unsigned>(Layout[key].slots[0])*3;
    double sum=0;
    for(unsigned ch=0;ch<3;++ch)sum+=std::abs(int(a[at+ch])-int(b[at+ch]));
    return sum;
}
static uint64_t HashFrame(uint64_t h,const Frame& frame) {
    for(auto byte:frame){h^=byte;h*=1099511628211ULL;}
    return h;
}
int main() {
    using namespace std::chrono;
    const auto t=Effects::Time{}+seconds(10);
    const unsigned usage=0x0B; // H, away from board edges
    const auto source=static_cast<unsigned>(KeyForUsage(usage));
    assert(source<KeyCount);
    const auto origin=Positions[source];
    unsigned directedModes=0;
    for(int effect=StaticGlow;effect<=OceanTide;++effect) {
        if(!SupportsPressDirection(effect))continue;
        ++directedModes;
        std::set<uint64_t> trajectories;
        for(unsigned direction:{PressLeft,PressRight,PressUp,PressDown,PressOmni}) {
            Effects active,idle;
            active.kind=idle.kind=effect;
            active.palette=idle.palette={{{24,16,50},{250,30,20},{5,240,170}}};
            active.press_direction=idle.press_direction=direction;
            active.trail_ms=idle.trail_ms=1300;
            active.Reset(t);idle.Reset(t);
            assert(active.Render(t)==idle.Render(t));
            active.Press(usage,t);
            uint64_t h=1469598103934665603ULL;
            double forward=0,behind=0;
            std::array<double,4> sides{};
            for(int ms=0;ms<1300;ms+=40) {
                const auto now=t+milliseconds(ms);
                const auto a=active.Render(now),b=idle.Render(now);
                h=HashFrame(h,a);
                for(unsigned i=0;i<KeyCount;++i) {
                    const double dx=Positions[i].x-origin.x,dy=Positions[i].y-origin.y;
                    if(std::hypot(dx,dy)<.6)continue;
                    const double delta=Difference(a,b,i);
                    if(direction<PressOmni) {
                        const auto along=DirectionOffset(dx,dy,direction).along;
                        if(along>.15)forward+=delta;
                        if(along<-.15)behind+=delta;
                    }
                    for(unsigned d=0;d<4;++d)if(DirectionOffset(dx,dy,d).along>.6)sides[d]+=delta;
                }
            }
            assert(trajectories.insert(h).second); // 5 actual trajectories, not 5 UI labels
            if(direction<PressOmni){
                if(!(forward>20&&forward>behind*5)) {
                    std::cerr<<"Directional energy check failed: "<<effect<<" "<<direction<<" "<<forward<<" vs "<<behind<<"\n";
                    return 1;
                }
            } else {
                for(unsigned d=0;d<4;++d)if(sides[d]<=20){
                    std::cerr<<"Omni misses a side: "<<effect<<" "<<d<<" "<<sides[d]<<"\n";return 1;
                }
            }
            assert(active.Render(t+seconds(2))==idle.Render(t+seconds(2)));
        }
        // Every supported effect has real press input and five distinct directions.
        assert(NeedsInput(effect)&&trajectories.size()==5);
    }
    assert(directedModes>=30);
    assert(!SupportsPressDirection(StaticGlow)&&!SupportsPressDirection(KeyHold));
    assert(!SupportsPressDirection(DualReactive)&&!SupportsPressDirection(EmberKeys));

    // Per-effect profile overrides: never bleed to another mode or an old profile.
    Json m=Json::object();m=SetPressDirection(m,RippleBurst,PressOmni);
    m=SetPressDirection(m,KeyComet,PressUp);
    assert(ReadPressDirection(m,RippleBurst)==PressOmni&&ReadPressDirection(m,KeyComet)==PressUp);
    assert(ReadPressDirection(m,DiamondWave)==PressOriginal);
    assert(ReadPressDirection(Json::object(),RippleBurst)==PressOriginal);
    m=SetPressDirection(m,RippleBurst,PressOriginal);
    assert(ReadPressDirection(m,RippleBurst)==PressOriginal&&ReadPressDirection(m,KeyComet)==PressUp);
    m[std::to_string(KeyComet)]=-1; m[std::to_string(DiamondWave)]=999;
    m[std::to_string(StaticGlow)]=PressLeft;
    assert(NormalizePressDirections(m).empty());

    // Composer round-trip and legacy fields: previous direction remains intact.
    CompositorSettings c;
    c.foreground.kind=KeyComet;c.foreground.direction=PressLeft;c.foreground.press_direction=PressOmni;
    auto j=EncodeCompositor(c);
    auto decoded=DecodeCompositor(j);
    assert(decoded.foreground.direction==PressLeft&&decoded.foreground.press_direction==PressOmni);
    j["foreground"].erase("press_direction");
    decoded=DecodeCompositor(j);
    assert(decoded.foreground.direction==PressLeft&&decoded.foreground.press_direction==PressOriginal);
    c.foreground.kind=KeyHold;c.foreground.press_direction=PressOmni;
    assert(NormalizeCompositor(c).foreground.press_direction==PressOriginal);
    c.foreground.kind=RippleBurst;c.background.kind=StaticGlow;c.background.palette[0]={10,20,30};
    c.foreground.press_direction=PressLeft;c.foreground.palette[0]={255,0,0};
    Compositor left,right;
    left.Configure(c,t);c.foreground.press_direction=PressRight;right.Configure(c,t);
    left.Press(usage,t);right.Press(usage,t);
    assert(left.Render(t+milliseconds(350))!=right.Render(t+milliseconds(350)));
    assert(left.Render(t+seconds(2))==right.Render(t+seconds(2)));
    std::cout<<"PASS "<<directedModes<<" reactive effects: five distinct directional trajectories, forward-energy bias, four-sided Omni, exact expiry, isolated profile state and compositor direction round-trip\n";
}
