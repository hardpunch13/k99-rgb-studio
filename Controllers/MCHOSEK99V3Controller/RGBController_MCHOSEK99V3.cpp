// SPDX-License-Identifier: GPL-2.0-or-later
#include "RGBController_MCHOSEK99V3.h"
#include "MCHOSEK99V3Layout.h"
#include "LogManager.h"
#include <chrono>
#if defined(_WIN32) || defined(__linux__)
#include "MCHOSEK99V3PortableInput.h"
#endif

RGBController_MCHOSEK99V3::RGBController_MCHOSEK99V3(hid_device* device, const std::string& path, unsigned pid)
    : path_(path), device_(device), pid_(pid)
{
    name = "MCHOSE K99 V3";
    vendor = "MCHOSE";
    description = pid_==k99v3::WirelessPID ? "K99 V3 RGB Studio | 2.4 GHz GLW; host-rendered effects" : "K99 V3 RGB Studio | Wired GLW; host-rendered effects";
    location = "HID: " + path;
    type = DEVICE_TYPE_KEYBOARD;
    flags |= CONTROLLER_FLAG_RESET_BEFORE_UPDATE;

    mode direct;
    direct.name = "Direct";
    direct.value = 0xDD;
    direct.flags = MODE_FLAG_HAS_PER_LED_COLOR | MODE_FLAG_HAS_BRIGHTNESS;
    direct.brightness_min=0; direct.brightness_max=100; direct.brightness=100;
    direct.color_mode = MODE_COLORS_PER_LED;
    modes.push_back(direct);
    // Host-only mode. No new firmware commands are used.
    mode reactive;
    reactive.name = "Dual Color Reactive (Mac)";
    reactive.value = 0x100;
    reactive.flags = MODE_FLAG_HAS_MODE_SPECIFIC_COLOR | MODE_FLAG_HAS_SPEED | MODE_FLAG_HAS_BRIGHTNESS;
    reactive.brightness_min=0; reactive.brightness_max=100; reactive.brightness=100;
    reactive.color_mode = MODE_COLORS_MODE_SPECIFIC;
    reactive.colors_min = reactive.colors_max = 2;
    reactive.colors = {ToRGBColor(100,30,190),ToRGBColor(255,190,40)};
    reactive.speed_min=1; reactive.speed_max=10; reactive.speed=5;
    modes.push_back(reactive);

    auto addMode=[&](const char* title,int id,const std::vector<RGBColor>& palette,bool motion,bool direction){
        mode m;
        m.name=title; m.value=id; m.flags=MODE_FLAG_HAS_BRIGHTNESS;
        m.brightness_min=0; m.brightness_max=100; m.brightness=100;
        if(palette.size()) {
            m.flags|=MODE_FLAG_HAS_MODE_SPECIFIC_COLOR;
            m.color_mode=MODE_COLORS_MODE_SPECIFIC;
            m.colors=palette; m.colors_min=m.colors_max=static_cast<unsigned>(palette.size());
        } else m.color_mode=MODE_COLORS_NONE;
        if(motion) {m.flags|=MODE_FLAG_HAS_SPEED; m.speed_min=1; m.speed_max=10; m.speed=5;}
        if(direction) { m.flags|=MODE_FLAG_HAS_DIRECTION_LR|MODE_FLAG_HAS_DIRECTION_UD; m.direction=MODE_DIRECTION_RIGHT; }
        modes.push_back(m);
    };
    const RGBColor purple=ToRGBColor(100,30,190), cyan=ToRGBColor(22,150,210), gold=ToRGBColor(255,190,40);
    addMode("Static Glow",k99v3::StaticGlow,{purple},false,false);
    addMode("Breathing",k99v3::Breathing,{ToRGBColor(10,2,24),purple},true,false);
    addMode("Spectrum Cycle",k99v3::SpectrumCycle,{},true,false);
    addMode("Spectrum Wave",k99v3::SpectrumWave,{},true,true);
    addMode("Gradient Flow",k99v3::GradientFlow,{purple,cyan},true,true);
    addMode("Gradient Reactive - Auto Complement",k99v3::GradientReactive,{purple,cyan},true,true);
    addMode("Ripple Burst",k99v3::RippleBurst,{purple,gold},true,false);
    addMode("Key Comet Trail",k99v3::KeyComet,{purple,gold},true,true);
    addMode("Living Aurora",k99v3::LivingAurora,{ToRGBColor(70,12,135),cyan,gold},true,false);
    addMode("Matrix Rain",k99v3::MatrixRain,{ToRGBColor(12,2,30),ToRGBColor(160,70,255)},true,true);
    modes.back().flags &= ~MODE_FLAG_HAS_DIRECTION_LR;
    modes.back().direction=MODE_DIRECTION_DOWN;
    addMode("Starfield",k99v3::Starfield,{ToRGBColor(20,5,45),ToRGBColor(190,130,255)},true,false);

    for(const auto& spec:k99v3::ExtraModes) {
        std::vector<RGBColor> cols;
        for(unsigned n=0;n<spec.colors;++n) {
            const auto c=spec.palette[n];
            cols.push_back(ToRGBColor(c[0],c[1],c[2]));
        }
        addMode(spec.name,spec.id,cols,true,spec.direction||spec.id==k99v3::MatrixReactive);
        if(spec.id==k99v3::MatrixReactive) {
            modes.back().flags &= ~MODE_FLAG_HAS_DIRECTION_LR;
            modes.back().direction=MODE_DIRECTION_DOWN;
        }
    }

    flags |= CONTROLLER_FLAG_MANUALLY_CONFIGURABLE_DEVICE_SPECIFIC;
    nlohmann::json cfg;
    auto setting=[&](const char* key,const char* label,int min,int max,int value,int order,const char* desc){
        cfg["schema"][key]={{"title",label},{"type","integer"},{"minimum",min},{"maximum",max},{"default",value},{"order",order},{"description",desc}};
        cfg["configuration"][key]=value;
    };
    setting("trail_ms","Reactive trail duration (ms)",250,3000,800,0,"Gradient Reactive, Ripple, Key Comet and Living Aurora. Dual Color Reactive keeps its original Speed control.");
    setting("tail_cells","Comet / rain tail length (keys)",1,8,4,1,"Number of keys in the moving trail.");
    setting("ripple_width","Ripple width (keys)",1,4,1,2,"Width of the travelling ring.");
    if(pid_==k99v3::WirelessPID) {
        report_delay_ms_=12;
        setting("report_delay_ms","Wireless report delay (ms)",10,20,12,3,"12 ms initial RF pacing; increase if animations glitch. Disconnect USB data cable when using receiver.");
    } else setting("report_delay_ms","RGB report delay (ms; 10 safe, 5 experimental)",5,10,10,3,"10 ms is the hardware-tested default. Lower values can improve animation refresh; restore 10 if updates glitch.");
    cfg["schema"]["physical_layout"]={{"title","Physical keyboard mode (LED mapping)"},{"type","string"},{"enum",{"Mac","Windows"}},{"default","Mac"},{"order",4},{"description","Match this setting to the keyboard hardware OS mode. Only changes which LED responds; no key remapping."}};
#ifdef __APPLE__
    cfg["configuration"]["physical_layout"]="Mac";
#else
    cfg["schema"]["physical_layout"]["default"]="Windows";
    cfg["configuration"]["physical_layout"]="Windows";
    physical_layout_=k99v3::PhysicalLayout::Windows;
#endif
    setting("idle_timeout_s","Idle dimming after (seconds; 0 = off)",0,3600,0,5,"Keyboard-only inactivity timer. Fades main keys, not firmware status or ambient LEDs. Requires Input Monitoring on Mac.");
    setting("idle_fade_ms","Idle fade duration (ms)",200,5000,1000,6,"Fade to black after the idle timeout; a key press restores brightness.");
    setting("idle_release_stream","Idle: allow hardware sleep (experimental; 0 = off)",0,1,0,8,"When main LEDs are fully dark, pause RGB traffic so the native sleep timer may turn off the other zones. Set the hardware timer in M HUB once; actual sleep/wake behavior needs hardware verification. No profile writes.");
    cfg["schema"]["composer_enabled"]={{"title","Layered composer (use Composer button)"} ,{"type","bool"},{"visible",false}};
    cfg["configuration"]["composer_enabled"]=false;
    cfg["schema"]["composer_settings"]={{"title","Layered composer parameters"},{"type","object"},{"visible",false}};
    cfg["configuration"]["composer_settings"]=k99v3::EncodeCompositor(k99v3::CompositorSettings{});
    cfg["schema"]["press_directions"]={{"title","Per-effect reactive directions"},{"type","object"},{"visible",false}};
    cfg["configuration"]["press_directions"]=k99v3::Json::object();
    cfg["schema"]["reconnect_enabled"]={{"title","Reconnect automatically (same transport)"},{"type","bool"},{"default",true},{"order",7}};
    cfg["configuration"]["reconnect_enabled"]=true;
    configuration=cfg.dump();

    zones.resize(1);
    zone& z = zones[0];
    z.name = ZONE_EN_KEYBOARD;
    z.type = ZONE_TYPE_MATRIX;
    z.leds_min = z.leds_max = z.leds_count = k99v3::KeyCount;
    z.matrix_map.Set(k99v3::kMapHeight,k99v3::kMapWidth,k99v3::KeyMatrix);
    for (std::size_t k=0;k<k99v3::KeyCount;++k) {
        led l;
        l.name = k99v3::KeyNames[k];
        l.value = static_cast<unsigned int>(k);
        leds.push_back(l);
    }
    SetupColors();
    refresh_ = std::thread(&RGBController_MCHOSEK99V3::RefreshLoop,this);
}

