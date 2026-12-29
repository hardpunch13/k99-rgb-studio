// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cwchar>
#include <cstdint>
namespace k99v3 {
constexpr uint16_t Vendor=0x3837, WiredPID=0x2020, WirelessPID=0x3033;
inline const wchar_t* Product(unsigned pid) {
    return pid==WiredPID ? L"MCHOSE K99 V3" :
           pid==WirelessPID ? L"MCHOSE K99 V3 2.4G" : nullptr;
}
inline bool MatchProduct(unsigned vid,unsigned pid,const wchar_t* product) {
    const auto expected=Product(pid);
    return vid==Vendor && expected && product && std::wcscmp(expected,product)==0;
}
inline bool MatchConfig(unsigned vid,unsigned pid,const wchar_t* product,unsigned page,unsigned usage) {
    return MatchProduct(vid,pid,product) && page==1 && usage==0;
}
inline unsigned ReportDelay(unsigned pid,unsigned requested) {
    // RF default is deliberately conservative; USB's existing experiment stays unchanged.
    const unsigned min=pid==WirelessPID ? 10u : 5u;
    return requested<min ? min : requested>20u ? 20u : requested;
}
}
