// SPDX-License-Identifier: GPL-2.0-or-later
// Hardware-free deterministic preview data, generated with the Studio C++ engine.
#include "MCHOSEK99V3PaletteCatalog.h"
#include <iostream>
#include <string>
using namespace k99v3;

static NamedPalette palette(const PaletteSpec& spec,const char* name) {
    for(const auto& item:spec.presets)if(std::string(item.name)==name)return item;
    throw std::runtime_error(std::string("Palette unavailable: ")+name);
}
static void emit(const Frame& frame) {
    for(std::size_t i=0;i<KeyCount;++i) {
        const auto slot=static_cast<unsigned>(Layout[i].slots[0])*3;
        std::cout<<unsigned(frame[slot])<<' '<<unsigned(frame[slot+1])<<' '<<unsigned(frame[slot+2])<<' ';
    }
    std::cout<<'\n';
}
int main(int argc,char** argv) {
    using namespace std::chrono;
    if(argc!=2)return 2;
    const std::string scene=argv[1];
    const auto t=Effects::Time{}+seconds(10);
    if(scene=="geometry") {
        for(std::size_t i=0;i<KeyCount;++i)
            std::cout<<i<<' '<<Positions[i].x<<' '<<Positions[i].y<<' '<<KeyUsages[i]<<'\n';
        return 0;
    }
    if(scene=="starfield"||scene=="ripple") {
        Effects e;
        e.kind=scene=="starfield"?Starfield:RippleBurst;
        e.palette=palette(*PaletteCatalog(e.kind),scene=="starfield"?"Supernova":"Ultraviolet").colors;
        e.speed=scene=="starfield"?7:5;
        e.trail_ms=1250;e.ripple_width=1;e.press_direction=PressOmni;e.Reset(t);
        const int stop=scene=="starfield"?3600:3200;
        for(int ms=0;ms<stop;ms+=100) {
            const auto now=t+milliseconds(ms);
            if(scene=="ripple") {
                if(ms==300)e.Press(0x0B,now); // H
                if(ms==1500)e.Press(0x07,now); // D
                if(ms==2000)e.Press(0x12,now); // O
            }
            emit(e.Render(now));
        }
        return 0;
    }
    if(scene=="composer"||scene=="hero") {
        CompositorSettings c;
        c.background.kind=scene=="hero"?LivingAurora:MatrixRain;
        c.foreground.kind=NeonEcho;
        c.background.palette=palette(ComposerBackgroundPalette(c.background.kind),scene=="hero"?"Cosmic Plasma":"Forest & Gold").colors;
        c.foreground.palette=palette(ComposerForegroundPalette(c.foreground.kind),scene=="hero"?"Sapphire & Amber":"Cyberpunk Gold").colors;
        c.background.direction=PressDown;c.background.speed=5;
        c.foreground.press_direction=PressOmni;c.foreground.speed=5;
        c.foreground.trail_ms=1300;c.foreground.ripple_width=1;
        Compositor comp;comp.Configure(c,t);
        for(int ms=0;ms<3200;ms+=100) {
            const auto now=t+milliseconds(ms);
            if(ms==200)comp.Press(0x0B,now);
            if(ms==1200)comp.Press(0x07,now);
            if(ms==1900)comp.Press(0x12,now);
            emit(comp.Render(now));
        }
        return 0;
    }
    return 3;
}