RGBController_MCHOSEK99V3::~RGBController_MCHOSEK99V3()
{
    Shutdown();
    {
        std::lock_guard<std::mutex> lock(transport_);
        stop_ = true;
    }
    cv_.notify_all();
    if (refresh_.joinable()) refresh_.join();
    if(device_)hid_close(device_);
}

void RGBController_MCHOSEK99V3::SendFrameLocked(const k99v3::Frame& frame)
{
    if (failed_ || stop_ || !device_) return;
    for (unsigned offset : k99v3::Offsets) {
        const auto report = k99v3::Packet(frame, offset);
        // Same 64-byte vendor payload + report ID 0 as the verified WebHID test.
        if (hid_write(device_,report.data(),report.size()) != static_cast<int>(report.size())) {
            failed_=true;
            LOG_WARNING("[MCHOSE K99 V3] HID disconnected; pausing frame updates");
            return;
        }
        // Default to the experimentally tested pace. If the owner selects a lower delay,
        // use it only for the existing volatile RGB reports. Drain replies on this
        // configuration collection (not the keyboard input collection).
        std::this_thread::sleep_for(std::chrono::milliseconds(report_delay_ms_));
        unsigned char reply[64];
        for (int n=0;n<8;++n) {
            if (hid_read_timeout(device_,reply,sizeof(reply),0)<=0) break;
        }
    }
    last_send_=std::chrono::steady_clock::now();
}

