#pragma once

#include <string>
#include <vector>
#include <map>
#include <optional>

namespace laptopdiag {

enum class RuntimeMode {
    NormalWindows,
    WinPE
};

enum class FeatureAvailability {
    Available,
    WinPE_Limited,
    Unavailable
};

/**
 * @brief Detects runtime environment and feature availability.
 */
class Environment {
public:
    static RuntimeMode Detect();
    static bool IsWinPE();
    static FeatureAvailability GetBatteryStatus();
    static FeatureAvailability GetWindowsActivationStatus();
    static FeatureAvailability GetBitLockerStatus();
    static std::string GetOSVersion();
    static bool HasInternetConnection();
    static std::string GetDataDirectory();
    static std::string GetSerialNumber();
    static std::string GetManufacturer();
    static std::string GetModel();
};

} // namespace laptopdiag
