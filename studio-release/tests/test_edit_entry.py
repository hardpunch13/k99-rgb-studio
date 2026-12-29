from pathlib import Path
import sys
src=Path(sys.argv[1]).read_text()
a=src.split("void OpenRGBDevicePage::UpdateLEDList()",1)[1].split("void OpenRGBDevicePage::UpdateLEDUi()",1)[0]
assert 'if(dynamic_cast<RGBController_MCHOSEK99V3*>(device))' in a
assert a.rfind("ui->EditButton->setEnabled(true)")>a.rfind("case MODE_COLORS_MODE_SPECIFIC:")
b=src.split("void OpenRGBDevicePage::on_EditButton_clicked()",1)[1].split("void OpenRGBDevicePage::on_GreenSpinBox",1)[0]
assert b.index("OpenRGBDeviceEditorDialog dlg(k99,this)")<b.index("switch(device->GetModeColorMode")
assert b.index("return;")<b.index("switch(device->GetModeColorMode")
assert "OpenRGBZoneEditorDialog dlg(device, selected_zone)" in b
print("PASS: K99 mode-independent editing entry; unrelated devices keep original handler")
