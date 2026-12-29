// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
namespace k99v3 {
inline double Bell(double x,double sigma) {
    const double z=x/std::max(0.1,sigma);
    return std::exp(-0.5*z*z);
}
inline double SpectrumPressWeight(bool center,double dx,double dy,double u) {
    const double halo=Bell(std::hypot(dx,dy)-(.3+2.6*Smooth(u)),.50)*Smooth(u*4)*.72;
    return (1-Smooth(u))*std::max(center?1-u*.6:0.0,halo);
}
inline Color ThreeColor(const std::array<Color,3>& p,double phase) {
    const double x=Frac(phase)*3;
    const unsigned i=static_cast<unsigned>(x);
    return Mix(p[i],p[(i+1)%3],Smooth(x-i));
}
inline Color Effects::RenderExtra(std::size_t i, Point p, double seconds, double phase, double s,
                                 double life, double tail, double width, const std::array<double,KeyCount>& age) const
{
    constexpr double Pi=Tau/2;
    constexpr Point center{10.2,3.8};
    double x=p.x-center.x, y=p.y-center.y, radius=std::hypot(x,y);
    Color base=palette[0], hit=palette[1], out=base;

    // Autonomous foundations. Each has a separate spatial/temporal function.
    auto rain=[&](){
        const auto col=static_cast<unsigned>(std::lround(p.x));
        const double span=7.5+tail;
        const double head=std::fmod(seconds*(1.0+.65*s)+Random01(col+95)*span,span);
        const double lag=head-(direction==2?7.0-p.y:p.y);
        return Mix(palette[0],palette[1],lag>=-.4&&lag<=tail?Sat(1-std::abs(lag)/tail):0.0);
    };
    auto stars=[&](){
        const double q=seconds*(.15+.07*s)+Random01(static_cast<unsigned>(i)+31)*9;
        const auto cycle=static_cast<uint32_t>(std::fmod(std::floor(q),4294967296.0));
        const double chance=Random01(static_cast<uint32_t>(i)*131u+cycle*7549u);
        return Mix(palette[0],palette[1],chance<.44?std::pow(std::sin(Pi*Frac(q)),2):0.0);
    };
    switch(kind) {
        case MatrixReactive: base=rain();hit=palette[2];break;
        case StarfieldReactive: base=stars();hit=palette[2];break;
        case AuroraShockwave:
            base=Mix(palette[0],palette[1],.5+.5*std::sin(Tau*(p.x/17+p.y/8-phase*.55)+.65*std::sin(Tau*(phase*.3+p.y/5))));
            hit=palette[2]; break;
        case ReactiveSpectrum:
            base=Rainbow(Axis(p,direction)/16-phase);hit=Complement(base);break;
        case DiagonalPrism: {
            const double a=(direction==0||direction==2?-p.x:p.x)+(direction==2||direction==3?p.y:-p.y);
            return ThreeColor(palette,a*.085-phase*.6);
        }
        case CenterOut: return ThreeColor(palette,radius*.14-phase*.72);
        case Scanner: {
            const bool v=direction==2||direction==3;
            const double range=v?5.4:19.0;
            const double originAxis=v?1.0:1.0;
            const double travel=(direction==0||direction==2)?.5+.5*std::cos(Tau*phase*.48):.5-.5*std::cos(Tau*phase*.48);
            const double head=originAxis+range*travel;
            const double axis=v?p.y:p.x;
            const double sign=(std::sin(Tau*phase*.48)>=0?1:-1)*(direction==0||direction==2?-1:1);
            const double lag=(head-axis)*sign;
            const double glow=lag>=0?std::exp(-lag/std::max(.5,tail*.45)):Bell(lag,.65);
            return Mix(Mix(palette[0],palette[1],.65*glow),palette[2],Bell(head-axis,.35));
        }
        case FireflyDrift: {
            double glow=0,accent=0;
            for(unsigned k=0;k<6;++k){
                const double a=seconds*(.18+.035*s)+Random01(k+20)*Tau;
                const double xx=10+8.5*std::sin(a*(.7+Random01(k+1)*.5));
                const double yy=3.7+2.6*std::sin(a*(1.0+Random01(k+4))+k);
                const double g=Bell(std::hypot(p.x-xx,p.y-yy),.65+.25*Random01(k+5))*(.5+.5*std::sin(a+k));
                if(k%2)accent=std::max(accent,g);else glow=std::max(glow,g);
            }
            return Mix(Mix(palette[0],palette[1],glow),palette[2],accent);
        }
        case PolarVortex: {
            const double a=std::atan2(y,x)/Tau;
            const double swirl=a+radius*.05-phase*.5;
            return ThreeColor(palette,swirl);
        }
        case OceanTide: {
            const double a=.5+.5*std::sin(Tau*(p.x*.052+p.y*.14-phase*.32)+.8*std::sin(Tau*(p.x*.09+phase*.15)));
            const double foam=Smooth((a-.72)/.28)*(.55+.45*std::sin(Tau*(p.x*.12-p.y*.09+phase*.28)));
            return Mix(Mix(palette[0],palette[1],a),palette[2],foam*.65);
        }
        default:break;
    }
    out=base;
    double best=0;
    for(std::size_t j=0;j<KeyCount;++j) {
        if(age[j]<0)continue;
        const Point q=Positions[j];
        const double a=age[j], u=Sat(a/life), decay=1-Smooth(u);
        const double dx=p.x-q.x,dy=p.y-q.y,d=std::hypot(dx,dy),theta=std::atan2(dy,dx);
        const bool omni=press_direction==PressOmni;
        const bool cardinal=press_direction<PressOmni;
        const auto directed=DirectionOffset(dx,dy,press_direction);
        // Direction-specific linear effects keep their original axes unless
        // explicitly overridden. Radial effects below use sector masking.
        const double travel=cardinal?directed.along:dx;
        const double side=cardinal?directed.side:dy;
        const double dropAlong=cardinal?directed.along:dy;
        const double dropSide=cardinal?directed.side:dx;
        const double arms=std::pow(std::abs(std::cos(theta*2)),8);
        const double r=life*(4.0+1.35*s)*Smooth(u);
        const double head=a*(4+1.35*s);
        const double pressCore=Bell(d,.5)*(1-Smooth(u*3.0));
        const double wide=.85+width;
        double w=0;
        Color beam=hit;
        switch(kind) {
            case MatrixReactive: {
                const double drop=a*(3.0+.65*s);
                const double pulse=omni ? Bell(d-drop,.75)*(.2+.8*arms)
                                        : Bell(dropSide,.48)*Bell(dropAlong-drop,.75);
                w=std::max(pressCore,pulse)*decay;
                break;
            }
            case StarfieldReactive: {
                const double ray=Random01(static_cast<uint32_t>(j*131+i*257));
                const double glow=Bell(d-(1.4+ray*2.7)*Smooth(u),.5+ray*.5);
                w=decay*std::max(pressCore,glow*(.25+.75*ray)*Bell(d,3.4));
                break;
            }
            case AuroraShockwave:
                w=decay*std::max(pressCore,.8*Bell(d-r,wide+u*.7));break;
            case ReactiveSpectrum: {
                // Short complementary halo, unlike the strictly key-only
                // Gradient Reactive and Dual Color Reactive effects.
                w=SpectrumPressWeight(i==j,dx,dy,u);
                break;
            }
            case EmberKeys: {
                const double hotspot=std::max(.18,heat[j])*std::pow(decay,.6+.12*s);
                const double halo=Smooth((heat[j]-.40)/.60)*Bell(d,.5+heat[j]*1.3)*.65;
                w=i==j?hotspot:hotspot*halo;
                beam=Mix(palette[1],palette[2],Smooth(heat[j])*(i==j?1.0:.5));
                break;
            }
            case FireSpread: {
                const double plume=-(.4+u*3.3);
                const double spread=.45+u*.9;
                const double flicker=.8+.2*std::sin(Tau*(a*(1.3+.15*s)+Random01(static_cast<uint32_t>(i+j*7))));
                const double forward=cardinal?-directed.along:dy;
                const double across=cardinal?directed.side:dx;
                const double lobes=.48+.52*std::pow(std::abs(std::cos(3*theta+u*1.8)),5);
                const double pulse=omni?Bell(d+plume,1.0+u)*lobes:Bell(across,spread)*Bell(forward-plume,1.0+u);
                w=decay*std::max(pressCore,pulse*flicker);
                beam=Mix(palette[1],palette[2],(omni?Bell(d+plume,.5):Bell(forward-plume,.5))*.8);
                break;
            }
            case IceBloom: {
                const double spokes=.18+.82*std::pow(std::abs(std::cos(theta*3)),5);
                w=decay*std::max(pressCore,Bell(d-r*.7,wide*.75)*spokes);
                beam=Mix(palette[1],palette[2],spokes);
                break;
            }
            case OceanEcho: {
                const double z=std::max(0.0,r-d);
                const double oscillation=.5+.5*std::cos(Tau*z/2.5);
                w=decay*std::max(pressCore,(d<=r+1?Bell(d-r,3.4)*oscillation*.85:0));
                beam=Mix(palette[1],palette[2],oscillation);
                break;
            }
            case PlasmaOrbit: {
                const double lobe=.18+.82*std::pow(.5+.5*std::cos(2*theta-d*.8-a*(2+s*.3)),3);
                w=decay*std::max(pressCore,Bell(d-r*.72,1.35)*lobe);
                beam=Mix(palette[1],palette[2],lobe);
                break;
            }
            case LightningTrace: {
                const double along=omni?d:(cardinal?travel:std::abs(dx));
                const double cross=omni?std::sin(theta*4)*d*.42:side;
                const double waveAxis=omni||cardinal?along:dx;
                const double zig=.85*std::sin(waveAxis*1.1+Random01(static_cast<uint32_t>(j))*Tau);
                const double main=Bell(cross-zig,.28)*Bell(along-head,1.1);
                const double branch=Bell(cross-zig-.78*std::sin(waveAxis*2),.33)*Bell(along-head*.65,.8)*.72;
                w=decay*std::max({pressCore,main,branch});
                beam=Mix(palette[1],palette[2],main);
                break;
            }
            case CircuitTrace: {
                // Source row to an elbow, then perpendicular along a column.
                const double ax=cardinal?travel:std::abs(dx),ay=std::abs(side);
                const double elbow=(j%2)?1:-1;
                const double route1=omni?std::max(Bell(dy,.28)*Bell(std::abs(dx)-head,1.2),Bell(dx,.28)*Bell(std::abs(dy)-head,1.2))*(d<=3.75?1:.1)
                                        : Bell(side,.28)*Bell(ax-head,1.2)*(ax<=3.75?1:.1);
                const double route2=omni?std::max(Bell(std::abs(dx)-3.2,.36)*Bell(3.2+std::abs(dy)-head,1.0),
                                                  Bell(std::abs(dy)-3.2,.36)*Bell(3.2+std::abs(dx)-head,1.0))*(head>=2?1:0)
                                        : Bell(travel-(cardinal?1:elbow)*3.2,.36)*Bell(3.2+ay-head,1.0)*(head>=2?1:0);
                w=decay*std::max({pressCore,route1,route2});
                beam=Mix(palette[1],palette[2],route2);
                break;
            }
            case CrossPulse:
                w=decay*std::max({pressCore,Bell(dx,.55)*Bell(std::abs(dy)-r,.95),Bell(dy,.55)*Bell(std::abs(dx)-r,.95)});break;
            case ColumnPulse: {
                const double axis=cardinal?directed.along:dy;
                const double cross=cardinal?directed.side:dx;
                const double radius=.65+u*(2.5+s*.15);
                // Diffuse expanding pillar/disc rather than another moving ring.
                w=decay*(omni?Bell(d,radius):Bell(cross,.58)*Bell(axis,radius));
                beam=Mix(palette[1],palette[2],Bell(omni?d:axis,.65));break;
            }
            case RowSweep: {
                const double axis=omni?d:(cardinal?travel:std::abs(dx));
                const double stripes=omni?(.18+.82*arms):Bell(side,.6+u*.55);
                w=decay*std::max(pressCore,stripes*Bell(axis-r,1.3));
                beam=Mix(palette[1],palette[2],Bell(axis-r,.35));break;
            }
            case RainbowRipple: {
                const double spin=theta*3-d*.8+u*5;
                const double arcs=.18+.82*std::pow(.5+.5*std::cos(spin),3);
                const double wake=Bell(d-r*.48,.6)*Smooth(u*3)*(.35+.65*std::pow(.5+.5*std::sin(spin),3));
                w=decay*std::max({pressCore,Bell(d-r,wide*.65)*arcs,wake*.62});
                beam=Rainbow(theta/Tau+u*.85+d*.065);break;
            }
            case NeonEcho: {
                const double first=Bell(d-r*1.12,.42+width*.28);
                const double second=Bell(d-r*.53,.40+width*.22)*Smooth(u*5);
                const double third=Bell(d-r*.18,.32+width*.18)*Smooth(u*3);
                w=decay*std::max({pressCore,first*.78,second,third*.55});
                beam=Mix(palette[1],palette[2],second/(.0001+first+second+third));
                break;
            }
            case InvertedPulse:
                w=decay*Bell(d,.95+u*1.2);
                beam=Mix(palette[1],palette[2],.30*Bell(d-(1+u*1.5),.30));break;
            case PixelShock:
                w=decay*std::max(pressCore,Bell(std::max(std::abs(dx),std::abs(dy))-r*.75,.6));
                beam=Mix(palette[1],palette[2],Bell(std::max(std::abs(dx),std::abs(dy))-r*.75,.23));break;
            case DiamondWave: {
                const double manhattan=std::abs(dx)+std::abs(dy);
                const double corners=std::pow(std::abs(std::cos(theta*2)),6);
                const double band=Bell(manhattan-r*1.2,.35+width*.3);
                const double inner=Bell(manhattan-r*.62,.38+width*.2)*Smooth(u*3);
                w=decay*std::max({pressCore,band*(.32+.68*corners),inner*.42*(1-corners)});
                beam=Mix(palette[1],palette[2],corners);break;
            }
            case TwinComets: {
                const auto offset=DirectionOffset(dx,dy,press_direction==PressOriginal?direction:press_direction);
                const double along=offset.along;
                if(omni||cardinal) {
                    const double axis=omni?d:along;
                    const double lag=head-axis;
                    const double secondLag=head*.58-axis;
                    const double first=lag>=-.4&&lag<tail?Sat(1-std::abs(lag)/tail):0;
                    const double second=secondLag>=-.4&&secondLag<tail?Sat(1-std::abs(secondLag)/tail):0;
                    w=decay*std::max(pressCore,(omni?1.0:Bell(offset.side,.52))*std::max(first,second*.78));
                    beam=Mix(palette[1],palette[2],second/(.0001+first+second));
                } else {
                    const double lag=head-std::abs(along);
                    const double trail=lag>=-.4&&lag<tail?Sat(1-std::abs(lag)/tail):0;
                    w=decay*std::max(pressCore,Bell(offset.side,.52)*trail);
                    beam=along>=0?palette[1]:palette[2];
                }
                break;
            }
            case KeyBloom: {
                const double petals=.10+.90*std::pow(.5+.5*std::cos(theta*5-a*(1.0+s*.4)),3);
                const double radius=.4+u*4.2;
                w=decay*std::max(pressCore,Bell(d-radius,.60+u*.55)*petals);
                beam=Mix(palette[1],palette[2],petals);break;
            }
            case KeyHold:
                w=i==j?(held[j]?1:std::pow(decay,.6+.12*s)):0;break;
            case DiagonalStreak: {
                const double sign=(direction==0||direction==2)?-1:1;
                auto streak=[&](double along,double across) {
                    const double lag=head-along;
                    return Bell(across,.53)*(lag>=-.4&&lag<tail?Sat(1-std::abs(lag)/tail):0);
                };
                if(cardinal) {
                    const double plus=streak((travel+side)*.7071,(travel-side)*.7071);
                    const double minus=streak((travel-side)*.7071,(travel+side)*.7071);
                    w=decay*std::max({pressCore,plus,minus});
                    beam=Mix(palette[1],palette[2],minus/(.0001+plus+minus));
                } else if(omni) {
                    const double a1=streak(std::abs(dx+dy)*.7071,(dx-dy)*.7071);
                    const double a2=streak(std::abs(dx-dy)*.7071,(dx+dy)*.7071);
                    w=decay*std::max({pressCore,a1,a2});
                    beam=Mix(palette[1],palette[2],a2/(.0001+a1+a2));
                } else {
                    const double along=sign*(dx+dy)*.7071,cross=(dx-dy)*.7071,lag=head-along;
                    w=decay*std::max(pressCore,streak(along,cross));
                    beam=Mix(palette[1],palette[2],Bell(lag,.45));
                }
                break;
            }
            case RainCascade: {
                const double droplet=a*(3.2+.65*s);
                double g=omni?Bell(d-droplet,.65)*arms:Bell(dropSide,.32)*Bell(dropAlong-droplet,.65);
                const double trail1=omni?Bell(d-droplet+1.2,.6)*(.25+.75*std::abs(std::sin(theta*4))):Bell(std::abs(dropSide)-1,.31)*Bell(dropAlong-droplet+1.2,.6);
                const double trail2=omni?Bell(d-droplet+2.1,.55)*arms:Bell(std::abs(dropSide)-2,.30)*Bell(dropAlong-droplet+2.1,.55);
                g=std::max(g,.72*trail1*Smooth(u*4));
                g=std::max(g,.40*trail2*Smooth(u*3));
                w=decay*std::max(pressCore,g);
                beam=Mix(palette[1],palette[2],g);break;
            }
            case OrbitingSparks: {
                double g=0;
                for(int n=0;n<3;++n){
                    const double ang=Tau*n/3+a*(2.8+.28*s);
                    const double rr=.55+u*3.2;
                    g=std::max(g,Bell(std::hypot(dx-rr*std::cos(ang),dy-rr*std::sin(ang)),.50));
                }
                w=decay*std::max(pressCore,g);beam=Mix(palette[1],palette[2],g*.85);break;
            }
            case Fireworks: {
                double g=0;
                for(int n=0;n<6;++n){
                    const double ang=Tau*n/6+Random01(static_cast<uint32_t>(j))*Tau;
                    const double rr=r*.8;
                    g=std::max(g,Bell(std::hypot(dx-rr*std::cos(ang),dy-rr*std::sin(ang)),.56+u*.15));
                }
                w=decay*std::max(pressCore,g);beam=Mix(palette[1],palette[2],g);break;
            }
            case MagneticField: {
                const double field=std::pow(std::abs(std::cos(2*theta+.8*d-a*(1.7+.12*s))),3);
                w=decay*std::max(pressCore,Bell(d-r*.55,2.1)*field);
                beam=Mix(palette[1],palette[2],field);break;
            }
            case PulseGrid: {
                const int ix=static_cast<int>(std::lround(p.x)),iy=static_cast<int>(std::lround(p.y));
                const double grid=((ix+iy)&1)?u*.65:1-u*.45;
                w=decay*std::max(pressCore,Bell(d-r*.65,wide*1.25)*grid);
                beam=((ix+iy)&1)?palette[2]:palette[1];break;
            }
            case ReactiveSand: {
                double g=0;
                for(int n=0;n<5;++n){
                    const double rnd=Random01(static_cast<uint32_t>(j*23+n));
                    const double drift=(rnd-.5)*u*(5.8+n*.5);
                    const double fall=u*u*(2.5+s*.35+n*.6)+n*.26;
                    if(omni) {
                        const double ang=Tau*rnd+n*.75;
                        g=std::max(g,Bell(std::hypot(dx-fall*std::cos(ang),dy-fall*std::sin(ang)),.4+n*.075));
                    } else g=std::max(g,Bell(std::hypot(dropSide-drift,dropAlong-fall),.4+n*.075));
                }
                w=decay*std::max(pressCore,g);beam=Mix(palette[1],palette[2],g*.7);break;
            }
            case ReactiveZen:
                w=decay*(.28+.58*Bell(d,6.0+u*2.0));
                beam=Mix(palette[1],palette[2],Bell(d,1.6)*(.65+.35*std::sin(Tau*phase*.2)));break;
            case ReactiveWaveform: {
                const double axis=omni?d:(cardinal?travel:std::abs(dx));
                if(omni) {
                    const double wave=1.6*std::sin(theta*4-a*(2+s*.4));
                    w=decay*std::max(pressCore,Bell(d-head-wave,.70));
                    beam=Mix(palette[1],palette[2],Bell(d-head-wave,.24));
                } else {
                    const double wave=1.6*std::sin((axis-a*(2+s*.4))*1.3);
                    w=decay*std::max(pressCore,Bell(side-wave,.55)*Bell(axis-head,2.0));
                    beam=Mix(palette[1],palette[2],Bell(side-wave,.22));
                }break;
            }
            default:break;
        }
        w*=DirectionSector(dx,dy,press_direction);
        if(w>best){best=w; out=Mix(base,beam,w);}
    }
    return out;
}
}
