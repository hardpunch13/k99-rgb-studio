// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <hidapi.h>
#include "RGBController.h"
#include "MCHOSEK99V3Protocol.h"
#include "MCHOSEK99V3Reactive.h"
#include "MCHOSEK99V3Effects.h"
#include "MCHOSEK99V3InputMap.h"
#include "MCHOSEK99V3Zones.h"
#include "MCHOSEK99V3Transport.h"
#include "MCHOSEK99V3CompositorSettings.h"
#include "MCHOSEK99V3Idle.h"
#ifdef __APPLE__
#include <IOKit/hid/IOHIDManager.h>
#endif

class RGBController_MCHOSEK99V3 final : public RGBController
{
public:
    RGBController_MCHOSEK99V3(hid_device* device, const std::string& path, unsigned pid);
    ~RGBController_MCHOSEK99V3() override;
    int StudioModeId(unsigned mode_index) {
        std::shared_lock<std::shared_mutex> lock(AccessMutex);
        return mode_index < modes.size() ? modes[mode_index].value : -1;
    }
    // Temporary host-key lighting mute; never touches saved profiles/native zones.
    void SetHostLightsOff(bool off);
    bool HostLightsOff();
    // Explicit UI-only operations. Never called by profile load or animation.
    bool ReadNativeZones(k99v3::NativeSnapshot& result, std::string& error);
    bool ApplyNativeZone(const k99v3::NativeSnapshot& expected, k99v3::NativeZone zone,
                         const k99v3::NativeSettings& settings, k99v3::NativeSnapshot& result, std::string& error);
private:
    void DeviceUpdateLEDs() override;
    void DeviceUpdateZoneLEDs(int) override { DeviceUpdateLEDs(); }
    void DeviceUpdateSingleLED(int) override { DeviceUpdateLEDs(); }
    bool ReadNativeLocked(k99v3::NativeSnapshot& result, std::string& error);
    bool NativeExchangeLocked(unsigned command, unsigned offset, unsigned size,
                              const uint8_t* data, std::vector<uint8_t>& response);
    // Main keyboard modes are volatile; native zones use explicit Apply only.
    void DeviceUpdateMode() override;
    void DeviceSaveMode() override {}
    void SendFrameLocked(const k99v3::Frame& frame);
    void RefreshLoop();
    bool ReopenLocked();
    void HandleInput(unsigned page,unsigned raw,bool pressed);
    void SetEffectLocked();
    void DeviceUpdateDeviceSpecificConfiguration() override;
#ifdef __APPLE__
    static void InputValue(void* context, IOReturn result, void*, IOHIDValueRef value);
    IOHIDManagerRef OpenInputManager();
#endif
    bool host_active_ = false, reactive_active_ = false, input_seen_ = false;
    int host_mode_ = 0;
    k99v3::Effects effects_;
    k99v3::Json press_directions_=k99v3::Json::object();
    k99v3::PhysicalLayout physical_layout_=k99v3::PhysicalLayout::Mac;
    unsigned last_consumer_usage_=0;
    k99v3::Reactive reactive_;
    k99v3::Compositor composer_;
    k99v3::IdleFade idle_;
    bool composer_enabled_=false;
    bool host_lights_off_=false;
    bool reconnect_enabled_=true;
    bool idle_release_stream_=false;
    unsigned idle_timeout_=0,idle_fade_ms_=1000;
    k99v3::Frame direct_frame_{};
    std::string path_;

    hid_device* device_;
    const unsigned pid_;
    k99v3::Frame current_{};
    std::mutex transport_;
    std::condition_variable cv_;
    std::thread refresh_;
    std::chrono::steady_clock::time_point last_send_{};
    unsigned report_delay_ms_ = 10;
    bool active_ = false, stop_ = false, failed_ = false;
};
