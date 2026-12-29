// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "MCHOSEK99V3PortableInputMap.h"
#include "MCHOSEK99V3Transport.h"
#include <bitset>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include <chrono>
#include <thread>
#include <cstdint>

#if defined(__linux__)
#include <linux/input.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <fcntl.h>
#include <poll.h>
#include <unistd.h>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <sstream>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <hidsdi.h>
#include <hidpi.h>
#include <cwctype>
#include <array>
#ifdef _MSC_VER
#pragma comment(lib,"setupapi.lib")
#pragma comment(lib,"cfgmgr32.lib")
#pragma comment(lib,"hid.lib")
#pragma comment(lib,"user32.lib")
#endif
#endif

namespace k99v3 {
using InputEmit=std::function<void(unsigned,unsigned,bool)>;

// Ephemeral physical usages only, no timestamps or history. Collapse repeated
// events and duplicate reports across this device's own input collections.
class PortableHeld {
    std::unordered_map<std::uintptr_t,std::bitset<512>> sources_;
    static unsigned Offset(InputUsage u){return u.page==12?256+u.usage:u.usage;}
    bool Any(unsigned bit) const {
        for(const auto& item:sources_) if(item.second.test(bit)) return true;
        return false;
    }
public:
    void Clear() {sources_.clear();}
    void State(std::uintptr_t source,InputUsage u,bool down,const InputEmit& emit) {
        if(!AllowedInputUsage(u)||u.usage>=256) return;
        const auto bit=Offset(u);
        const bool before=Any(bit);
        auto it=sources_.find(source);
        if(down) sources_[source].set(bit);
        else if(it!=sources_.end()) {
            it->second.reset(bit);
            if(it->second.none()) sources_.erase(it);
        }
        const bool after=Any(bit);
        if(before!=after&&emit)emit(u.page,u.usage,after);
    }
};
namespace portable_detail {
#if defined(__linux__)
inline std::string UsbProductName(unsigned pid) {
    return pid==WiredPID?"MCHOSE K99 V3":pid==WirelessPID?"MCHOSE K99 V3 2.4G":"";
}
inline bool ReadLine(const std::filesystem::path& file,std::string& value) {
    std::ifstream in(file);
    if(!std::getline(in,value)||value.size()>256) return false;
    if(!value.empty()&&value.back()=='\r') value.pop_back();
    return true;
}
inline bool SameUsbIdentity(const std::string& vid,const std::string& pidText,const std::string& product,unsigned pid) {
    if(pid!=WiredPID&&pid!=WirelessPID) return false;
    return vid=="3837"&&pidText==(pid==WiredPID?"2020":"3033")&&product==UsbProductName(pid);
}
// Resolve the nearest physical USB node, never an ancestor hub. Each
// selected input endpoint must belong to this exact node, not merely share PID.
inline std::filesystem::path UsbParent(std::filesystem::path node,unsigned pid) {
    namespace fs=std::filesystem;
    std::error_code ec;
    node=fs::canonical(node,ec);
    if(ec||node.empty()) return {};
    while(!node.empty()&&node!=node.root_path()) {
        std::string vid,pidText,name;
        if(fs::exists(node/"idVendor",ec)||fs::exists(node/"idProduct",ec)) {
            if(!ReadLine(node/"idVendor",vid)||!ReadLine(node/"idProduct",pidText)||!ReadLine(node/"product",name))return {};
            return SameUsbIdentity(vid,pidText,name,pid)?node:fs::path{};
        }
        if(ec)return {};
        node=node.parent_path();
    }
    return {};
}
inline bool NumberedName(const std::string& name,const std::string& prefix) {
    if(name.size()<=prefix.size()||name.compare(0,prefix.size(),prefix))return false;
    for(std::size_t n=prefix.size();n<name.size();++n)if(name[n]<'0'||name[n]>'9')return false;
    return true;
}
inline bool DeviceNodeMatches(int fd,const std::filesystem::path& sysnode) {
    struct stat st{};
    if(fstat(fd,&st)!=0||!S_ISCHR(st.st_mode))return false;
    std::string value;
    if(!ReadLine(sysnode/"dev",value))return false;
    std::istringstream parser(value);
    unsigned maj=0,min=0;
    char sep=0,extra=0;
    if(!(parser>>maj>>sep>>min)||sep!=':'||(parser>>extra))return false;
    return maj==major(st.st_rdev)&&min==minor(st.st_rdev);
}
template<std::size_t N> inline bool TestBit(const std::array<unsigned long,N>& bits,unsigned bit) {
    constexpr unsigned width=sizeof(unsigned long)*8;
    return bit/width<N&&(bits[bit/width]&(1UL<<(bit%width)))!=0;
}
inline bool IsKeyboardOrConsumer(int fd) {
    constexpr unsigned width=sizeof(unsigned long)*8;
    std::array<unsigned long,(KEY_MAX+width)/width> bits{};
    if(ioctl(fd,EVIOCGBIT(EV_KEY,sizeof(bits)),bits.data())<0)return false;
    // Do not open/read mouse movement, system-only or vendor endpoints.
    return TestBit(bits,KEY_A)||TestBit(bits,KEY_ENTER)||TestBit(bits,KEY_PLAYPAUSE)||
           TestBit(bits,KEY_VOLUMEUP)||TestBit(bits,KEY_VOLUMEDOWN)||TestBit(bits,KEY_MUTE)||
           TestBit(bits,KEY_BRIGHTNESSUP)||TestBit(bits,KEY_BRIGHTNESSDOWN)||
           TestBit(bits,KEY_NEXTSONG)||TestBit(bits,KEY_PREVIOUSSONG);
}
#endif
#if defined(_WIN32)
inline std::wstring WidePath(const std::string& path) {
    if(path.empty())return {};
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.data(),static_cast<int>(path.size()),nullptr,0);
    if(n<=0||n>32767)return {};
    std::wstring wide(static_cast<std::size_t>(n),L'\0');
    if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,path.data(),static_cast<int>(path.size()),wide.data(),n)!=n)return {};
    return wide;
}
inline std::wstring Upper(std::wstring text){for(auto& c:text)c=static_cast<wchar_t>(std::towupper(c));return text;}
inline std::wstring UsbRootPrefix(unsigned pid) {
    if(pid==WiredPID)return L"USB\\VID_3837&PID_2020\\";
    if(pid==WirelessPID)return L"USB\\VID_3837&PID_3033\\";
    return {};
}
// SetupAPI resolves the input and config collection's devinst; traverse PnP
// ancestors to the exact physical USB device instance. Do not equate PIDs.
inline std::wstring UsbAncestor(const std::wstring& interface,unsigned pid) {
    const auto prefix=UsbRootPrefix(pid);
    if(interface.empty()||prefix.empty())return {};
    HDEVINFO set=SetupDiCreateDeviceInfoList(nullptr,nullptr);
    if(set==INVALID_HANDLE_VALUE)return {};
    SP_DEVICE_INTERFACE_DATA iface{};
    iface.cbSize=sizeof(iface);
    std::wstring result;
    if(SetupDiOpenDeviceInterfaceW(set,interface.c_str(),0,&iface)) {
        DWORD length=0;
        SetupDiGetDeviceInterfaceDetailW(set,&iface,nullptr,0,&length,nullptr);
        if(length>=sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W)&&length<65536) {
            std::vector<std::uint8_t> buf(length);
            auto* d=reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buf.data());
            d->cbSize=sizeof(*d);
            SP_DEVINFO_DATA info{};info.cbSize=sizeof(info);
            if(SetupDiGetDeviceInterfaceDetailW(set,&iface,d,length,nullptr,&info)) {
                DEVINST node=info.DevInst;
                for(unsigned depth=0;depth<16;++depth) {
                    wchar_t id[MAX_DEVICE_ID_LEN]{};
                    if(CM_Get_Device_IDW(node,id,MAX_DEVICE_ID_LEN,0)!=CR_SUCCESS)break;
                    const auto name=Upper(id);
                    if(name.compare(0,prefix.size(),prefix)==0){result=name;break;}
                    // nearest actual USB device ancestor might be another
                    // model. Fail instead of crossing to a matching hub.
                    if(name.compare(0,8,L"USB\\VID_")==0&&name.find(L"&MI_")==std::wstring::npos)break;
                    DEVINST parent=0;
                    if(CM_Get_Parent(&parent,node,0)!=CR_SUCCESS||parent==node)break;
                    node=parent;
                }
            }
        }
    }
    SetupDiDestroyDeviceInfoList(set);
    return result;
}
inline bool ExactConfigProduct(const std::wstring& path,unsigned pid) {
    HANDLE fd=CreateFileW(path.c_str(),0,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
    if(fd==INVALID_HANDLE_VALUE)return false;
    wchar_t text[256]{};
    HIDD_ATTRIBUTES a{};a.Size=sizeof(a);
    const bool ok=HidD_GetAttributes(fd,&a)&&HidD_GetProductString(fd,text,sizeof(text))&&
        MatchProduct(a.VendorID,a.ProductID,text)&&a.ProductID==pid;
    CloseHandle(fd);
    return ok;
}
inline std::wstring RawDevicePath(HANDLE dev) {
    UINT len=0;
    if(GetRawInputDeviceInfoW(dev,RIDI_DEVICENAME,nullptr,&len)==(UINT)-1||len==0||len>32767)return {};
    std::wstring path(len,L'\0');
    if(GetRawInputDeviceInfoW(dev,RIDI_DEVICENAME,path.data(),&len)==(UINT)-1)return {};
    const auto end=path.find(L'\0');
    if(end!=std::wstring::npos)path.resize(end);
    return path;
}
#endif
}

