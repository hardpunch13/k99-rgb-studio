// SPDX-License-Identifier: GPL-2.0-or-later
#include <hidapi.h>
#include "DetectionManager.h"
#include "RGBController_MCHOSEK99V3.h"
#include "MCHOSEK99V3Transport.h"

static DetectedControllers DetectMCHOSEK99V3(hid_device_info* info, const std::string&)
{
    DetectedControllers result;
    if (!info || !k99v3::MatchConfig(info->vendor_id,info->product_id,info->product_string,
                                     info->usage_page,info->usage) || !info->path) return result;
    // Never drive the same keyboard over both transports. Prefer the
    // wired configuration collection if both paths are present.
    if(info->product_id==k99v3::WirelessPID) {
        auto* list=hid_enumerate(k99v3::Vendor,k99v3::WiredPID);
        bool wired=false;
        for(auto* item=list;item;item=item->next)
            if(k99v3::MatchConfig(item->vendor_id,item->product_id,item->product_string,item->usage_page,item->usage))
                wired=true;
        hid_free_enumeration(list);
        if(wired) return result;
    }
    hid_device* dev=hid_open_path(info->path);
    if(dev) result.push_back(new RGBController_MCHOSEK99V3(dev,info->path,info->product_id));
    return result;
}
REGISTER_HID_DETECTOR_PU("MCHOSE K99 V3 (wired)", DetectMCHOSEK99V3, 0x3837, 0x2020, 0x0001, 0x0000);
REGISTER_HID_DETECTOR_PU("MCHOSE K99 V3 (2.4 GHz)", DetectMCHOSEK99V3, 0x3837, 0x3033, 0x0001, 0x0000);
