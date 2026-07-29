#include "core/environment.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"
#include "utils/win32_utils.hpp"
#include "core/logger.hpp"

#include <Windows.h>
#include <wininet.h>
#include <sstream>
#include <filesystem>

#pragma comment(lib, "wininet.lib")

namespace laptopdiag {

namespace {
    std::optional<RuntimeMode> cachedMode;
}

RuntimeMode Environment::Detect() {
    if (cachedMode) return *cachedMode;

    if (GetEnvironmentVariableW(L"MININT", nullptr, 0) > 0) {
        cachedMode = RuntimeMode::WinPE;
        return RuntimeMode::WinPE;
    }

    HKEY hKey = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"SYSTEM\\CurrentControlSet\\Control\\MiniNT", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        cachedMode = RuntimeMode::WinPE;
        return RuntimeMode::WinPE;
    }

    wchar_t systemRoot[MAX_PATH] = {};
    GetEnvironmentVariableW(L"SystemRoot", systemRoot, MAX_PATH);
    std::wstring root(systemRoot);
    if (root.find(L"X:") == 0 || root.find(L"x:") == 0) {
        cachedMode = RuntimeMode::WinPE;
        return RuntimeMode::WinPE;
    }

#ifdef WINPE_BUILD
    cachedMode = RuntimeMode::WinPE;
    return RuntimeMode::WinPE;
#else
    cachedMode = RuntimeMode::NormalWindows;
    return RuntimeMode::NormalWindows;
#endif
}

bool Environment::IsWinPE() {
    return Detect() == RuntimeMode::WinPE;
}

FeatureAvailability Environment::GetBatteryStatus() {
    if (IsWinPE()) return FeatureAvailability::Unavailable;
    return FeatureAvailability::Available;
}

FeatureAvailability Environment::GetWindowsActivationStatus() {
    if (IsWinPE()) return FeatureAvailability::Unavailable;
    return FeatureAvailability::Available;
}

FeatureAvailability Environment::GetBitLockerStatus() {
    if (IsWinPE()) return FeatureAvailability::Unavailable;
    return FeatureAvailability::Available;
}

std::string Environment::GetOSVersion() {
    OSVERSIONINFOEXW osvi = {};
    osvi.dwOSVersionInfoSize = sizeof(osvi);

    using RtlGetVersionFn = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);
    auto rtlGetVersion = reinterpret_cast<RtlGetVersionFn>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));

    if (rtlGetVersion) {
        rtlGetVersion(reinterpret_cast<PRTL_OSVERSIONINFOW>(&osvi));
    }

    std::ostringstream oss;
    oss << "Windows " << osvi.dwMajorVersion << "." << osvi.dwMinorVersion
        << " Build " << osvi.dwBuildNumber;
    if (IsWinPE()) oss << " (WinPE)";
    return oss.str();
}

bool Environment::HasInternetConnection() {
    DWORD flags = 0;
    return InternetGetConnectedState(&flags, 0) != FALSE;
}

std::string Environment::GetDataDirectory() {
    if (IsWinPE()) {
        std::string path = "X:\\LaptopDiag";
        CreateDirectoryRecursive(path);
        return path;
    }
    std::string path = GetLocalAppDataPath() + "\\LaptopDiag";
    CreateDirectoryRecursive(path);
    return path;
}

std::string Environment::GetSerialNumber() {
    try {
        WmiQuery query(L"Win32_BIOS", {L"SerialNumber"});
        auto results = query.Execute();
        if (!results.empty() && results[0].count(L"SerialNumber")) {
            return ToUtf8(results[0].at(L"SerialNumber"));
        }
    } catch (...) {}
    return "Unknown";
}

std::string Environment::GetManufacturer() {
    try {
        WmiQuery query(L"Win32_ComputerSystem", {L"Manufacturer"});
        auto results = query.Execute();
        if (!results.empty() && results[0].count(L"Manufacturer")) {
            return ToUtf8(results[0].at(L"Manufacturer"));
        }
    } catch (...) {}
    return "Unknown";
}

std::string Environment::GetModel() {
    try {
        WmiQuery query(L"Win32_ComputerSystem", {L"Model"});
        auto results = query.Execute();
        if (!results.empty() && results[0].count(L"Model")) {
            return ToUtf8(results[0].at(L"Model"));
        }
    } catch (...) {}
    return "Unknown";
}

} // namespace laptopdiag
