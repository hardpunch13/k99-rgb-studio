#include "MCHOSEK99V3CompositorSettings.h"
#include "MCHOSEK99V3Idle.h"
#include <cassert>
#include <iostream>
using namespace k99v3;
int main() {
    CompositorSettings c;
    c.background.kind=MatrixRain;c.foreground.kind=KeyHold;c.foreground.trail_ms=1300;c.blend=62;c.brightness=71;
    c.foreground.palette[0]={0,0,0};c.auto_complement=true;
    const auto j=EncodeCompositor(c);
    assert(EncodeCompositor(DecodeCompositor(j))==j);
    auto bad=j;bad["background"]["kind"]=99999999999LL;bad["foreground"]["speed"]=-20;bad["foreground"]["trail_ms"]=999999;
    bad["foreground"]["palette"][0][0]=999;bad["blend"]=3000;bad["brightness"]="oops";bad["auto_complement"]="yes";
    const auto decoded=DecodeCompositor(bad);
    assert(decoded.background.kind==GradientFlow&&decoded.foreground.speed==1&&decoded.foreground.trail_ms==3000);
    assert(decoded.blend==100&&decoded.brightness==100&&!decoded.auto_complement);
    assert(decoded.foreground.palette==CompositorSettings{}.foreground.palette);
    assert(EncodeCompositor(DecodeCompositor(nullptr))==EncodeCompositor(CompositorSettings{}));
    using namespace std::chrono;
    IdleFade idle;const auto t=IdleFade::Time{}+seconds(1);
    Frame f{};f.fill(200);
    idle.Configure(10,1000,t);
    assert(idle.Brightness(t+seconds(9))==100);
    assert(idle.Brightness(t+seconds(10)+milliseconds(500))==50);
    assert(idle.Apply(f,t+seconds(10)+milliseconds(500))[0]==100);
    assert(idle.Brightness(t+seconds(11))==0);
    assert(!idle.CanReleaseStream(true,true,t+seconds(10)+milliseconds(500)));
    assert(!idle.CanReleaseStream(false,true,t+seconds(12)));
    assert(!idle.CanReleaseStream(true,false,t+seconds(12)));
    assert(idle.CanReleaseStream(true,true,t+seconds(12)));
    assert(idle.Apply(f,t+seconds(25))==Frame{});
    idle.Touch(t+seconds(25));assert(idle.Apply(f,t+seconds(25))==f);
    assert(!idle.CanReleaseStream(true,true,t+seconds(25)));
    idle.Configure(0,1000,t);assert(!idle.Enabled()&&idle.Apply(f,t+seconds(9999))==f);
    assert(!idle.CanReleaseStream(true,true,t+seconds(9999)));
    std::cout<<"PASS: compositor preset roundtrip, malformed input clamps/defaults, idle fade and immediate wake\n";
}
