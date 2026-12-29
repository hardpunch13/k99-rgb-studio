"""Source-level UI/driver regression checks (not a substitute for Mac hardware QA)."""
from pathlib import Path
import sys
root=Path(sys.argv[1])
ctrl=(root/'Controllers/MCHOSEK99V3Controller/RGBController_MCHOSEK99V3.cpp').read_text()
dialog=(root/'qt/OpenRGBDialog/OpenRGBDialog.cpp').read_text()
page=(root/'qt/OpenRGBDevicePage/OpenRGBDevicePage.cpp').read_text()
menu=dialog.split('void OpenRGBDialog::on_LightsOff()',1)[1].split('void OpenRGBDialog::on_QuickRed()',1)[0]
assert 'k99->SetHostLightsOff(!all_off)' in menu
assert menu.index('return;')<menu.index('on_SetAllDevices(0x00, 0x00, 0x00)')
assert 'Keyboard Lights On' in dialog and 'Keyboard Lights Off' in dialog
set_off=ctrl.split('void RGBController_MCHOSEK99V3::SetHostLightsOff',1)[1].split('void RGBController_MCHOSEK99V3::DeviceUpdateLEDs()',1)[0]
for forbidden in ['SetMode','SetDeviceSpecificConfiguration','ApplyNativeZone','NativeExchangeLocked','SaveConfiguration','composer_enabled_=']:
    assert forbidden not in set_off,forbidden
assert 'current_={};SendFrameLocked(current_);' in set_off
assert 'idle_.Touch' in set_off
refresh=ctrl.split('void RGBController_MCHOSEK99V3::RefreshLoop()',1)[1].split('bool RGBController_MCHOSEK99V3::NativeExchangeLocked',1)[0]
assert refresh.index('if(host_lights_off_)')<refresh.index('frame=composer_enabled_?composer_.Render(now)')
muted=refresh.split('if(host_lights_off_)',1)[1].split('// Optional hardware sleep experiment',1)[0]
assert 'SendFrameLocked(current_)' in muted and 'continue;' in muted
assert 'current_=host_lights_off_?k99v3::Frame{}:next' in ctrl
quick=page.split('void OpenRGBDevicePage::SetCustomMode(',1)[1].split('device->SetCustomMode();',1)[0]
assert 'SetDeviceSpecificConfiguration({{"composer_enabled",false}})' in quick
assert 'SetHostLightsOff(false)' in quick
print('PASS: tray toggle routes to K99 transient mute, all host render paths remain muted, no native/profile writes, Quick Colors exits Composer')