// Own and access this object exclusively on the animation refresh thread.
// Open is only called for the selected reactive mode. Poll callbacks carry
// raw usages; caller applies the physical layout mapping and updates lights.
// Poll false means disconnect/input failure; caller must clear held effects,
// then close or reopen. Never grabs input or modifies OS events.
class PortableInput {
    PortableHeld held_;
#if defined(__linux__)
    std::vector<int> fds_;
#elif defined(_WIN32)
    HWND window_=nullptr;
    bool registered_=false,failed_=false;
    std::unordered_map<HANDLE,bool> devices_; // true consumer, false keyboard
    std::unordered_map<HANDLE,std::bitset<256>> consumer_;
    const InputEmit* emit_=nullptr;
    bool RegistrationAvailable() {
        UINT count=0;
        if(GetRegisteredRawInputDevices(nullptr,&count,sizeof(RAWINPUTDEVICE))==(UINT)-1)return false;
        if(count==0)return true;
        if(count>256)return false;
        std::vector<RAWINPUTDEVICE> r(count);
        if(GetRegisteredRawInputDevices(r.data(),&count,sizeof(RAWINPUTDEVICE))==(UINT)-1)return false;
        // Don't replace another app component's process-wide registrations.
        for(UINT n=0;n<count;++n) {
            const bool pageOnly=(r[n].dwFlags&RIDEV_PAGEONLY)!=0;
            if((r[n].usUsagePage==1&&(r[n].usUsage==6||pageOnly))||
               (r[n].usUsagePage==12&&(r[n].usUsage==1||pageOnly)))return false;
        }
        return true;
    }
    static LRESULT CALLBACK WindowProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp) {
        auto* self=reinterpret_cast<PortableInput*>(GetWindowLongPtrW(hwnd,GWLP_USERDATA));
        if(msg==WM_NCCREATE) {
            auto* cs=reinterpret_cast<CREATESTRUCTW*>(lp);
            self=static_cast<PortableInput*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(self));
        }
        if(self&&msg==WM_INPUT) {
            // Header first: no event payload for unrelated devices.
            try { self->ReadRaw(reinterpret_cast<HRAWINPUT>(lp)); }
            catch(...) { self->failed_=true; }
        } else if(self&&msg==WM_INPUT_DEVICE_CHANGE) {
            if(wp==GIDC_REMOVAL&&self->devices_.count(reinterpret_cast<HANDLE>(lp)))self->failed_=true;
        }
        return DefWindowProcW(hwnd,msg,wp,lp);
    }
    void ReadRaw(HRAWINPUT event) {
        if(!emit_||failed_)return;
        RAWINPUTHEADER header{};UINT size=sizeof(header);
        if(GetRawInputData(event,RID_HEADER,&header,&size,sizeof(header))!=(UINT)sizeof(header))return;
        const auto dev=devices_.find(header.hDevice);
        if(dev==devices_.end())return;
        if(header.dwSize<sizeof(header)||header.dwSize>16384)return;
        UINT len=header.dwSize;
        std::vector<std::uint8_t> raw(len);
        if(GetRawInputData(event,RID_INPUT,raw.data(),&len,sizeof(header))!=len)return;
        const auto* report=reinterpret_cast<const RAWINPUT*>(raw.data());
        if(report->header.hDevice!=header.hDevice)return;
        const auto source=reinterpret_cast<std::uintptr_t>(header.hDevice);
        if(report->header.dwType==RIM_TYPEKEYBOARD&&!dev->second) {
            if(len<sizeof(RAWINPUTHEADER)+sizeof(RAWKEYBOARD))return;
            const auto& key=report->data.keyboard;
            const auto usage=MakeCodeUsage(key.MakeCode,(key.Flags&RI_KEY_E0)!=0,(key.Flags&RI_KEY_E1)!=0);
            held_.State(source,usage,(key.Flags&RI_KEY_BREAK)==0,*emit_);
        } else if(report->header.dwType==RIM_TYPEHID&&dev->second) {
            constexpr std::size_t offset=offsetof(RAWINPUT,data)+offsetof(RAWHID,bRawData);
            if(len<offset)return;
            const auto& hid=report->data.hid;
            if(hid.dwSizeHid==0||hid.dwSizeHid>4096||hid.dwCount==0||
               hid.dwCount>(len-offset)/hid.dwSizeHid)return;
            UINT bytes=0;
            if(GetRawInputDeviceInfoW(header.hDevice,RIDI_PREPARSEDDATA,nullptr,&bytes)==(UINT)-1||bytes==0||bytes>16384)return;
            std::vector<std::uint8_t> preparsed(bytes);
            if(GetRawInputDeviceInfoW(header.hDevice,RIDI_PREPARSEDDATA,preparsed.data(),&bytes)==(UINT)-1)return;
            auto pre=reinterpret_cast<PHIDP_PREPARSED_DATA>(preparsed.data());
            for(DWORD n=0;n<hid.dwCount;++n) {
                USAGE list[64]{};ULONG count=64;
                auto data=reinterpret_cast<PCHAR>(const_cast<BYTE*>(hid.bRawData+n*hid.dwSizeHid));
                if(HidP_GetUsages(HidP_Input,12,0,list,&count,pre,data,hid.dwSizeHid)!=HIDP_STATUS_SUCCESS||count>64)continue;
                std::bitset<256> next;
                for(ULONG i=0;i<count;++i)if(list[i]<256&&AllowedInputUsage({12,list[i]}))next.set(list[i]);
                auto& previous=consumer_[header.hDevice];
                for(unsigned usage=0;usage<256;++usage)
                    if(next.test(usage)!=previous.test(usage))held_.State(source,{12,usage},next.test(usage),*emit_);
                previous=next;
            }
        }
    }
