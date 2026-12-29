// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Reactive.h"
#include <cmath>

namespace k99v3 {
using Color=std::array<uint8_t,3>;
struct Point { double x,y; };
constexpr std::array<Point,KeyCount> Positions={{
    {1.1520,1.1488},
    {2.3442,1.1488},
    {3.3413,1.1488},
    {4.3384,1.1488},
    {5.3355,1.1488},
    {6.5277,1.1488},
    {7.5249,1.1488},
    {8.5220,1.1488},
    {9.5190,1.1488},
    {10.7112,1.1488},
    {11.7084,1.1488},
    {12.7055,1.1488},
    {13.7026,1.1488},
    {14.8948,1.1488},
    {1.1520,2.3627},
    {2.1491,2.3627},
    {3.1462,2.3627},
    {4.1433,2.3627},
    {5.1405,2.3627},
    {6.1375,2.3627},
    {7.1347,2.3627},
    {8.1318,2.3627},
    {9.1289,2.3627},
    {10.1260,2.3627},
    {11.1231,2.3627},
    {12.1202,2.3627},
    {13.1173,2.3627},
    {14.5046,2.3627},
    {1.3905,3.3598},
    {2.6260,3.3598},
    {3.6231,3.3598},
    {4.6202,3.3598},
    {5.6173,3.3598},
    {6.6144,3.3598},
    {7.6115,3.3598},
    {8.6087,3.3598},
    {9.6058,3.3598},
    {10.6029,3.3598},
    {11.6000,3.3598},
    {12.5971,3.3598},
    {13.5942,3.3598},
    {14.7430,3.3598},
    {1.5205,4.3569},
    {2.8861,4.3569},
    {3.8832,4.3569},
    {4.8803,4.3569},
    {5.8775,4.3569},
    {6.8745,4.3569},
    {7.8717,4.3569},
    {8.8688,4.3569},
    {9.8659,4.3569},
    {10.8630,4.3569},
    {11.8601,4.3569},
    {12.8572,4.3569},
    {14.3745,4.3569},
    {1.7481,5.3540},
    {3.3413,5.3540},
    {4.3384,5.3540},
    {5.3355,5.3540},
    {6.3326,5.3540},
    {7.3297,5.3540},
    {8.3269,5.3540},
    {9.3240,5.3540},
    {10.3211,5.3540},
    {11.3182,5.3540},
    {12.3153,5.3540},
    {13.6267,5.3540},
    {1.2821,6.3512},
    {2.5393,6.3512},
    {3.7965,6.3512},
    {7.4381,6.3512},
    {10.9497,6.3512},
    {11.9468,6.3512},
    {12.9439,6.3512},
    {15.1332,5.5491},
    {14.1361,6.5462},
    {15.1332,6.5462},
    {16.1303,6.5462},
    {16.3254,1.1488},
    {17.3225,1.1488},
    {18.3196,1.1488},
    {19.3167,1.1488},
    {16.3254,2.3627},
    {17.3225,2.3627},
    {18.3196,2.3627},
    {19.3167,2.3627},
    {16.3254,3.3598},
    {17.3225,3.3598},
    {18.3196,3.3598},
    {16.3254,4.3569},
    {17.3225,4.3569},
    {18.3196,4.3569},
    {19.3167,3.8584},
    {16.3254,5.3540},
    {17.3225,5.3540},
    {18.3196,5.3540},
    {17.3225,6.3512},
    {18.3196,6.3512},
    {19.3167,5.8526},
}};
enum EffectID : int {
    DualReactive=0x100,
    StaticGlow=0x101, Breathing=0x102, SpectrumCycle=0x103, SpectrumWave=0x104,
    GradientFlow=0x105, GradientReactive=0x106, RippleBurst=0x107, KeyComet=0x108,
    LivingAurora=0x109, MatrixRain=0x10A, Starfield=0x10B,
    MatrixReactive=0x10C,
    StarfieldReactive=0x10D,
    AuroraShockwave=0x10E,
    ReactiveSpectrum=0x10F,
    EmberKeys=0x110,
    FireSpread=0x111,
    IceBloom=0x112,
    OceanEcho=0x113,
    PlasmaOrbit=0x114,
    LightningTrace=0x115,
    CircuitTrace=0x116,
    CrossPulse=0x117,
    ColumnPulse=0x118,
    RowSweep=0x119,
    RainbowRipple=0x11A,
    NeonEcho=0x11B,
    InvertedPulse=0x11C,
    PixelShock=0x11D,
    DiamondWave=0x11E,
    TwinComets=0x11F,
    KeyBloom=0x120,
    KeyHold=0x121,
    DiagonalStreak=0x122,
    RainCascade=0x123,
    OrbitingSparks=0x124,
    Fireworks=0x125,
    MagneticField=0x126,
    PulseGrid=0x127,
    ReactiveSand=0x128,
    ReactiveZen=0x129,
    ReactiveWaveform=0x12A,
    DiagonalPrism=0x12B,
    CenterOut=0x12C,
    Scanner=0x12D,
    FireflyDrift=0x12E,
    PolarVortex=0x12F,
    OceanTide=0x130
};
struct ExtraModeSpec { int id; const char* name; std::array<Color,3> palette; unsigned colors; bool direction; const char* description; };
constexpr std::array<ExtraModeSpec,37> ExtraModes={{
    {MatrixReactive, "Matrix Rain Reactive", {{{12,2,30},{160,70,255},{255,208,77}}}, 3, false, "Falling rain and a bright vertical echo below the pressed key"},
    {StarfieldReactive, "Starfield Reactive", {{{20,5,45},{190,130,255},{255,245,201}}}, 3, false, "Twinkling stars and a local constellation burst"},
    {AuroraShockwave, "Aurora Shockwave", {{{70,12,135},{22,150,210},{255,190,40}}}, 3, false, "Living gradient with soft concentric waves"},
    {ReactiveSpectrum, "Reactive Spectrum", {{{0,0,0},{0,0,0},{0,0,0}}}, 0, true, "Moving spectrum with a short expanding opposite-hue halo"},
    {EmberKeys, "Ember Heatmap", {{{18,4,9},{206,40,24},{255,224,100}}}, 3, false, "Repeated presses build a decaying hotspot with a local heat halo"},
    {FireSpread, "Fire Spread", {{{28,7,10},{255,75,25},{255,226,107}}}, 3, false, "Ignition with upward flickering plume"},
    {IceBloom, "Ice Crystal Bloom", {{{3,26,55},{50,191,255},{227,255,255}}}, 3, false, "Six crystalline spokes radiate from the key"},
    {OceanEcho, "Ocean Echo", {{{5,33,53},{22,139,181},{183,255,250}}}, 3, false, "Damped multiple rings like water ripples"},
    {PlasmaOrbit, "Plasma Spiral", {{{33,5,61},{155,70,255},{255,120,210}}}, 3, false, "Rotating spiral lobes propagate out"},
    {LightningTrace, "Lightning Trace", {{{12,13,36},{108,146,255},{245,247,255}}}, 3, false, "Zigzag bolt branches across the pressed row"},
    {CircuitTrace, "Circuit Trace", {{{6,27,22},{34,222,150},{189,255,215}}}, 3, false, "Angular traces travel along a circuit path"},
    {CrossPulse, "Cross Pulse", {{{33,10,65},{221,57,255},{255,255,255}}}, 3, false, "Cross-shaped impulses spread along axes"},
    {ColumnPulse, "Column Pulse", {{{16,28,50},{65,182,255},{242,255,255}}}, 3, false, "An elastic pillar expands vertically"},
    {RowSweep, "Row Sweep", {{{37,13,50},{244,70,172},{255,216,132}}}, 3, false, "Two horizontal heads race apart"},
    {RainbowRipple, "Rainbow Ripple", {{{16,16,29},{0,0,0},{0,0,0}}}, 1, false, "Expanding broken rainbow ring with a spiral wake"},
    {NeonEcho, "Neon Echo", {{{35,6,75},{36,232,212},{255,88,201}}}, 3, false, "Three distinct staggered neon echoes in different colors"},
    {InvertedPulse, "Negative Pulse", {{{124,44,187},{11,2,24},{212,150,255}}}, 3, false, "Pressed zone becomes a soft shadow rim"},
    {PixelShock, "Pixel Shock", {{{16,10,40},{102,242,186},{255,238,194}}}, 3, false, "Expanding square pulses"},
    {DiamondWave, "Diamond Wave", {{{24,10,56},{189,87,252},{120,240,255}}}, 3, false, "Sharp angular diamond bands with luminous corners"},
    {TwinComets, "Twin Comet", {{{23,8,46},{255,173,57},{66,223,255}}}, 3, true, "Opposite moving comets in two colors"},
    {KeyBloom, "Key Bloom", {{{34,15,66},{243,118,194},{255,241,226}}}, 3, false, "Five clearly defined expanding petals around a key"},
    {KeyHold, "Hold and Fade", {{{33,10,65},{255,190,40},{0,0,0}}}, 2, false, "Key remains accent while held then fades on release"},
    {DiagonalStreak, "Diagonal Streak", {{{12,20,56},{60,174,241},{255,202,66}}}, 3, true, "Diagonal travelling light trail"},
    {RainCascade, "Rain Cascade", {{{9,31,34},{53,236,202},{186,255,216}}}, 3, false, "A press cascades into neighboring columns"},
    {OrbitingSparks, "Orbiting Sparks", {{{32,13,64},{212,121,255},{255,240,177}}}, 3, false, "Three sparks orbit and disperse around a key"},
    {Fireworks, "Fireworks", {{{9,9,26},{255,104,165},{255,241,176}}}, 3, false, "Six expanding sparks with short comet wakes"},
    {MagneticField, "Magnetic Field", {{{16,27,50},{81,214,229},{142,121,255}}}, 3, false, "Curved magnetic field arcs around the key"},
    {PulseGrid, "Pulse Grid", {{{20,10,40},{127,80,255},{56,243,199}}}, 3, false, "Checkerboard cells pulse outward with phase offsets"},
    {ReactiveSand, "Reactive Sand", {{{26,16,8},{242,176,99},{255,240,199}}}, 3, false, "Soft descending grains with spreading drift"},
    {ReactiveZen, "Reactive Zen", {{{23,19,53},{119,126,188},{245,214,160}}}, 3, false, "Whole-field calming color breath on touch"},
    {ReactiveWaveform, "Reactive Waveform", {{{12,23,56},{66,190,216},{255,207,119}}}, 3, false, "A travelling sine wave ripples across the rows"},
    {DiagonalPrism, "Diagonal Prism", {{{87,32,170},{34,195,192},{255,216,74}}}, 3, true, "Three-color diagonal prism moves across the board"},
    {CenterOut, "Center Out", {{{9,15,44},{183,99,239},{68,231,219}}}, 3, false, "Soft symmetric bands bloom from keyboard center"},
    {Scanner, "Scanner", {{{20,9,30},{249,90,188},{255,182,63}}}, 3, true, "A ping-pong scanner with a glow trail"},
    {FireflyDrift, "Firefly Drift", {{{11,20,40},{217,243,149},{83,173,152}}}, 3, false, "Slow drifting luminous particles"},
    {PolarVortex, "Polar Vortex", {{{35,17,101},{46,222,221},{252,127,182}}}, 3, false, "Rotating angular color field"},
    {OceanTide, "Ocean Tide", {{{4,24,50},{27,132,201},{169,242,234}}}, 3, false, "Layered, gently rolling surf"},
}};
// Direction override is deliberately independent of OpenRGB mode.direction.
// IDs, names, flags and legacy mode directions remain profile-compatible.
enum PressDirection : unsigned { PressLeft=0, PressRight=1, PressUp=2, PressDown=3, PressOmni=4, PressOriginal=5 };
inline bool SupportsPressDirection(int id) {
    switch(id) {
        case RippleBurst: case KeyComet: case LivingAurora: case MatrixReactive:
        case StarfieldReactive: case AuroraShockwave: case ReactiveSpectrum: case FireSpread: case IceBloom:
        case OceanEcho: case PlasmaOrbit: case LightningTrace: case CircuitTrace:
        case CrossPulse: case ColumnPulse: case RowSweep: case RainbowRipple:
        case NeonEcho: case InvertedPulse: case PixelShock: case DiamondWave:
        case TwinComets: case KeyBloom: case DiagonalStreak: case RainCascade:
        case OrbitingSparks: case Fireworks: case MagneticField: case PulseGrid:
        case ReactiveSand: case ReactiveZen: case ReactiveWaveform: return true;
        default: return false;
    }
}
inline bool SupportsBackgroundDirection(int id) {
    return id==SpectrumWave||id==GradientFlow||id==MatrixRain||
           id==DiagonalPrism||id==Scanner;
}
inline const char* PressDirectionName(unsigned value) {
    switch(value) {
        case PressLeft:return "Left"; case PressRight:return "Right";
        case PressUp:return "Up"; case PressDown:return "Down";
        case PressOmni:return "Omni (from key)";
        default:return "Original";
    }
}
struct DirectedOffset { double along,side; };
inline DirectedOffset DirectionOffset(double dx,double dy,unsigned dir) {
    switch(dir) {
        case PressLeft:return {-dx,dy};
        case PressRight:return {dx,dy};
        case PressUp:return {-dy,dx};
        case PressDown:return {dy,dx};
        default:return {std::hypot(dx,dy),0.0};
    }
}
inline bool NeedsInput(int id) {
    return id==DualReactive||id==GradientReactive||id==RippleBurst||id==KeyComet||id==LivingAurora||(id>=MatrixReactive&&id<=ReactiveWaveform);
}
inline double Sat(double x) { return std::clamp(x,0.0,1.0); }
inline double Frac(double x) { return x-std::floor(x); }
constexpr double Tau=6.283185307179586;
inline Color Mix(Color a,Color b,double t) {
    t=Sat(t); Color c{};
    for(unsigned n=0;n<3;++n) c[n]=static_cast<uint8_t>(std::lround(a[n]+(b[n]-static_cast<double>(a[n]))*t));
    return c;
}
inline Color Tint(Color c,double v) { return Mix({0,0,0},c,v); }
inline Color Complement(Color c) {
    auto lo=*std::min_element(c.begin(),c.end()), hi=*std::max_element(c.begin(),c.end());
    // RGB hue rotation 180 degrees at constant HSV value and saturation.
    if(hi-lo<12) return hi<128?Color{255,190,40}:Color{32,15,85}; // neutral hue is undefined
    return {static_cast<uint8_t>(hi+lo-c[0]),static_cast<uint8_t>(hi+lo-c[1]),static_cast<uint8_t>(hi+lo-c[2])};
}
inline Color Rainbow(double h) {
    // Standard full-saturation RGB wheel (red at h=0).
    const double f=Frac(h)*6; const int s=static_cast<int>(f);
    const auto t=static_cast<uint8_t>(std::lround(255*(f-s)));
    switch(s) { case 0:return {255,t,0}; case 1:return {static_cast<uint8_t>(255-t),255,0}; case 2:return {0,255,t}; case 3:return {0,static_cast<uint8_t>(255-t),255}; case 4:return {t,0,255}; default:return {255,0,static_cast<uint8_t>(255-t)}; }
}
inline double Smooth(double x) { x=Sat(x); return x*x*(3-2*x); }
// Keep a radial effect's unique geometry; for a cardinal direction reveal only
// the forward sector with a soft boundary. The pressed key itself always lights.
inline double DirectionSector(double dx,double dy,unsigned direction) {
    if(direction>=PressOmni)return 1.0;
    const auto offset=DirectionOffset(dx,dy,direction);
    const double d=std::hypot(dx,dy);
    if(d<0.25)return 1.0;
    return Smooth((offset.along/d+.12)/.62);
}

inline uint32_t Hash(uint32_t x) {
    x^=x>>16; x*=0x7feb352du; x^=x>>15; x*=0x846ca68bu; return x^(x>>16);
}
inline double Random01(uint32_t x) { return (Hash(x)&0xFFFFFFu)/16777216.0; }
struct Effects {
    using Clock=Reactive::Clock;
    using Time=Reactive::Time;
    std::array<Time,KeyCount> presses{};
    std::array<bool,KeyCount> held{};
    std::array<double,KeyCount> heat{};
    Time origin{};
    int kind=GradientFlow;
    unsigned speed=5,brightness=100,direction=1,press_direction=PressOriginal;
    int trail_ms=800,tail_cells=4,ripple_width=1;
    std::array<Color,3> palette{{{100,30,190},{22,150,210},{255,190,40}}};
    void Reset(Time now) { presses.fill(Time{}); held.fill(false); heat.fill(0); origin=now; }
    void Press(unsigned usage,Time now) {
        const int i=KeyForUsage(usage);
        if(!NeedsInput(kind)||i<0) return;
        const auto n=static_cast<std::size_t>(i);
        if(kind==EmberKeys) {
            double elapsed=presses[n]==Time{}?10.0:std::max(0.0,std::chrono::duration<double>(now-presses[n]).count());
            heat[n]=std::min(1.0,heat[n]*std::exp(-elapsed*2.0)+0.38);
        }
        if(kind==KeyHold) held[n]=true;
        presses[n]=now;
    }
    void Release(unsigned usage,Time now) {
        const int i=KeyForUsage(usage);
        if(kind!=KeyHold||i<0) return;
        auto n=static_cast<std::size_t>(i);
        if(held[n]) { held[n]=false; presses[n]=now; }
    }
    static double Axis(Point p,unsigned dir) {
        switch(dir) {
            case 0: return -p.x; // left
            case 2: return -p.y; // up
            case 3: return p.y;  // down
            default:return p.x;  // right
        }
    }
    double Gradient(Point p,double phase) const {
        return 0.5+0.5*std::sin(Tau*(Axis(p,direction)/15.0-phase));
    }
    Color RenderExtra(std::size_t i, Point p, double seconds, double phase, double s, double life, double tail, double width, const std::array<double,KeyCount>& age) const;
    Frame Render(Time now) {
        Frame f{};
        const double s=std::clamp(speed,1u,10u);
        const double seconds=std::max(0.0,std::chrono::duration<double>(now-origin).count());
        const double pace=0.07+0.045*s;
        const double phase=seconds*pace;
        const double life=std::clamp(trail_ms,250,3000)/1000.0;
        const double tail=std::clamp(tail_cells,1,8);
        const double width=std::clamp(ripple_width,1,4)*0.55;
        std::array<double,KeyCount> age{};
        for(std::size_t i=0;i<KeyCount;++i) {
            age[i]=-1;
            if(presses[i]==Time{}) continue;
            const double a=std::chrono::duration<double>(now-presses[i]).count();
            if(kind==KeyHold&&held[i]&&a>=0&&a<30.0) {age[i]=0;continue;}
            if(a<0||a>=life) { presses[i]=Time{}; held[i]=false; heat[i]=0; continue; }
            age[i]=a;
        }
        for(std::size_t i=0;i<KeyCount;++i) {
            const Point p=Positions[i];
            Color c=palette[0];
            const double gradient=Gradient(p,phase);
            double intensity=0;
            switch(kind) {
                case StaticGlow: break;
                case Breathing: c=Mix(palette[0],palette[1],0.5-0.5*std::cos(Tau*phase)); break;
                case SpectrumCycle: c=Rainbow(phase); break;
                case SpectrumWave: c=Rainbow(Axis(p,direction)/16.0-phase); break;
                case GradientFlow: c=Mix(palette[0],palette[1],gradient); break;
                case GradientReactive:
                    c=Mix(palette[0],palette[1],gradient);
                    if(age[i]>=0) c=Mix(c,Complement(c),1-Smooth(age[i]/life));
                    break;
                case RippleBurst: {
                    for(std::size_t j=0;j<KeyCount;++j) if(age[j]>=0) {
                        const double dx=p.x-Positions[j].x,dy=p.y-Positions[j].y;
                        const double u=Sat(age[j]/life);
                        const double radius=life*(4+1.15*s)*Smooth(u);
                        const double d=std::sqrt(dx*dx+dy*dy);
                        const double sigma=0.85+width;
                        const double a=(1-Smooth(u))*std::exp(-0.5*std::pow((d-radius)/sigma,2));
                        intensity=std::max(intensity,a*DirectionSector(dx,dy,press_direction));
                    }
                    c=Mix(c,palette[1],intensity); break;
                }
                case KeyComet: {
                    for(std::size_t j=0;j<KeyCount;++j) if(age[j]>=0) {
                        const Point q=Positions[j];
                        const auto d=DirectionOffset(p.x-q.x,p.y-q.y,press_direction==PressOriginal?direction:press_direction);
                        const double travel=d.along;
                        const double side=std::abs(d.side);
                        const double head=age[j]*(4+1.5*s);
                        const double lag=head-travel;
                        if(lag< -0.5||lag>tail) continue;
                        const double a=(1-Smooth(age[j]/life))*std::exp(-side*side*1.6)*Sat(1-std::abs(lag)/tail);
                        intensity=std::max(intensity,a*DirectionSector(p.x-q.x,p.y-q.y,press_direction));
                    }
                    c=Mix(c,palette[1],intensity); break;
                }
                case LivingAurora: {
                    const double field=0.5+0.5*std::sin(Tau*(p.x/17.0+p.y/8.0-phase*0.6)+0.7*std::sin(Tau*(phase*0.3+p.y/5.0)));
                    c=Mix(palette[0],palette[1],field);
                    for(std::size_t j=0;j<KeyCount;++j) if(age[j]>=0) {
                        const double dx=p.x-Positions[j].x,dy=p.y-Positions[j].y;
                        const double spread=1.2+age[j]*(1.5+s*.25);
                        const double a=(1-Smooth(age[j]/life))*std::exp(-(dx*dx+dy*dy)/(spread*spread));
                        intensity=std::max(intensity,a*DirectionSector(dx,dy,press_direction));
                    }
                    c=Mix(c,palette[2],intensity); break;
                }
                case MatrixRain: {
                    const unsigned column=static_cast<unsigned>(std::lround(p.x));
                    const double span=7.5+tail;
                    const double head=std::fmod(seconds*(1.0+0.65*s)+Random01(column+95)*span,span);
                    const double y=direction==2?7.0-p.y:p.y;
                    const double lag=head-y;
                    const double a=lag>=-0.4&&lag<=tail ? Sat(1-std::abs(lag)/tail) : 0;
                    c=Mix(palette[0],palette[1],a); break;
                }
                case Starfield: {
                    const double q=seconds*(0.15+0.07*s)+Random01(static_cast<unsigned>(i)+31)*9;
                    const auto cycle=static_cast<uint32_t>(std::fmod(std::floor(q),4294967296.0));
                    const double chance=Random01(static_cast<uint32_t>(i)*131u+cycle*7549u);
                    const double w=chance<0.44?std::pow(std::sin(3.141592653589793*Frac(q)),2):0.0;
                    c=Mix(palette[0],palette[1],w); break;
                }
                default:c=RenderExtra(i,p,seconds,phase,s,life,tail,width,age);break;
            }
            SetKey(f,i,ScaleBrightness(c[0],brightness),ScaleBrightness(c[1],brightness),ScaleBrightness(c[2],brightness));
        }
        return f;
    }
};
}
#include "MCHOSEK99V3ExtraEffects.inl"