void RGBController_MCHOSEK99V3::DeviceUpdateMode()
{
    DeviceUpdateLEDs();
}

void RGBController_MCHOSEK99V3::SetEffectLocked()
{
    const auto& m=modes[active_mode];
    const auto now=k99v3::Reactive::Clock::now();
    idle_.Touch(now);
    if(!host_active_||host_mode_!=m.value) {
        reactive_.Clear(); effects_.Reset(now); input_seen_=false; last_consumer_usage_=0;
    }
    host_active_=true;
    host_mode_=m.value;
    reactive_active_=k99v3::NeedsInput(host_mode_);
    if(host_mode_==k99v3::DualReactive) {
        if(m.colors.size()>=2) {
            reactive_.base={static_cast<uint8_t>(RGBGetRValue(m.colors[0])),static_cast<uint8_t>(RGBGetGValue(m.colors[0])),static_cast<uint8_t>(RGBGetBValue(m.colors[0]))};
            reactive_.accent={static_cast<uint8_t>(RGBGetRValue(m.colors[1])),static_cast<uint8_t>(RGBGetGValue(m.colors[1])),static_cast<uint8_t>(RGBGetBValue(m.colors[1]))};
        }
        reactive_.brightness=std::min(m.brightness,100u);
        reactive_.duration=std::chrono::milliseconds(1300-100*std::clamp(m.speed,1u,10u));
    } else {
        effects_.kind=host_mode_;
        effects_.brightness=std::min(m.brightness,100u);
        effects_.speed=std::clamp(m.speed,1u,10u);
        effects_.direction=m.direction;
        effects_.press_direction=k99v3::ReadPressDirection(press_directions_,host_mode_);
        for(std::size_t i=0;i<effects_.palette.size()&&i<m.colors.size();++i) {
            auto c=m.colors[i];
            effects_.palette[i]={static_cast<uint8_t>(RGBGetRValue(c)),static_cast<uint8_t>(RGBGetGValue(c)),static_cast<uint8_t>(RGBGetBValue(c))};
        }
    }
    active_=true;
    cv_.notify_all();
}

