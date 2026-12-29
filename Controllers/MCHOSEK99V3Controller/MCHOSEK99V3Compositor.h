// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Effects.h"

namespace k99v3 {

// This is an independent host-only layer composer; the original 50 modes and IDs remain unchanged.

// The autonomous backgrounds are the distinct idle fields of the existing effects.
// Foregrounds reuse the existing press animation trajectories (without their old background).
constexpr std::array<int,14> BackgroundKinds{{
    StaticGlow, Breathing, SpectrumCycle, SpectrumWave, GradientFlow,
    LivingAurora, MatrixRain, Starfield, DiagonalPrism, CenterOut,
    Scanner, FireflyDrift, PolarVortex, OceanTide
}};
constexpr std::array<int,36> ForegroundKinds{{
    DualReactive, GradientReactive, RippleBurst, KeyComet, LivingAurora,
    MatrixReactive, StarfieldReactive, AuroraShockwave, ReactiveSpectrum,
    EmberKeys, FireSpread, IceBloom, OceanEcho, PlasmaOrbit, LightningTrace,
    CircuitTrace, CrossPulse, ColumnPulse, RowSweep, RainbowRipple,
    NeonEcho, InvertedPulse, PixelShock, DiamondWave, TwinComets, KeyBloom,
    KeyHold, DiagonalStreak, RainCascade, OrbitingSparks, Fireworks,
    MagneticField, PulseGrid, ReactiveSand, ReactiveZen, ReactiveWaveform
}};
inline bool IsValidBackground(int kind) {
    return std::find(BackgroundKinds.begin(),BackgroundKinds.end(),kind)!=BackgroundKinds.end();
}
inline bool IsValidForeground(int kind) {
    return std::find(ForegroundKinds.begin(),ForegroundKinds.end(),kind)!=ForegroundKinds.end();
}
inline const char* LayerLabel(int kind) {
    switch(kind) {
        case DualReactive:return "Single Key Fade";
        case StaticGlow:return "Static Glow";
        case Breathing:return "Breathing";
        case SpectrumCycle:return "Spectrum Cycle";
        case SpectrumWave:return "Spectrum Wave";
        case GradientFlow:return "Gradient Flow";
        case GradientReactive:return "Smooth Key Bloom";
        case RippleBurst:return "Ripple Burst";
        case KeyComet:return "Key Comet";
        case LivingAurora:return "Living Aurora";
        case MatrixRain:return "Matrix Rain";
        case Starfield:return "Starfield";
        default:break;
    }
    for(const auto& mode:ExtraModes) if(mode.id==kind) return mode.name;
    return "Unknown";
}
inline const char* BackgroundLabel(int kind) {
    return IsValidBackground(kind) ? LayerLabel(kind) : "Unknown";
}
inline const char* ForegroundLabel(int kind) {
    if(kind==LivingAurora) return "Aurora Glow";
    return IsValidForeground(kind) ? LayerLabel(kind) : "Unknown";
}

struct LayerSettings {
    int kind = GradientFlow;
    unsigned speed = 5, direction = 1;
    int trail_ms = 800, tail_cells = 4, ripple_width = 1;
    // Background: up to three palette colors. Foreground: [0]=primary accent,
    // [1]=secondary accent, [2] reserved for future three-tone trajectories.
    std::array<Color,3> palette{{{100,30,190},{22,150,210},{255,190,40}}};
    // Optional since Studio 2.3; old layer aggregate fields are unchanged.
    unsigned press_direction=PressOriginal;
};
struct CompositorSettings {
    LayerSettings background{};
    LayerSettings foreground{RippleBurst,5,1,800,4,1,{{{255,190,40},{22,150,210},{255,255,255}}}};
    unsigned blend = 100, brightness = 100;
    bool auto_complement = false;
};

inline CompositorSettings NormalizeCompositor(CompositorSettings c) {
    if(!IsValidBackground(c.background.kind)) c.background.kind=GradientFlow;
    if(!IsValidForeground(c.foreground.kind)) c.foreground.kind=RippleBurst;
    for(auto* layer : {&c.background,&c.foreground}) {
        layer->speed=std::clamp(layer->speed,1u,10u);
        layer->direction=std::min(layer->direction,3u);
        if(layer->press_direction>PressOriginal||!SupportsPressDirection(layer->kind))layer->press_direction=PressOriginal;
        layer->trail_ms=std::clamp(layer->trail_ms,250,3000);
        layer->tail_cells=std::clamp(layer->tail_cells,1,8);
        layer->ripple_width=std::clamp(layer->ripple_width,1,4);
    }
    c.blend=std::min(c.blend,100u);
    c.brightness=std::min(c.brightness,100u);
    return c;
}

class Compositor {
public:
    using Time=Effects::Time;

