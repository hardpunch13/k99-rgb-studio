// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Compositor.h"
#include <vector>

namespace k99v3 {
constexpr int DirectPaletteId=0xDD;
struct NamedPalette {
    const char* name;
    std::array<Color,3> colors;
    // 0 means leave the setting as-is; fixed-spectrum variants set brightness/speed.
    unsigned brightness=0, speed=0;
};
struct PaletteSpec {
    int id;
    unsigned colors;
    std::array<const char*,3> roles;
    std::vector<NamedPalette> presets;
    bool fixed_spectrum=false, direct=false;
};
namespace palette_detail {
using Palette=std::array<Color,3>;
constexpr Color Black{0,0,0};
enum class Role { Dark, Shade, Field, Beam, Peak, Shadow };
struct Swatches {
    const char* name;
    Color dark,shade,field,beam,peak,shadow;
};
enum Theme { Purple, Water, Ember, Nature, Cosmic, Neon, Frost, Sunset, Circuit, Sand };
constexpr Color Hex(unsigned x) {
    return {static_cast<uint8_t>(x>>16),static_cast<uint8_t>(x>>8),static_cast<uint8_t>(x)};
}
constexpr Color Dim(Color c,unsigned pct) {
    return {static_cast<uint8_t>((unsigned(c[0])*pct+50)/100),
            static_cast<uint8_t>((unsigned(c[1])*pct+50)/100),
            static_cast<uint8_t>((unsigned(c[2])*pct+50)/100)};
}
// The whole collection uses chromatic LED anchors, not white/pastels. Dark
// and shadow slots retain their effect-specific relative intensity. The UI
// applies a separate non-destructive adjustment to the chosen palette.
constexpr Swatches Swatch(const char* name,unsigned a,unsigned b,unsigned c,unsigned d) {
    const auto primary=Hex(a),field=Hex(b),beam=Hex(c),peak=Hex(d);
    return {name,Dim(primary,70),primary,field,beam,peak,Dim(field,24)};
}
constexpr std::array<std::array<Swatches,3>,10> Themes={{
    {{
        Swatch("Ultraviolet",0x8A00FF,0xFF6500,0x00DA9C,0xFFD000),
        Swatch("Cyberpunk Gold",0x8500FF,0xFFD500,0xFF0080,0x00DDFF),
        Swatch("Grape & Lime",0x7100B8,0x91FF00,0x2F00FF,0xFFD800)
    }},
    {{
        Swatch("Electric Ocean",0x004CFF,0x00E8F0,0x008ED9,0xFF6D00),
        Swatch("Lagoon & Coral",0x00B4AD,0xFF003A,0x00EAC5,0xFF8A00),
        Swatch("Sapphire & Amber",0x022BFF,0xFFB200,0x00BADB,0xFF5500)
    }},
    {{
        Swatch("Inferno",0xE00012,0xFF6700,0xFF9A00,0xFFE500),
        Swatch("Blue Flame",0x0052FF,0xFF3B00,0x00C9FF,0xFFB600),
        Swatch("Crimson & Ice",0xF00036,0x00CEFF,0xFF006F,0x1772FF)
    }},
    {{
        Swatch("Forest & Gold",0x007D23,0xFFD500,0x24E800,0xFF8200),
        Swatch("Toxic Matrix",0x137F00,0xE000FF,0x27FF00,0xC2FF00),
        Swatch("Jungle & Orchid",0x00A34F,0xD000DC,0x0BD500,0xFF28AA)
    }},
    {{
        Swatch("Nebula",0x3800FF,0xFF0084,0x00EAFF,0xFF7100),
        Swatch("Cosmic Plasma",0xC500FF,0x00D6AB,0xFF004D,0x00E5FF),
        Swatch("Supernova",0x8500FF,0xFF6800,0xFF0099,0xFFD000)
    }},
    {{
        Swatch("Synthwave",0x9500FF,0xFF008C,0x00D9FF,0xFFB000),
        Swatch("Laser Arcade",0xFF006E,0x00EF80,0xAE00FF,0x26FF00),
        Swatch("Neon Tokyo",0x004BFF,0xFF0096,0x00F0A0,0xFFCA00)
    }},
    {{
        Swatch("Arctic Spark",0x0062FF,0x00F1EF,0x004BFF,0xFFCA00),
        Swatch("Frozen Berry",0x12B9FF,0xCD007F,0x0077FF,0xE200FF),
        Swatch("Glacier & Copper",0x0077CE,0xFF6700,0x00EDFF,0xFFAC00)
    }},
    {{
        Swatch("Miami Sunset",0xEC007F,0xFF8C00,0x9210FF,0x00EAD8),
        Swatch("Papaya Sky",0xFF7100,0x005BFF,0xFF0047,0x00D6FF),
        Swatch("Cherry & Mint",0xD00035,0x00EE85,0xFF0060,0x00D4CB)
    }},
    {{
        Swatch("Glitch Green",0x00B939,0xFF006F,0x53FF00,0xFFB900),
        Swatch("Photon Grid",0x00C7DD,0xE600FF,0x1F60FF,0xB8FF00),
        Swatch("Red Alert",0xC90000,0x00B9E8,0xFF3100,0xFFC100)
    }},
    {{
        Swatch("Golden Hour",0xFF4500,0x005BFF,0xFF8A00,0xFFDA00),
        Swatch("Saffron & Teal",0xFFA400,0x007E89,0xFF5700,0x00ECE8),
        Swatch("Desert Rose",0xC90058,0xFFA800,0xFF2D00,0xA700FF)
    }},
}};
inline Color Pick(const Swatches& s,Role r) {
    switch(r) {
        case Role::Dark:return s.dark; case Role::Shade:return s.shade;
        case Role::Field:return s.field; case Role::Beam:return s.beam;
        case Role::Peak:return s.peak; case Role::Shadow:return s.shadow;
    }
    return {};
}
inline Palette Defaults(int id) {
    switch(id) {
        case DirectPaletteId: case StaticGlow:return {{{100,30,190},Black,Black}};
        case DualReactive: case RippleBurst: case KeyComet:return {{{100,30,190},{255,190,40},Black}};
        case Breathing:return {{{10,2,24},{100,30,190},Black}};
        case GradientFlow: case GradientReactive:return {{{100,30,190},{22,150,210},Black}};
        case LivingAurora:return {{{70,12,135},{22,150,210},{255,190,40}}};
        case MatrixRain:return {{{12,2,30},{160,70,255},Black}};
        case Starfield:return {{{20,5,45},{190,130,255},Black}};
        default: break;
    }
    for(const auto& mode:ExtraModes) if(mode.id==id)return mode.palette;
    return {};
}
// Remove visually identical sets after projecting to active slots (particularly
// one-color modes and Composer's single-accent reactions).
inline void AppendUnique(PaletteSpec& spec,NamedPalette p) {
    for(const auto& old:spec.presets) {
        bool equal=true;
        for(unsigned i=0;i<spec.colors;++i)equal&=old.colors[i]==p.colors[i];
        if(equal)return;
    }
    spec.presets.push_back(p);
}
inline PaletteSpec Make(int id,unsigned count,std::array<const char*,3> labels,Theme theme,
                        std::array<Role,3> roles) {
    PaletteSpec result{id,count,labels,{},false,id==DirectPaletteId};
    result.presets.push_back({"Studio Original",Defaults(id)});
    auto add=[&](const Swatches& swatch) {
        Palette colors{};
        for(unsigned j=0;j<count;++j)colors[j]=Pick(swatch,roles[j]);
        AppendUnique(result,{swatch.name,colors});
    };
    // Mode's own picks first, then all other color families.
    for(const auto& swatch:Themes[theme])add(swatch);
    for(unsigned n=0;n<Themes.size();++n)if(n!=theme)
        for(const auto& swatch:Themes[n])add(swatch);
    return result;
}
inline PaletteSpec Fixed(int id) {
    return {id,0,{nullptr,nullptr,nullptr},{
        {"Default Spectrum",{},100,5},
        {"Soft Spectrum",{},28,2},
        {"Evening Spectrum",{},47,3},
        {"Vivid Spectrum",{},85,8},
        {"Festival Spectrum",{},100,10}
    },true,false};
}
inline std::array<PaletteSpec,50> MakeCatalog() {
    using R=Role;
    return {{
        Make(DirectPaletteId,1,{"All-key color",nullptr,nullptr},Purple,{R::Shade,R::Dark,R::Dark}),
        Make(DualReactive,2,{"Resting color","Pressed-key accent",nullptr},Purple,{R::Field,R::Peak,R::Dark}),
        Make(StaticGlow,1,{"Glow color",nullptr,nullptr},Purple,{R::Shade,R::Dark,R::Dark}),
        Make(Breathing,2,{"Low glow","High glow",nullptr},Cosmic,{R::Dark,R::Field,R::Dark}),
        Fixed(SpectrumCycle), Fixed(SpectrumWave),
        Make(GradientFlow,2,{"Gradient color A","Gradient color B",nullptr},Water,{R::Shade,R::Field,R::Dark}),
        Make(GradientReactive,2,{"Gradient color A","Gradient color B",nullptr},Neon,{R::Shade,R::Field,R::Dark}),
        Make(RippleBurst,2,{"Resting color","Ripple color",nullptr},Water,{R::Dark,R::Beam,R::Dark}),
        Make(KeyComet,2,{"Resting color","Comet color",nullptr},Cosmic,{R::Dark,R::Beam,R::Dark}),
        Make(LivingAurora,3,{"Aurora color A","Aurora color B","Touch glow"},Nature,{R::Shade,R::Field,R::Peak}),
        Make(MatrixRain,2,{"Dark field","Rain color",nullptr},Nature,{R::Dark,R::Beam,R::Dark}),
        Make(Starfield,2,{"Night sky","Starlight",nullptr},Cosmic,{R::Dark,R::Peak,R::Dark}),
        Make(MatrixReactive,3,{"Dark field","Rain color","Touch echo"},Nature,{R::Dark,R::Field,R::Peak}),
        Make(StarfieldReactive,3,{"Night sky","Starlight","Constellation accent"},Cosmic,{R::Dark,R::Beam,R::Peak}),
        Make(AuroraShockwave,3,{"Aurora color A","Aurora color B","Shockwave accent"},Water,{R::Shade,R::Field,R::Peak}),
        Fixed(ReactiveSpectrum),
        Make(EmberKeys,3,{"Cold background","Warm ember","Hot ember"},Ember,{R::Dark,R::Beam,R::Peak}),
        Make(FireSpread,3,{"Background","Flame","Flame core"},Ember,{R::Dark,R::Beam,R::Peak}),
        Make(IceBloom,3,{"Ice shadow","Crystal bloom","Crystal tips"},Frost,{R::Dark,R::Beam,R::Peak}),
        Make(OceanEcho,3,{"Deep water","Ripple color","Foam color"},Water,{R::Dark,R::Beam,R::Peak}),
        Make(PlasmaOrbit,3,{"Plasma background","Spiral color","Spiral lobes"},Cosmic,{R::Dark,R::Beam,R::Peak}),
        Make(LightningTrace,3,{"Storm background","Bolt color","Bolt core"},Frost,{R::Dark,R::Beam,R::Peak}),
        Make(CircuitTrace,3,{"Circuit board","Horizontal path","Branch path"},Circuit,{R::Dark,R::Beam,R::Peak}),
        Make(CrossPulse,3,{"Background","Cross pulse","Reserved (unused)"},Neon,{R::Dark,R::Beam,R::Peak}),
        Make(ColumnPulse,3,{"Background","Pillar color","Pillar center"},Frost,{R::Dark,R::Beam,R::Peak}),
        Make(RowSweep,3,{"Background","Sweep color","Sweep head"},Sunset,{R::Dark,R::Beam,R::Peak}),
        Make(RainbowRipple,1,{"Background (rainbow automatic)",nullptr,nullptr},Cosmic,{R::Dark,R::Dark,R::Dark}),
        Make(NeonEcho,3,{"Background","First ring","Second ring"},Neon,{R::Dark,R::Beam,R::Peak}),
        Make(InvertedPulse,3,{"Lit field","Pressed shadow","Shadow rim"},Purple,{R::Field,R::Shadow,R::Peak}),
        Make(PixelShock,3,{"Background","Square pulse","Pulse edge"},Circuit,{R::Dark,R::Beam,R::Peak}),
        Make(DiamondWave,3,{"Background","Diamond wave A","Diamond wave B"},Purple,{R::Dark,R::Beam,R::Peak}),
        Make(TwinComets,3,{"Background","Forward comet","Reverse comet"},Neon,{R::Dark,R::Beam,R::Peak}),
        Make(KeyBloom,3,{"Background","Bloom petals","Bloom core"},Sunset,{R::Dark,R::Beam,R::Peak}),
        Make(KeyHold,2,{"Background","Held-key accent",nullptr},Sand,{R::Dark,R::Beam,R::Dark}),
        Make(DiagonalStreak,3,{"Background","Streak color","Streak head"},Neon,{R::Dark,R::Beam,R::Peak}),
        Make(RainCascade,3,{"Background","Rain trail","Rain drop"},Water,{R::Dark,R::Beam,R::Peak}),
        Make(OrbitingSparks,3,{"Background","Orbit glow","Spark core"},Cosmic,{R::Dark,R::Beam,R::Peak}),
        Make(Fireworks,3,{"Night sky","Spark trail","Spark core"},Sunset,{R::Dark,R::Beam,R::Peak}),
        Make(MagneticField,3,{"Background","Field color","Field arcs"},Circuit,{R::Dark,R::Beam,R::Peak}),
        Make(PulseGrid,3,{"Background","Even cells","Odd cells"},Neon,{R::Dark,R::Beam,R::Peak}),
        Make(ReactiveSand,3,{"Sand bed","Grain color","Grain highlights"},Sand,{R::Dark,R::Beam,R::Peak}),
        Make(ReactiveZen,3,{"Background","Calm pulse","Touch glow"},Cosmic,{R::Dark,R::Beam,R::Peak}),
        Make(ReactiveWaveform,3,{"Background","Wave color","Wave core"},Water,{R::Dark,R::Beam,R::Peak}),
        Make(DiagonalPrism,3,{"Prism color A","Prism color B","Prism color C"},Neon,{R::Shade,R::Field,R::Beam}),
        Make(CenterOut,3,{"Wave color A","Wave color B","Wave color C"},Purple,{R::Dark,R::Field,R::Beam}),
        Make(Scanner,3,{"Background","Scanner trail","Scanner head"},Neon,{R::Dark,R::Beam,R::Peak}),
        Make(FireflyDrift,3,{"Night field","Firefly group A","Firefly group B"},Nature,{R::Dark,R::Peak,R::Beam}),
        Make(PolarVortex,3,{"Vortex color A","Vortex color B","Vortex color C"},Cosmic,{R::Shade,R::Field,R::Beam}),
        Make(OceanTide,3,{"Deep water","Surface water","Foam"},Water,{R::Dark,R::Field,R::Peak})
    }};
}
} // namespace palette_detail

inline const PaletteSpec* PaletteCatalog(int id) {
    static const auto catalog=palette_detail::MakeCatalog();
    for(const auto& entry:catalog) if(entry.id==id)return &entry;
    return nullptr;
}
inline PaletteSpec ComposerBackgroundPalette(int id) {
    if(!IsValidBackground(id))id=GradientFlow;
    auto spec=*PaletteCatalog(id);
    // Intrinsic spectrum is not configurable. LivingAurora has no press
    // events in the background layer, so its third color is unused.
    if(id==LivingAurora) {
        spec.colors=2;spec.roles[2]=nullptr;
        const auto all=spec.presets;spec.presets.clear();
        for(const auto& p:all)palette_detail::AppendUnique(spec,p);
    }
    return spec;
}
inline PaletteSpec ComposerForegroundPalette(int id) {
    if(!IsValidForeground(id))id=RippleBurst;
    auto source=*PaletteCatalog(id);
    PaletteSpec result{id,2,{"Primary accent","Secondary accent",nullptr},{},false,false};
    // These are the exact accents the compositor engine consumes. RainbowRipple
    // is an intrinsic rainbow beam; the separately selectable auto-complement
    // override still derives color from the selected background.
    const bool hybrid=id==LivingAurora||id==MatrixReactive||id==StarfieldReactive||id==AuroraShockwave;
    const bool single=hybrid||id==DualReactive||id==GradientReactive||id==RippleBurst||
        id==KeyComet||id==CrossPulse||id==KeyHold;
    if(id==RainbowRipple) {
        result.colors=0;result.roles={nullptr,nullptr,nullptr};result.fixed_spectrum=true;
        result.presets=palette_detail::Fixed(id).presets;return result;
    }
    if(single) {result.colors=1;result.roles[1]=nullptr;}
    if(id!=ReactiveSpectrum&&id!=GradientReactive) {
        result.roles[0]=hybrid?source.roles[2]:source.roles[1];
        if(!single)result.roles[1]=source.roles[2];
    }
    if(id==ReactiveSpectrum||id==GradientReactive) {
        // Composer replaces the old built-in base/complement with chosen accent(s).
        source=palette_detail::Make(id,3,{"", "", ""},palette_detail::Neon,
                                    {palette_detail::Role::Shade,palette_detail::Role::Beam,palette_detail::Role::Peak});
        source.presets[0]={"Studio Original",{{{100,30,190},{22,150,210},{255,190,40}}}};
    }
    for(const auto& p:source.presets) {
        const Color secondary=p.colors[2];
        palette_detail::AppendUnique(result,{p.name,{{hybrid?p.colors[2]:p.colors[1],secondary,{0,0,0}}}});
    }
    return result;
}
// Both controls work on the source preset every time (not on the previous
// slider result), conserving hue ratios when saturation is 100%. Desaturation
// uses luminance, not added white. Dark slots and literal black stay dark.
inline Color AdjustPaletteColor(Color c,unsigned intensity,unsigned saturation=100) {
    intensity=std::min(intensity,100u);saturation=std::min(saturation,100u);
    const unsigned gray=(54u*c[0]+183u*c[1]+19u*c[2]+128u)/256u;
    for(auto& channel:c) {
        const unsigned mixed=(unsigned(channel)*saturation+gray*(100-saturation));
        channel=static_cast<uint8_t>((mixed*intensity+5000)/10000);
    }
    return c;
}
inline NamedPalette AdjustPalette(NamedPalette p,unsigned intensity,unsigned saturation,unsigned active) {
    for(unsigned i=0;i<std::min(active,3u);++i)p.colors[i]=AdjustPaletteColor(p.colors[i],intensity,saturation);
    return p;
}
} // namespace k99v3