void RGBController_MCHOSEK99V3::DeviceUpdateDeviceSpecificConfiguration()
{
    // Called with RGBController's access lock held. Do not call its public getter.
    const auto doc=nlohmann::json::parse(configuration,nullptr,false);
    if(doc.is_discarded()||!doc.contains("configuration")||!doc["configuration"].is_object()) return;
    const auto& c=doc["configuration"];
    auto readInt=[&](const char* key,int fallback,int lo,int hi){
        if(!c.contains(key)||!c[key].is_number_integer()) return fallback;
        try { return std::clamp(c[key].get<int>(),lo,hi); }
        catch(...) {return fallback;}
    };
    std::lock_guard<std::mutex> lock(transport_);
    press_directions_=c.contains("press_directions")?k99v3::NormalizePressDirections(c["press_directions"]):k99v3::Json::object();
    effects_.press_direction=k99v3::ReadPressDirection(press_directions_,host_mode_);
    effects_.trail_ms=readInt("trail_ms",800,250,3000);
    effects_.tail_cells=readInt("tail_cells",4,1,8);
    effects_.ripple_width=readInt("ripple_width",1,1,4);
    report_delay_ms_=pid_==k99v3::WirelessPID
        ? k99v3::ReportDelay(pid_,static_cast<unsigned>(readInt("report_delay_ms",12,10,20)))
        : static_cast<unsigned>(readInt("report_delay_ms",10,5,10));
    auto layout=k99v3::PhysicalLayout::Mac;
    if(c.contains("physical_layout")&&c["physical_layout"].is_string()&&c["physical_layout"]=="Windows")
        layout=k99v3::PhysicalLayout::Windows;
    if(layout!=physical_layout_) { physical_layout_=layout; last_consumer_usage_=0; reactive_.Clear(); effects_.Reset(k99v3::Reactive::Clock::now()); composer_.Reset(k99v3::Reactive::Clock::now()); }
    const auto now=k99v3::Reactive::Clock::now();
    const auto timeout=k99v3::Bounded(c,"idle_timeout_s",0,0,3600), fade=k99v3::Bounded(c,"idle_fade_ms",1000,200,5000);
    if(timeout!=idle_timeout_||fade!=idle_fade_ms_) {
        idle_timeout_=timeout; idle_fade_ms_=fade; idle_.Configure(timeout,fade,now);
    }
    const bool was_composer=composer_enabled_;
    composer_enabled_=k99v3::Bool(c,"composer_enabled");
    if(c.contains("composer_settings"))composer_.Configure(k99v3::DecodeCompositor(c["composer_settings"]),now);
    if(composer_enabled_!=was_composer){composer_.Reset(now);last_consumer_usage_=0;idle_.Touch(now);active_=true;}
    reconnect_enabled_=k99v3::Bool(c,"reconnect_enabled",true);
    idle_release_stream_=readInt("idle_release_stream",0,0,1)==1;
    cv_.notify_all();
}

#ifdef __APPLE__
// Only this keyboard's standard input collection. Never seize, mutate or
// forward input events; no key text, event log, or saved history.
void RGBController_MCHOSEK99V3::InputValue(void* context, IOReturn result, void*, IOHIDValueRef value)
{
    if(result!=kIOReturnSuccess||!value)return;
    auto element=IOHIDValueGetElement(value);
    if(!element)return;
    const auto page=IOHIDElementGetUsagePage(element);
    if(page!=7&&page!=12)return;
    const auto raw=IOHIDElementGetUsage(element);
    const auto key_state=IOHIDValueGetIntegerValue(value);
    if(page==7&&key_state!=0&&key_state!=1)return;
    auto* self=static_cast<RGBController_MCHOSEK99V3*>(context);
    auto source=IOHIDElementGetDevice(element);
    if(!source) return;
    auto product=IOHIDDeviceGetProperty(source,CFSTR("Product"));
    auto expected=self->pid_==k99v3::WirelessPID ? CFSTR("MCHOSE K99 V3 2.4G") : CFSTR("MCHOSE K99 V3");
    if(!product || CFGetTypeID(product)!=CFStringGetTypeID() || !CFEqual(product,expected)) return;
    self->HandleInput(page,raw,key_state!=0);
}

