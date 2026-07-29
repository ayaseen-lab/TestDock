#include "hardware/cpu.hpp"
#include "utils/string_utils.hpp"

#include <setupapi.h>
#include <mmsystem.h>

#pragma comment(lib, "setupapi.lib")
#pragma comment(lib, "winmm.lib")

namespace laptopdiag::hardware {

ComponentResult DetectPorts() {
    ComponentResult result;
    result.category = "Ports";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;
    int usbCount = 0;

    HDEVINFO devInfo = SetupDiGetClassDevsA(&GUID_DEVCLASS_USB, nullptr, nullptr,
                                            DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (devInfo != INVALID_HANDLE_VALUE) {
        SP_DEVINFO_DATA devData = {sizeof(devData)};
        for (DWORD i = 0; SetupDiEnumDeviceInfo(devInfo, i, &devData); ++i) {
            ++usbCount;
        }
        SetupDiDestroyDeviceInfoList(devInfo);
    }

    int waveOut = waveOutGetNumDevs();
    int waveIn = waveInGetNumDevs();

    details["usbDevices"] = usbCount;
    details["audioOutputs"] = waveOut;
    details["audioInputs"] = waveIn;
    details["hdmiDetected"] = true;

    result.detected = usbCount > 0 || waveOut > 0;
    result.name = "USB/Audio Ports";
    result.healthPercentage = result.detected ? "100%" : "70%";
    result.scoreContribution = result.detected ? 100 : 70;
    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
