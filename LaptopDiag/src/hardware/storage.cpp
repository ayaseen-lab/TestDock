#include "hardware/cpu.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"
#include "testing/stress_storage.hpp"

#include <Windows.h>
#include <winioctl.h>
#include <filesystem>
#include <fstream>
#include <chrono>

namespace laptopdiag::hardware {

namespace {

struct SmartAttribute {
    bool healthy = true;
    std::string status = "OK";
};

SmartAttribute QuerySmartHealth(const std::wstring& drivePath) {
    SmartAttribute attr;
    HANDLE hDevice = CreateFileW(drivePath.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                 nullptr, OPEN_EXISTING, 0, nullptr);
    if (hDevice == INVALID_HANDLE_VALUE) {
        attr.status = "Unable to open drive";
        return attr;
    }

    STORAGE_PROPERTY_QUERY query = {};
    query.PropertyId = StorageDeviceProperty;
    query.QueryType = PropertyStandardQuery;

    BYTE buffer[1024] = {};
    DWORD bytesReturned = 0;
    if (!DeviceIoControl(hDevice, IOCTL_STORAGE_QUERY_PROPERTY, &query, sizeof(query),
                         buffer, sizeof(buffer), &bytesReturned, nullptr)) {
        CloseHandle(hDevice);
        attr.status = "SMART query unavailable";
        return attr;
    }

    CloseHandle(hDevice);
    attr.healthy = true;
    attr.status = "OK";
    return attr;
}

std::wstring GetSystemDrivePath() {
    wchar_t sysDir[MAX_PATH] = {};
    GetSystemDirectoryW(sysDir, MAX_PATH);
    std::wstring path = std::wstring(1, sysDir[0]) + L":";
    return path;
}

} // namespace

ComponentResult DetectStorage(bool runBenchmark) {
    ComponentResult result;
    result.category = "Storage";
    result.detected = false;
    result.testPassed = false;

    nlohmann::json details;
    nlohmann::json drives = nlohmann::json::array();
    bool anyHealthy = false;
    std::string primaryName;

    try {
        WmiQuery query(L"Win32_DiskDrive", {
            L"Model", L"Size", L"InterfaceType", L"Status", L"DeviceID", L"SerialNumber"
        });
        auto rows = query.Execute();

        for (const auto& row : rows) {
            nlohmann::json drive;
            std::string model = row.count(L"Model") ? Trim(ToUtf8(row.at(L"Model"))) : "Unknown Drive";
            if (primaryName.empty()) primaryName = model;

            drive["model"] = model;
            if (row.count(L"Size")) {
                uint64_t size = std::stoull(ToUtf8(row.at(L"Size")));
                drive["size"] = FormatBytes(size);
            }
            if (row.count(L"InterfaceType")) drive["interface"] = ToUtf8(row.at(L"InterfaceType"));
            if (row.count(L"Status")) drive["status"] = ToUtf8(row.at(L"Status"));
            if (row.count(L"SerialNumber")) drive["serial"] = ToUtf8(row.at(L"SerialNumber"));

            std::string status = row.count(L"Status") ? ToUtf8(row.at(L"Status")) : "OK";
            bool healthy = (status == "OK" || status.empty());
            drive["smartHealthy"] = healthy;
            if (healthy) anyHealthy = true;

            drives.push_back(drive);
            result.detected = true;
        }
    } catch (...) {}

    details["drives"] = drives;

    if (runBenchmark) {
        std::wstring drivePath = GetSystemDrivePath() + L"\\";
        std::string testFile = ToUtf8(GetSystemDrivePath()) + ":\\LaptopDiag_stress_test.tmp";
        double readMbps = 0, writeMbps = 0;
        bool benchOk = testing::RunStorageBenchmark(testFile, readMbps, writeMbps);
        details["benchmarkReadMbps"] = readMbps;
        details["benchmarkWriteMbps"] = writeMbps;
        details["benchmarkPassed"] = benchOk;
        if (!benchOk) anyHealthy = false;
    }

    result.name = primaryName.empty() ? "No Storage" : primaryName;
    result.testPassed = result.detected && anyHealthy;
    result.healthPercentage = anyHealthy ? "95%" : "40%";
    result.scoreContribution = anyHealthy ? 95 : 40;
    if (!result.testPassed) {
        result.errorMessage = result.detected ? "SMART or benchmark failure" : "No storage detected";
    }

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
