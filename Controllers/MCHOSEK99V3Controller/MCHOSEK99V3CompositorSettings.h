// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Compositor.h"
#include <nlohmann/json.hpp>
namespace k99v3 {
using Json=nlohmann::json;
inline unsigned Bounded(const Json& j,const char* key,unsigned d,unsigned lo,unsigned hi) {
    if(!j.is_object()||!j.contains(key)||!j[key].is_number_integer())return d;
    try {
        if(j[key].is_number_unsigned()) return static_cast<unsigned>(std::clamp(j[key].get<uint64_t>(),uint64_t(lo),uint64_t(hi)));
        auto v=j[key].get<int64_t>();return static_cast<unsigned>(std::clamp(v,int64_t(lo),int64_t(hi)));
    } catch(...) {return d;}
}
inline bool Bool(const Json& j,const char* key,bool d=false) {
    return j.is_object()&&j.contains(key)&&j[key].is_boolean()?j[key].get<bool>():d;
}
// Device-specific overrides avoid changing OpenRGB's exact profile-matched flags.
// Unknown fields, malformed values and unsupported modes are ignored.
inline unsigned StrictPressDirection(const Json& value) {
    if(!value.is_number_integer())return PressOriginal;
    if(value.is_number_unsigned()) {
        const auto n=value.get<uint64_t>();
        return n<=PressOmni?static_cast<unsigned>(n):PressOriginal;
    }
    const auto n=value.get<int64_t>();
    return n>=0&&n<=PressOmni?static_cast<unsigned>(n):PressOriginal;
}
inline Json NormalizePressDirections(const Json& value) {
    Json map=Json::object();
    if(!value.is_object())return map;
    for(int id=RippleBurst;id<=ReactiveWaveform;++id) {
        if(!SupportsPressDirection(id))continue;
        const auto key=std::to_string(id);
        if(!value.contains(key))continue;
        const auto d=StrictPressDirection(value[key]);
        if(d!=PressOriginal)map[key]=d;
    }
    return map;
}
inline unsigned ReadPressDirection(const Json& map,int mode) {
    if(!SupportsPressDirection(mode)||!map.is_object())return PressOriginal;
    const auto key=std::to_string(mode);
    return map.contains(key)?StrictPressDirection(map[key]):PressOriginal;
}
inline Json SetPressDirection(const Json& map,int mode,unsigned direction) {
    auto result=NormalizePressDirections(map);
    if(!SupportsPressDirection(mode))return result;
    const auto key=std::to_string(mode);
    if(direction<=PressOmni)result[key]=direction;else result.erase(key);
    return result;
}
inline Json EncodeLayer(const LayerSettings& l) {
    return {{"kind",l.kind},{"speed",l.speed},{"direction",l.direction},{"trail_ms",l.trail_ms},{"tail_cells",l.tail_cells},{"ripple_width",l.ripple_width},{"palette",l.palette},{"press_direction",l.press_direction}};
}
inline LayerSettings DecodeLayer(const Json& j, LayerSettings d) {
    d.kind=static_cast<int>(Bounded(j,"kind",d.kind,0,65535)); d.speed=Bounded(j,"speed",d.speed,1,10);
    d.direction=Bounded(j,"direction",d.direction,0,3);
    if(j.is_object()&&j.contains("press_direction"))d.press_direction=StrictPressDirection(j["press_direction"]);
    d.trail_ms=Bounded(j,"trail_ms",d.trail_ms,250,3000);
    d.tail_cells=Bounded(j,"tail_cells",d.tail_cells,1,8); d.ripple_width=Bounded(j,"ripple_width",d.ripple_width,1,4);
    if(j.is_object()&&j.contains("palette")&&j["palette"].is_array()&&j["palette"].size()==3) {
        auto palette=d.palette;bool ok=true;
        for(unsigned i=0;i<3;i++) {
            const auto& c=j["palette"][i];if(!c.is_array()||c.size()!=3){ok=false;break;}
            for(unsigned k=0;k<3;k++) {
                if(!c[k].is_number_integer()){ok=false;break;}
                if(c[k].is_number_unsigned()) {auto n=c[k].get<uint64_t>();if(n>255){ok=false;break;}palette[i][k]=static_cast<uint8_t>(n);}
                else {auto n=c[k].get<int64_t>();if(n<0||n>255){ok=false;break;}palette[i][k]=static_cast<uint8_t>(n);}
            }
        }
        if(ok)d.palette=palette;
    }
    return d;
}
inline Json EncodeCompositor(const CompositorSettings& c) {
    return {{"background",EncodeLayer(c.background)},{"foreground",EncodeLayer(c.foreground)},{"blend",c.blend},{"brightness",c.brightness},{"auto_complement",c.auto_complement}};
}
inline CompositorSettings DecodeCompositor(const Json& j) {
    CompositorSettings c;
    if(j.is_object()){
        if(j.contains("background"))c.background=DecodeLayer(j["background"],c.background);
        if(j.contains("foreground"))c.foreground=DecodeLayer(j["foreground"],c.foreground);
    }
    c.blend=Bounded(j,"blend",100,0,100);c.brightness=Bounded(j,"brightness",100,0,100);
    c.auto_complement=Bool(j,"auto_complement");
    return NormalizeCompositor(c);
}
}