    // Always normalize input at this boundary. Changing a palette, speed, blend or
    // brightness keeps the active effect state. Switching either effect starts a
    // fresh corresponding layer; no press history is transferred to a new kind.
    void Configure(CompositorSettings settings,Time now) {
        now=ValidTime(now);
        settings=NormalizeCompositor(settings);
        const bool reset_bg=!configured_ || settings_.background.kind!=settings.background.kind;
        const bool reset_fg=!configured_ || settings_.foreground.kind!=settings.foreground.kind;
        settings_=settings;
        ApplyLayer(background_,settings_.background);
        ApplyLayer(paint_,settings_.foreground);
        ApplyLayer(mask_,settings_.foreground);
        // Hybrid reactive modes originally used the first 2 palette entries for
        // their idle field and the third for the press. In the reactive layer the
        // field is black; only the press shape survives. Other modes used [0]
        // as a flat backdrop. White-target render supplies the actual alpha.
        paint_.palette=OverlayPalette(settings_.foreground,settings_.foreground.palette[0],settings_.foreground.palette[1]);
        mask_.palette=OverlayPalette(settings_.foreground,Color{255,255,255},Color{255,255,255});
        if(reset_bg) background_.Reset(now);
        if(reset_fg) ResetForeground(now);
        configured_=true;
    }

    void Reset(Time now) {
        now=ValidTime(now);
        if(!configured_) { Configure(settings_,now); return; }
        background_.Reset(now);
        ResetForeground(now);
    }

    void Press(unsigned usage,Time now) {
        now=ValidTime(now);
        if(!configured_) Configure(settings_,now);
        const int idx=KeyForUsage(usage);
        if(idx<0) return; // never process Fn or unknown HID usages
        const auto i=static_cast<std::size_t>(idx);
        if(active_[i]) {
            const double a=std::chrono::duration<double>(now-times_[i]).count();
            if(a>=settings_.foreground.trail_ms/1000.0 &&
               !(settings_.foreground.kind==KeyHold&&held_[i]&&a<30.0))
                Expire(i);
        }
        times_[i]=now;
        active_[i]=true;
        held_[i]=settings_.foreground.kind==KeyHold;
        paint_.Press(usage,now);
        mask_.Press(usage,now);
    }

    void Release(unsigned usage,Time now) {
        now=ValidTime(now);
        const int idx=KeyForUsage(usage);
        if(idx<0||!configured_||settings_.foreground.kind!=KeyHold) return;
        const auto i=static_cast<std::size_t>(idx);
        if(held_[i]) {
            held_[i]=false;
            times_[i]=now;
            active_[i]=true;
        }
        paint_.Release(usage,now);
        mask_.Release(usage,now);
    }