IOHIDManagerRef RGBController_MCHOSEK99V3::OpenInputManager()
{
    auto manager=IOHIDManagerCreate(kCFAllocatorDefault,kIOHIDOptionsTypeNone);
    if(!manager) return nullptr;
    auto match=CFDictionaryCreateMutable(kCFAllocatorDefault,0,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
    if(!match) { CFRelease(manager); return nullptr; }
    auto setNum=[&](CFStringRef key,int n){
        auto v=CFNumberCreate(kCFAllocatorDefault,kCFNumberIntType,&n);
        if(v) { CFDictionarySetValue(match,key,v); CFRelease(v); }
    };
    setNum(CFSTR("VendorID"),k99v3::Vendor);
    setNum(CFSTR("ProductID"),pid_);
    // macOS hidutil confirms two 1:6 collections for both USB and RF.
    setNum(CFSTR("PrimaryUsagePage"),1);
    setNum(CFSTR("PrimaryUsage"),6);
    CFDictionarySetValue(match,CFSTR("Product"),
        pid_==k99v3::WirelessPID ? CFSTR("MCHOSE K99 V3 2.4G") : CFSTR("MCHOSE K99 V3"));
    if(CFDictionaryGetCount(match)!=5) { CFRelease(match); CFRelease(manager); return nullptr; }
    IOHIDManagerSetDeviceMatching(manager,match);
    CFRelease(match);
    IOHIDManagerRegisterInputValueCallback(manager,&RGBController_MCHOSEK99V3::InputValue,this);
    IOHIDManagerScheduleWithRunLoop(manager,CFRunLoopGetCurrent(),kCFRunLoopDefaultMode);
    if(IOHIDManagerOpen(manager,kIOHIDOptionsTypeNone)!=kIOReturnSuccess) {
        IOHIDManagerUnscheduleFromRunLoop(manager,CFRunLoopGetCurrent(),kCFRunLoopDefaultMode);
        CFRelease(manager);
        LOG_WARNING("[MCHOSE K99 V3] Reactive input unavailable; check macOS Input Monitoring and reselect the mode.");
        return nullptr;
    }
    LOG_INFO("[MCHOSE K99 V3] Reactive input manager opened for selected transport.");
    return manager;
}
#endif

void RGBController_MCHOSEK99V3::HandleInput(unsigned page,unsigned raw,bool pressed)
{
    if(page!=7&&page!=12)return;
    std::lock_guard<std::mutex> lock(transport_);
    if(stop_||failed_||!active_)return;
    if(!composer_enabled_&&!reactive_active_&&!idle_.Enabled())return;
    const auto now=k99v3::Reactive::Clock::now();
    auto release=[&](unsigned usage){
        if(!usage)return;
        if(composer_enabled_)composer_.Release(usage,now);
        else if(reactive_active_&&host_mode_==k99v3::KeyHold)effects_.Release(usage,now);
    };
    if(page==12&&raw==0xFFFFFFFFu) {
        release(last_consumer_usage_);last_consumer_usage_=0;return;
    }
    const auto usage=k99v3::CanonicalUsage(page,raw,physical_layout_);
    if(!usage)return;
    if(!pressed) {
        release(usage);
        if(page==12&&last_consumer_usage_==usage)last_consumer_usage_=0;
        return;
    }
    idle_.Touch(now);
    if(page==12) {
        if(last_consumer_usage_&&last_consumer_usage_!=usage)release(last_consumer_usage_);
        last_consumer_usage_=usage;
    }
    if(!input_seen_) {
        input_seen_=true;
        LOG_INFO("[MCHOSE K99 V3] Reactive input received (no key details logged).");
    }
    if(composer_enabled_)composer_.Press(usage,now);
    else if(reactive_active_) {
        if(host_mode_==k99v3::DualReactive)reactive_.Press(usage,now);
        else effects_.Press(usage,now);
    }
}

bool RGBController_MCHOSEK99V3::ReopenLocked()
{
    // Do not guess an interface. Only the exact PID/name and configuration collection.
    // If more than one candidate exists, do not reconnect automatically.
    if(device_){hid_close(device_);device_=nullptr;}
    auto* list=hid_enumerate(k99v3::Vendor,static_cast<unsigned short>(pid_));
    std::string candidate;
    unsigned matches=0;
    for(auto* item=list;item;item=item->next) {
        if(item->path&&k99v3::MatchConfig(item->vendor_id,item->product_id,item->product_string,item->usage_page,item->usage)) {
            candidate=item->path;++matches;
        }
    }
    if(list)hid_free_enumeration(list);
    if(matches!=1)return false;
    if(pid_==k99v3::WirelessPID) {
        auto* wired=hid_enumerate(k99v3::Vendor,k99v3::WiredPID);
        bool has_wired=false;
        for(auto* item=wired;item;item=item->next)
            if(k99v3::MatchConfig(item->vendor_id,item->product_id,item->product_string,item->usage_page,item->usage))has_wired=true;
        if(wired)hid_free_enumeration(wired);
        if(has_wired)return false;
    }
    auto* reopened=hid_open_path(candidate.c_str());
    if(!reopened)return false;
    device_=reopened;path_=candidate;failed_=false;
    last_send_={};last_consumer_usage_=0;input_seen_=false;
    const auto now=k99v3::Reactive::Clock::now();
    effects_.Reset(now);reactive_.Clear();composer_.Reset(now);idle_.Touch(now);
    LOG_INFO("[MCHOSE K99 V3] Exact RGB configuration interface reconnected");
    return true;
}

bool RGBController_MCHOSEK99V3::HostLightsOff()
{
    std::lock_guard<std::mutex> lock(transport_);
    return host_lights_off_;
}

void RGBController_MCHOSEK99V3::SetHostLightsOff(bool off)
{
    std::lock_guard<std::mutex> lock(transport_);
    if(stop_||host_lights_off_==off)return;
    host_lights_off_=off;
    active_=true;
    if(off&&!failed_) {
        // Blackout is applied after all host effects; keep mode, palette and
        // composer settings intact. This is a volatile RGB frame only.
        current_={};SendFrameLocked(current_);
    } else if(!off) {
        idle_.Touch(k99v3::Reactive::Clock::now());
    }
    cv_.notify_all();
}

void RGBController_MCHOSEK99V3::DeviceUpdateLEDs()
{
    std::lock_guard<std::mutex> lock(transport_);
    if(stop_) return;
    if(active_mode>0&&static_cast<std::size_t>(active_mode)<modes.size()) {
        SetEffectLocked();return;
    }
    host_active_=false;reactive_active_=false;last_consumer_usage_=0;
    reactive_.Clear();effects_.Reset(k99v3::Reactive::Clock::now());
    k99v3::Frame next{};
    for(std::size_t k=0;k<colors.size()&&k<k99v3::KeyCount;++k) {
        RGBColor c=colors[k];
        const auto b=modes[0].brightness;
        k99v3::SetKey(next,k,k99v3::ScaleBrightness(RGBGetRValue(c),b),k99v3::ScaleBrightness(RGBGetGValue(c),b),k99v3::ScaleBrightness(RGBGetBValue(c),b));
    }
    direct_frame_=next;active_=true;idle_.Touch(k99v3::Reactive::Clock::now());
    if(!composer_enabled_) {current_=host_lights_off_?k99v3::Frame{}:next;SendFrameLocked(current_);}
    cv_.notify_all();
}

void RGBController_MCHOSEK99V3::RefreshLoop()
{
    using namespace std::chrono;
    bool attempted=false;
    bool idle_stream_paused=false;
#ifdef __APPLE__
    IOHIDManagerRef manager=nullptr;
    auto closeInput=[&](){
        if(manager) {
            IOHIDManagerUnscheduleFromRunLoop(manager,CFRunLoopGetCurrent(),kCFRunLoopDefaultMode);
            IOHIDManagerClose(manager,kIOHIDOptionsTypeNone);CFRelease(manager);manager=nullptr;
        }
        attempted=false;
    };
#elif defined(_WIN32) || defined(__linux__)
    k99v3::PortableInput input;
    bool opened=false;
    auto closeInput=[&](){input.Close();opened=false;attempted=false;};
#else
    auto closeInput=[&](){attempted=false;};
#endif
    std::unique_lock<std::mutex> lock(transport_);
    while(!stop_) {
        if(failed_) {
            idle_stream_paused=false;
            if(attempted){lock.unlock();closeInput();lock.lock();}
            cv_.wait_for(lock,seconds(2));
            if(stop_)break;
#if !defined(HID_HOTPLUG_ENABLED) || !HID_HOTPLUG_ENABLED
            if(reconnect_enabled_)ReopenLocked();
#endif
            continue;
        }
        if(!active_) {
            idle_stream_paused=false;
            if(attempted){lock.unlock();closeInput();lock.lock();}
            cv_.wait_for(lock,milliseconds(250));continue;
        }
        const bool want_input=composer_enabled_||reactive_active_||idle_.Enabled();
        const bool animated=composer_enabled_||host_active_||idle_.Enabled();
        const unsigned poll_ms=animated?(report_delay_ms_<=7?8u:15u):250u;
        const std::string path=path_;
        lock.unlock();
        if(!want_input&&attempted)closeInput();
        if(want_input&&!attempted) {
            attempted=true;
#ifdef __APPLE__
            manager=OpenInputManager();
#elif defined(_WIN32) || defined(__linux__)
            opened=input.Open(pid_,path);
#endif
        }
        if(want_input) {
#ifdef __APPLE__
            if(manager) {
                auto r=CFRunLoopRunInMode(kCFRunLoopDefaultMode,poll_ms/1000.0,false);
                if(r==kCFRunLoopRunFinished||r==kCFRunLoopRunStopped)std::this_thread::sleep_for(milliseconds(poll_ms));
            } else std::this_thread::sleep_for(milliseconds(poll_ms));
#elif defined(_WIN32) || defined(__linux__)
            if(opened) {
                if(!input.Poll(poll_ms,[this](unsigned page,unsigned usage,bool pressed){HandleInput(page,usage,pressed);})) {
                    closeInput();{std::lock_guard<std::mutex> state(transport_);input_seen_=false;last_consumer_usage_=0;reactive_.Clear();effects_.Reset(steady_clock::now());composer_.Reset(steady_clock::now());}std::this_thread::sleep_for(milliseconds(250));
                }
            } else std::this_thread::sleep_for(milliseconds(poll_ms));
#else
            std::this_thread::sleep_for(milliseconds(poll_ms));
#endif
        } else std::this_thread::sleep_for(milliseconds(poll_ms));
        lock.lock();
        if(stop_||failed_||!active_)continue;
        const auto now=steady_clock::now();
        k99v3::Frame frame{};
        if(host_lights_off_) {
            // No renderer, input event, profile change or Direct update may
            // override the explicit mute. Keep the existing volatile stream.
            idle_stream_paused=false;
            if(frame!=current_||now-last_send_>=milliseconds(250)) {
                current_=frame;SendFrameLocked(current_);
            }
            continue;
        }
        // Optional hardware sleep experiment: transmit one black frame then release the
        // volatile stream. Never write native profile settings on idle or wake.
        if(idle_.CanReleaseStream(idle_release_stream_,input_seen_,now)) {
            if(!idle_stream_paused) {
                current_=frame;SendFrameLocked(current_);idle_stream_paused=!failed_;
            }
            continue;
        }
        const bool waking=idle_stream_paused;
        idle_stream_paused=false;
        // Default retains the hardware-tested keepalive while dark.
        if(!input_seen_||idle_.Brightness(now)>0) {
            frame=composer_enabled_?composer_.Render(now):
                host_active_?(host_mode_==k99v3::DualReactive?reactive_.Render(now):effects_.Render(now)):direct_frame_;
            if(input_seen_)frame=idle_.Apply(frame,now);
        }
        if(waking||frame!=current_||now-last_send_>=milliseconds(250)) {
            current_=frame;SendFrameLocked(current_);
        }
    }
    lock.unlock();closeInput();
}

// GLW profile commands as used by the K99 V3 M HUB SDK: 04 base, 05 config,
// 06 config write. All operations share the existing frame transport mutex.
bool RGBController_MCHOSEK99V3::NativeExchangeLocked(unsigned command,unsigned offset,unsigned size,
                                                       const uint8_t* data,std::vector<uint8_t>& response)
{
    if(failed_||stop_) return false;
    const auto packet=k99v3::NativePacket(command,offset,size,data);
    if(packet[1]!=0x55) return false;
    uint8_t reply[65]{};
    // Drain prior animation ACKs, never consume standard keyboard events.
    for(unsigned i=0;i<32;++i) {
        const int n=hid_read_timeout(device_,reply,sizeof(reply),0);
        if(n<0) return false;
        if(n==0) break;
    }
    if(hid_write(device_,packet.data(),packet.size())!=static_cast<int>(packet.size())) return false;
    auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(pid_==k99v3::WirelessPID ? 1500 : 750);
    while(std::chrono::steady_clock::now()<deadline) {
        const int n=hid_read_timeout(device_,reply,sizeof(reply),30);
        if(n<0) return false;
        if(n>0&&k99v3::NativeReply(reply,static_cast<std::size_t>(n),command,offset,size,response)) {
            if(command==6&&(!data||!std::equal(response.begin(),response.end(),data)))return false;
            return true;
        }
    }
    return false;
}
bool RGBController_MCHOSEK99V3::ReadNativeLocked(k99v3::NativeSnapshot& result,std::string& error)
{
    std::vector<uint8_t> v;
    k99v3::Base base{};
    if(!NativeExchangeLocked(4,0,56,nullptr,v)) {error="No valid base reply. Close M HUB, reconnect keyboard, or use USB. No settings written."; return false;}
    std::copy(v.begin(),v.end(),base.begin());
    const auto profile=k99v3::ActiveProfile(base);
    if(!profile) {error="Unknown profile layout; no settings will be written."; return false;}
    k99v3::NativeSnapshot read{};
    read.profile=*profile;
    const unsigned offset=64*read.profile;
    if(!NativeExchangeLocked(5,offset,56,nullptr,v)) {error="Cannot read current profile."; return false;}
    std::copy(v.begin(),v.end(),read.config.begin());
    if(!NativeExchangeLocked(5,offset+56,8,nullptr,v)) {error="Incomplete profile read."; return false;}
    std::copy(v.begin(),v.end(),read.config.begin()+56);
    if(!NativeExchangeLocked(4,0,56,nullptr,v)) {error="Cannot verify active profile."; return false;}
    std::copy(v.begin(),v.end(),base.begin());
    if(k99v3::ActiveProfile(base)!=profile) {error="Active profile changed. Read again.";return false;}
    if(!k99v3::DecodeZone(read.config,k99v3::NativeZone::Indicator)||
       !k99v3::DecodeZone(read.config,k99v3::NativeZone::Ambient)) {
        error="Unrecognized lighting settings. No writes allowed."; return false;
    }
    result=read; return true;
}
bool RGBController_MCHOSEK99V3::ReadNativeZones(k99v3::NativeSnapshot& result,std::string& error)
{
    std::lock_guard<std::mutex> lock(transport_);
    return ReadNativeLocked(result,error);
}
bool RGBController_MCHOSEK99V3::ApplyNativeZone(const k99v3::NativeSnapshot& expected,k99v3::NativeZone zone,
                                        const k99v3::NativeSettings& settings,k99v3::NativeSnapshot& result,std::string& error)
{
    std::lock_guard<std::mutex> lock(transport_);
    k99v3::NativeSnapshot current;
    // Read again immediately before Apply. Reject concurrent hardware changes.
    if(!ReadNativeLocked(current,error))return false;
    if(current.profile!=expected.profile||current.config!=expected.config) {
        error="Profile changed since opening this dialog. Read from keyboard again.";return false;
    }
    auto desired=current.config;
    if(!k99v3::EncodeZone(desired,zone,settings)){error="Invalid effect settings.";return false;}
    if(desired==current.config){result=current;return true;}
    std::vector<uint8_t> response;
    const unsigned offset=64*current.profile;
    // M HUB's 64-byte FuncConfig writer sends 56 bytes then the final
    // overlapping 56 bytes starting at byte 8. All non-zone bytes preserved.
    const bool first=NativeExchangeLocked(6,offset,56,desired.data(),response);
    const bool second=first&&NativeExchangeLocked(6,offset+8,56,desired.data()+8,response);
    std::this_thread::sleep_for(std::chrono::milliseconds(pid_==k99v3::WirelessPID ? 200 : 100));
    // Always check device state, including missing ACK. Never retry a write.
    k99v3::NativeSnapshot actual;
    std::string read_error;
    if(!ReadNativeLocked(actual,read_error)||actual.profile!=current.profile||actual.config!=desired) {
        error="Apply not verified. Do not retry blindly; read the keyboard settings again. "+read_error;
        return false;
    }
    if(!first||!second) {
        error="Full readback matches, but write acknowledgement was incomplete. Re-read before any further changes.";
        return false;
    }
    result=actual;
    return true;
}
