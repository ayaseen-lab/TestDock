#include "hardware/cpu.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"

#include <Windows.h>

namespace laptopdiag::hardware {

ComponentResult DetectDisplay() {
    ComponentResult result;
    result.category = "Display";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;
    nlohmann::json monitors = nlohmann::json::array();

    DISPLAY_DEVICEW dd = {};
    dd.cb = sizeof(dd);
    for (DWORD i = 0; EnumDisplayDevicesW(nullptr, i, &dd, 0); ++i) {
        if (dd.StateFlags & DISPLAY_DEVICE_MIRRORING_DRIVER) continue;

        nlohmann::json mon;
        mon["name"] = ToUtf8(dd.DeviceString);
        mon["active"] = (dd.StateFlags & DISPLAY_DEVICE_ACTIVE) != 0;

        DEVMODEW dm = {};
        dm.dmSize = sizeof(dm);
        if (EnumDisplaySettingsW(dd.DeviceName, ENUM_CURRENT_SETTINGS, &dm)) {
            mon["width"] = dm.dmPelsWidth;
            mon["height"] = dm.dmPelsHeight;
            mon["refreshHz"] = dm.dmDisplayFrequency;
        }
        monitors.push_back(mon);
        result.detected = true;
    }

    try {
        WmiQuery query(L"Win32_VideoController", {L"Name", L"CurrentHorizontalResolution",
                                                   L"CurrentVerticalResolution", L"DriverVersion"});
        auto rows = query.Execute();
        if (!rows.empty()) {
            result.name = rows[0].count(L"Name") ? ToUtf8(rows[0].at(L"Name")) : "Display";
        }
    } catch (...) {}

    if (result.name.empty()) result.name = "Display";
    details["monitors"] = monitors;
    details["deadPixelTestRequired"] = true;

    result.healthPercentage = result.detected ? "100%" : "0%";
    result.scoreContribution = result.detected ? 100 : 0;
    if (!result.detected) {
        result.testPassed = false;
        result.errorMessage = "No display detected";
    }

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