    Frame Render(Time now) {
        now=ValidTime(now);
        if(!configured_) Configure(settings_,now);
        auto result=background_.Render(now);
        const double life=settings_.foreground.trail_ms/1000.0;
        std::array<double,KeyCount> age{};
        bool have_active=false;
        for(std::size_t i=0;i<KeyCount;++i) {
            age[i]=-1;
            if(!active_[i]) continue;
            const double a=std::chrono::duration<double>(now-times_[i]).count();
            if(a<0) continue;
            if(settings_.foreground.kind==KeyHold&&held_[i]&&a<30.0) age[i]=0;
            else if(a<life) age[i]=a;
            else {Expire(i);continue;}
            have_active=true;
        }
        if(have_active&&settings_.blend>0&&settings_.brightness>0) {
            const int kind=settings_.foreground.kind;
            const double blend=settings_.blend/100.0;
            // These key-only effects natively derive their accent from their old
            // backdrop. Re-derive it from the *selected* background instead.
            if(kind==DualReactive||kind==GradientReactive||kind==ReactiveSpectrum) {
                for(std::size_t i=0;i<KeyCount;++i) {
                    const Color base=ReadKey(result,i);
                    double a=0;
                    if(kind==ReactiveSpectrum) {
                        for(std::size_t j=0;j<KeyCount;++j) if(age[j]>=0) {
                            const double dx=Positions[i].x-Positions[j].x,dy=Positions[i].y-Positions[j].y;
                            a=std::max(a,SpectrumPressWeight(i==j,dx,dy,Sat(age[j]/life))*DirectionSector(dx,dy,settings_.foreground.press_direction));
                        }
                    } else if(age[i]>=0) {
                        a=kind==DualReactive ? 1-Sat(age[i]/life) : 1-Smooth(age[i]/life);
                    }
                    if(a<=0)continue;
                    Color accent=settings_.foreground.palette[0];
                    if(settings_.auto_complement) accent=Complement(base);
                    else if(kind==ReactiveSpectrum) {
                        const double phase=std::max(0.0,std::chrono::duration<double>(now-paint_.origin).count());
                        const double h=Positions[i].x/16.0-phase*(0.07+0.045*settings_.foreground.speed);
                        accent=Mix(settings_.foreground.palette[0],settings_.foreground.palette[1],0.5+0.5*std::sin(Tau*h));
                    }
                    const auto c=Mix(base,accent,a*blend);
                    SetKey(result,i,c[0],c[1],c[2]);
                }
            } else {
                const auto alpha_frame=mask_.Render(now);
                // Only render physical accent colors when auto-complement is off.
                const auto color_frame=settings_.auto_complement ? Frame{} : paint_.Render(now);
                for(std::size_t i=0;i<KeyCount;++i) {
                    const Color base=ReadKey(result,i);
                    const Color mask=ReadKey(alpha_frame,i);
                    const double alpha=*std::max_element(mask.begin(),mask.end())/255.0;
                    if(alpha<=0) continue;
                    double strength=blend;
                    // Reactive Zen's standalone whole-field pulse is softened
                    // in the layered mode; distant keys must keep the backdrop.
                    if(kind==ReactiveZen) {
                        double proximity=0;
                        for(std::size_t j=0;j<KeyCount;++j) if(age[j]>=0) {
                            const double dx=Positions[i].x-Positions[j].x;
                            const double dy=Positions[i].y-Positions[j].y;
                            const double range=6.0+2.0*Sat(age[j]/life);
                            proximity=std::max(proximity,1-Smooth(std::hypot(dx,dy)/range));
                        }
                        strength*=proximity;
                    }
                    if(strength<=0) continue;
                    Color c{};
                    if(settings_.auto_complement) {
                        c=Mix(base,Complement(base),alpha*strength);
                    } else {
                        // The effect renderer has already multiplied its beam
                        // color by alpha against black. Blend premultiplied RGB
                        // directly, never divide by a near-zero alpha.
                        const Color premul=ReadKey(color_frame,i);
                        for(unsigned ch=0;ch<3;++ch) {
                            const double v=base[ch]*(1-alpha*strength)+premul[ch]*strength;
                            c[ch]=static_cast<uint8_t>(std::clamp(std::lround(v),0L,255L));
                        }
                    }
                    SetKey(result,i,c[0],c[1],c[2]);
                }
            }
        }
        if(settings_.brightness<100) {
            for(auto& c:result) c=ScaleBrightness(c,settings_.brightness);
        }
        return result;
    }

    const CompositorSettings& Settings() const { return settings_; }

private:
    // The existing Effects engine reserves Time{} as an unset timestamp.
    // Avoid that sentinel even in deterministic tests at the clock epoch.
    static Time ValidTime(Time now) { return now==Time{} ? now+Time::duration{1} : now; }

    static void ApplyLayer(Effects& e,const LayerSettings& s) {
        e.kind=s.kind; e.speed=s.speed; e.brightness=100; e.direction=s.direction; e.press_direction=s.press_direction;
        e.trail_ms=s.trail_ms; e.tail_cells=s.tail_cells; e.ripple_width=s.ripple_width;
        e.palette=s.palette;
    }

    static std::array<Color,3> OverlayPalette(const LayerSettings& s,Color primary,Color secondary) {
        const Color black{0,0,0};
        if(s.kind==LivingAurora||s.kind==MatrixReactive||s.kind==StarfieldReactive||s.kind==AuroraShockwave)
            return {{black,black,primary}};
        return {{black,primary,secondary}};
    }

    static Color ReadKey(const Frame& f,std::size_t i) {
        const auto slot=static_cast<std::size_t>(Layout[i].slots[0]);
        return {f[3*slot],f[3*slot+1],f[3*slot+2]};
    }

    void Expire(std::size_t i) {
        active_[i]=held_[i]=false;
        for(auto* engine : {&paint_,&mask_}) {
            engine->presses[i]=Time{};
            engine->held[i]=false;
            engine->heat[i]=0;
        }
    }

    void ResetForeground(Time now) {
        paint_.Reset(now); mask_.Reset(now);
        times_.fill(Time{}); active_.fill(false); held_.fill(false);
    }

    CompositorSettings settings_{};
    bool configured_=false;
    Effects background_,paint_,mask_;
    std::array<Time,KeyCount> times_{};
    std::array<bool,KeyCount> active_{},held_{};
};

} // namespace k99v3
