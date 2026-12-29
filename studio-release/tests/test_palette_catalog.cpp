#include "MCHOSEK99V3PaletteCatalog.h"
#include <cassert>
#include <set>
#include <string>
#include <iostream>
using namespace k99v3;
static void check(const PaletteSpec& s) {
    std::set<std::string> names;
    std::set<std::array<Color,3>> colors;
    for(const auto& p:s.presets) {
        assert(p.name && *p.name);
        assert(names.insert(p.name).second);
        if(!s.fixed_spectrum) {
            // Compare active slots only; hidden slots cannot make palettes distinct.
            auto active=p.colors;
            for(unsigned i=s.colors;i<3;++i)active[i]={0,0,0};
            assert(colors.insert(active).second);
        }
    }
    for(unsigned i=0;i<s.colors;++i)assert(s.roles[i] && *s.roles[i]);
    if(s.fixed_spectrum) assert(s.colors==0);
}
static unsigned saturation(Color c) {
    unsigned hi=*std::max_element(c.begin(),c.end());
    unsigned lo=*std::min_element(c.begin(),c.end());
    return hi?(hi-lo)*100/hi:0;
}
static void checkContrast(const PaletteSpec& s) {
    if(s.fixed_spectrum)return;
    assert(s.presets.size()>=20);
    for(unsigned n=1;n<s.presets.size();++n) {
        const auto& p=s.presets[n];
        for(unsigned j=0;j<s.colors;++j) {
            assert(saturation(p.colors[j]) >= 70u);
            assert(*std::max_element(p.colors[j].begin(),p.colors[j].end())>=20);
        }
        for(unsigned j=0;j<s.colors;++j)
            for(unsigned k=j+1;k<s.colors;++k)assert(p.colors[j]!=p.colors[k]);
    }
}
int main() {
    unsigned count=0;
    for(int id=DualReactive;id<=OceanTide;++id) {
        const auto* s=PaletteCatalog(id);assert(s&&s->id==id);
        check(*s);checkContrast(*s);++count;
    }
    const auto* direct=PaletteCatalog(DirectPaletteId);assert(direct&&direct->direct);
    check(*direct);checkContrast(*direct);++count;assert(count==50);
    assert(PaletteCatalog(0)==nullptr);
    for(const auto& spec:ExtraModes) {
        const auto* s=PaletteCatalog(spec.id);
        assert(s->colors==spec.colors);
        assert(s->presets[0].colors==spec.palette);
    }
    for(int id:BackgroundKinds) check(ComposerBackgroundPalette(id));
    for(int id:ForegroundKinds) check(ComposerForegroundPalette(id));
    assert(ComposerForegroundPalette(GradientReactive).colors==1);
    assert(ComposerForegroundPalette(ReactiveSpectrum).colors==2);
    assert(ComposerForegroundPalette(RainbowRipple).fixed_spectrum);
    assert(ComposerBackgroundPalette(LivingAurora).colors==2);
    const auto& supernova=PaletteCatalog(Starfield)->presets[3];
    assert(std::string(supernova.name)=="Supernova");
    assert(supernova.colors[0]==(Color{93,0,179}));
    assert(supernova.colors[1]==(Color{255,208,0}));
    // Interpolation stays chromatic; check rendered Starfield frames below.
    for(unsigned i=0;i<=100;++i) {
        const auto c=Mix(supernova.colors[0],supernova.colors[1],i/100.0);
        assert(saturation(c)>=35);
    }
    Effects stars;
    stars.kind=Starfield;stars.palette=supernova.colors;stars.brightness=100;
    stars.speed=5;
    const auto now=Effects::Time{}+std::chrono::seconds(1);
    stars.Reset(now);
    bool sawPurple=false,sawYellow=false;
    for(unsigned i=0;i<100;++i) {
        auto frame=stars.Render(now+std::chrono::milliseconds(i*100));
        for(const auto& key:Layout) {
            unsigned off=unsigned(key.slots[0])*3;
            Color c={frame[off],frame[off+1],frame[off+2]};
            assert(saturation(c)>=35);
            sawPurple|=c==supernova.colors[0];
            sawYellow|=c[0]>225&&c[1]>170&&c[2]<30;
        }
    }
    assert(sawPurple&&sawYellow);
    for(int id:BackgroundKinds) checkContrast(ComposerBackgroundPalette(id));
    for(int id:ForegroundKinds) checkContrast(ComposerForegroundPalette(id));
    assert(AdjustPaletteColor({93,0,179},100,100)==(Color{93,0,179}));
    assert(AdjustPaletteColor({255,208,0},50,100)==(Color{128,104,0}));
    assert(AdjustPaletteColor({0,0,0},40,0)==(Color{0,0,0}));
    const auto gray=AdjustPaletteColor({255,0,0},100,0);
    assert(gray[0]==gray[1]&&gray[1]==gray[2]&&gray[0]<100);
    assert(AdjustPaletteColor({25,100,200},0,100)==(Color{0,0,0}));
    auto half=AdjustPalette(supernova,50,100,2);
    assert(half.colors[0]==(Color{47,0,90}));
    assert(half.colors[1]==(Color{128,104,0}));
    assert(supernova.colors[0]==(Color{93,0,179}));
    size_t modeChoices=direct->presets.size(),layerChoices=0;
    for(int id=DualReactive;id<=OceanTide;++id) modeChoices+=PaletteCatalog(id)->presets.size();
    for(int id:BackgroundKinds)layerChoices+=ComposerBackgroundPalette(id).presets.size();
    for(int id:ForegroundKinds)layerChoices+=ComposerForegroundPalette(id).presets.size();
    std::cout<<"PASS 50 mode catalogs, "<<modeChoices<<" named choices, "<<layerChoices<<" layer choices; intensity and saturation\n";
}