#endif
public:
    PortableInput()=default;
    PortableInput(const PortableInput&)=delete;
    PortableInput& operator=(const PortableInput&)=delete;
    ~PortableInput(){Close();}
    bool Open(unsigned pid,const std::string& config_path) {
        Close();
        if(pid!=WiredPID&&pid!=WirelessPID)return false;
#if defined(__linux__)
        namespace fs=std::filesystem;
        using namespace portable_detail;
        const fs::path config(config_path);
        if(config.parent_path()!=fs::path("/dev")||!NumberedName(config.filename().string(),"hidraw"))return false;
        const auto parent=UsbParent(fs::path("/sys/class/hidraw")/config.filename()/"device",pid);
        if(parent.empty())return false;
        std::error_code ec;
        for(fs::directory_iterator it("/sys/class/input",ec),end;!ec&&it!=end;it.increment(ec)) {
            const auto name=it->path().filename().string();
            if(!NumberedName(name,"event"))continue;
            const auto sysnode=it->path();
            if(UsbParent(sysnode/"device",pid)!=parent)continue;
            const auto fn=fs::path("/dev/input")/name;
            int fd=open(fn.c_str(),O_RDONLY|O_NONBLOCK|O_CLOEXEC|O_NOFOLLOW);
            if(fd<0)continue; // No admin, no chmod, no ordinary input-group access suggestion.
            input_id id{};
            // Check again post-open: fail closed if a node was reused.
            if(!DeviceNodeMatches(fd,sysnode)||UsbParent(sysnode/"device",pid)!=parent||
               ioctl(fd,EVIOCGID,&id)<0||id.bustype!=BUS_USB||id.vendor!=Vendor||id.product!=pid||!IsKeyboardOrConsumer(fd)) {
                close(fd);continue;
            }
            fds_.push_back(fd);
        }
        if(ec){Close();return false;}
        return !fds_.empty();
#elif defined(_WIN32)
        using namespace portable_detail;
        const auto cfg=WidePath(config_path);
        if(cfg.empty()||!ExactConfigProduct(cfg,pid))return false;
        const auto physical=UsbAncestor(cfg,pid);
        if(physical.empty()||!RegistrationAvailable())return false;
        UINT count=0;
        if(GetRawInputDeviceList(nullptr,&count,sizeof(RAWINPUTDEVICELIST))!=0||count==0||count>4096)return false;
        std::vector<RAWINPUTDEVICELIST> list(count);
        const UINT found=GetRawInputDeviceList(list.data(),&count,sizeof(RAWINPUTDEVICELIST));
        if(found==(UINT)-1||found>list.size())return false;
        bool keyboard=false,consumer=false;
        for(UINT n=0;n<found;++n) {
            auto dev=list[n].hDevice;
            const auto type=list[n].dwType;
            if(!dev||(type!=RIM_TYPEKEYBOARD&&type!=RIM_TYPEHID))continue;
            if(UsbAncestor(RawDevicePath(dev),pid)!=physical)continue;
            if(type==RIM_TYPEKEYBOARD){devices_[dev]=false;keyboard=true;continue;}
            RID_DEVICE_INFO info{};info.cbSize=sizeof(info);UINT bytes=sizeof(info);
            if(GetRawInputDeviceInfoW(dev,RIDI_DEVICEINFO,&info,&bytes)!=(UINT)-1&&
               info.dwType==RIM_TYPEHID&&info.hid.dwVendorId==Vendor&&info.hid.dwProductId==pid&&
               info.hid.usUsagePage==12&&info.hid.usUsage==1){devices_[dev]=true;consumer=true;}
        }
        if(devices_.empty()||!keyboard){Close();return false;}
        static constexpr wchar_t cls[]=L"K99V3StudioPortableRawInput";
        WNDCLASSW wc{};wc.lpfnWndProc=&WindowProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=cls;
        if(!RegisterClassW(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS){Close();return false;}
        window_=CreateWindowExW(0,cls,L"",0,0,0,0,0,HWND_MESSAGE,nullptr,wc.hInstance,this);
        if(!window_){Close();return false;}
        RAWINPUTDEVICE registrations[2]={{1,6,RIDEV_INPUTSINK|RIDEV_DEVNOTIFY,window_},
                                         {12,1,RIDEV_INPUTSINK|RIDEV_DEVNOTIFY,window_}};
        if(!RegisterRawInputDevices(registrations,consumer?2:1,sizeof(RAWINPUTDEVICE))){Close();return false;}
        // Track whether the consumer TLC was registered. No global hooks.
        registered_=true;
        return true;
#else
        (void)config_path;
        return false;
#endif
    }
    bool Poll(unsigned timeout_ms,const InputEmit& emit) {
#if defined(__linux__)
        if(fds_.empty())return false;
        std::vector<pollfd> p;
        for(int fd:fds_)p.push_back({fd,POLLIN,0});
        const int ready=poll(p.data(),p.size(),static_cast<int>((std::min)(timeout_ms,100u)));
        if(ready<0)return errno==EINTR;
        for(auto& entry:p) {
            if(entry.revents&(POLLHUP|POLLERR|POLLNVAL))return false;
            if(!(entry.revents&POLLIN))continue;
            input_event events[32]{};
            const auto len=read(entry.fd,events,sizeof(events));
            if(len<0){if(errno==EAGAIN||errno==EINTR)continue;return false;}
            if(len==0||len%sizeof(input_event)!=0)return false;
            for(std::size_t i=0;i<static_cast<std::size_t>(len)/sizeof(input_event);++i) {
                const auto& event=events[i];
                // Do not infer input state after lost sync. Reopen safely.
                if(event.type==EV_SYN&&event.code==SYN_DROPPED)return false;
                if(event.type==EV_KEY&&(event.value==0||event.value==1))
                    held_.State(static_cast<std::uintptr_t>(entry.fd),EvdevUsage(event.code),event.value==1,emit);
            }
        }
        return true;
#elif defined(_WIN32)
        if(!window_||failed_)return false;
        emit_=&emit;
        if(MsgWaitForMultipleObjectsEx(0,nullptr,(std::min)(timeout_ms,100u),QS_ALLINPUT,MWMO_INPUTAVAILABLE)==WAIT_FAILED) {
            emit_=nullptr;failed_=true;return false;
        }
        MSG msg{};
        for(unsigned n=0;n<256&&PeekMessageW(&msg,window_,0,0,PM_REMOVE);++n)DispatchMessageW(&msg);
        emit_=nullptr;
        return !failed_;
#else
        (void)emit;
        std::this_thread::sleep_for(std::chrono::milliseconds(timeout_ms));
        return false;
#endif
    }
    void Close() {
#if defined(__linux__)
        for(int fd:fds_)close(fd);
        fds_.clear();
#elif defined(_WIN32)
        emit_=nullptr;
        if(registered_) {
            // Remove only registrations that still belong to our window.
            UINT count=0;
            if(GetRegisteredRawInputDevices(nullptr,&count,sizeof(RAWINPUTDEVICE))!=(UINT)-1&&count<=256&&count>0) {
                std::vector<RAWINPUTDEVICE> regs(count);
                if(GetRegisteredRawInputDevices(regs.data(),&count,sizeof(RAWINPUTDEVICE))!=(UINT)-1) {
                    for(UINT n=0;n<count;++n)if(regs[n].hwndTarget==window_&&
                       ((regs[n].usUsagePage==1&&regs[n].usUsage==6)||(regs[n].usUsagePage==12&&regs[n].usUsage==1))) {
                        RAWINPUTDEVICE del={regs[n].usUsagePage,regs[n].usUsage,RIDEV_REMOVE,nullptr};
                        RegisterRawInputDevices(&del,1,sizeof(del));
                    }
                }
            }
        }
        registered_=false;
        if(window_){DestroyWindow(window_);window_=nullptr;}
        devices_.clear();consumer_.clear();failed_=false;
#endif
        held_.Clear();
    }
};
} // namespace k99v3
