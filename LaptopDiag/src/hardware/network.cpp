#include "hardware/cpu.hpp"
#include "utils/string_utils.hpp"

#include <iphlpapi.h>
#include <wlanapi.h>
#include <BluetoothAPIs.h>

#pragma comment(lib, "wlanapi.lib")
#pragma comment(lib, "Bthprops.lib")

namespace laptopdiag::hardware {

ComponentResult DetectNetwork() {
    ComponentResult result;
    result.category = "Network";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;
    bool hasWifi = false, hasEthernet = false, hasBluetooth = false;

    HANDLE hClient = nullptr;
    DWORD version = 0;
    if (WlanOpenHandle(2, nullptr, &version, &hClient) == ERROR_SUCCESS) {
        PWLAN_INTERFACE_INFO_LIST ifList = nullptr;
        if (WlanEnumInterfaces(hClient, nullptr, &ifList) == ERROR_SUCCESS) {
            hasWifi = ifList->dwNumberOfItems > 0;
            details["wifiInterfaces"] = ifList->dwNumberOfItems;
            WlanFreeMemory(ifList);
        }
        WlanCloseHandle(hClient, nullptr);
    }

    ULONG bufLen = 0;
    GetAdaptersInfo(nullptr, &bufLen);
    if (bufLen > 0) {
        auto adapters = reinterpret_cast<PIP_ADAPTER_INFO>(malloc(bufLen));
        if (adapters && GetAdaptersInfo(adapters, &bufLen) == NO_ERROR) {
            for (auto p = adapters; p; p = p->Next) {
                if (p->Type == MIB_IF_TYPE_ETHERNET) {
                    hasEthernet = true;
                    details["ethernetAdapter"] = p->Description;
                }
            }
        }
        free(adapters);
    }

    BLUETOOTH_FIND_RADIO_PARAMS params = {sizeof(params)};
    HANDLE hFind = BluetoothFindFirstRadio(&params, nullptr);
    if (hFind) {
        hasBluetooth = true;
        BluetoothFindRadioClose(hFind);
    }

    details["wifi"] = hasWifi;
    details["ethernet"] = hasEthernet;
    details["bluetooth"] = hasBluetooth;

    result.detected = hasWifi || hasEthernet || hasBluetooth;
    result.name = hasWifi ? "WiFi + Network" : (hasEthernet ? "Ethernet" : "Network");
    result.healthPercentage = result.detected ? "100%" : "50%";
    result.scoreContribution = result.detected ? 100 : 50;
    details["hardwareOk"] = result.detected;

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
