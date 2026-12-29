// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3Protocol.h"
#include <algorithm>
#include <chrono>
#include <cmath>
namespace k99v3 {
class IdleFade {
public:
    using Clock=std::chrono::steady_clock;
    using Time=Clock::time_point;
    void Configure(unsigned timeout_s,unsigned fade_ms,Time now) {
        timeout_=std::chrono::seconds(std::min(timeout_s,3600u));
        fade_=std::chrono::milliseconds(std::clamp(fade_ms,200u,5000u));
        Touch(now);
    }
    bool Enabled() const { return timeout_.count()!=0; }
    void Touch(Time now) { last_=now; }
    unsigned Brightness(Time now) const {
        if(!Enabled()||now<=last_+timeout_)return 100;
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-last_-timeout_).count();
        double v=std::clamp(double(ms)/fade_.count(),0.0,1.0);
        return static_cast<unsigned>(std::lround(100*(1-v*v*(3-2*v))));
    }
    bool CanReleaseStream(bool enabled,bool input_seen,Time now) const {
        // Never stop the verified keepalive until a known key input starts an actual idle period.
        return enabled && input_seen && Enabled() && Brightness(now)==0;
    }
    Frame Apply(Frame raw,Time now) const {
        const unsigned p=Brightness(now);
        for(auto& c:raw)c=static_cast<uint8_t>((unsigned(c)*p+50)/100);
        return raw;
    }
private:
    Time last_{};
    std::chrono::seconds timeout_{0};
    std::chrono::milliseconds fade_{1000};
};
}
