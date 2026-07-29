#include "hardware/cpu.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"
#include "testing/stress_memory.hpp"

#include <Windows.h>
#include <sstream>

namespace laptopdiag::hardware {

ComponentResult DetectMemory(bool runStressTest) {
    ComponentResult result;
    result.category = "RAM";
    result.detected = true;

    nlohmann::json details;
    uint64_t totalBytes = 0;

    try {
        WmiQuery query(L"Win32_PhysicalMemory", {
            L"Capacity", L"Speed", L"MemoryType", L"FormFactor", L"Manufacturer"
        });
        auto rows = query.Execute();

        uint64_t totalCapacity = 0;
        int slotCount = 0;
        nlohmann::json modules = nlohmann::json::array();

        for (const auto& row : rows) {
            ++slotCount;
            nlohmann::json mod;
            if (row.count(L"Capacity")) {
                uint64_t cap = std::stoull(ToUtf8(row.at(L"Capacity")));
                totalCapacity += cap;
                mod["capacity"] = FormatBytes(cap);
            }
            if (row.count(L"Speed")) mod["speedMHz"] = ToUtf8(row.at(L"Speed"));
            if (row.count(L"MemoryType")) mod["type"] = ToUtf8(row.at(L"MemoryType"));
            if (row.count(L"FormFactor")) mod["formFactor"] = ToUtf8(row.at(L"FormFactor"));
            modules.push_back(mod);
        }

        details["modules"] = modules;
        details["slotsUsed"] = slotCount;
        totalBytes = totalCapacity;
    } catch (...) {}

    if (totalBytes == 0) {
        ULONGLONG memKb = 0;
        if (GetPhysicallyInstalledSystemMemory(&memKb)) {
            totalBytes = memKb * 1024ULL;
        }
    }

    MEMORYSTATUSEX memStatus = {};
    memStatus.dwLength = sizeof(memStatus);
    GlobalMemoryStatusEx(&memStatus);
    details["totalPhysical"] = FormatBytes(totalBytes);
    details["available"] = FormatBytes(memStatus.ullAvailPhys);
    details["loadPercent"] = memStatus.dwMemoryLoad;

    result.name = FormatBytes(totalBytes) + " RAM";
    result.testPassed = totalBytes > 0;
    result.healthPercentage = totalBytes > 0 ? "100%" : "0%";
    result.scoreContribution = totalBytes > 0 ? 100 : 0;

    if (runStressTest && totalBytes > 0) {
        bool stressPassed = testing::RunMemoryStressTest();
        details["stressTestPassed"] = stressPassed;
        if (!stressPassed) {
            result.testPassed = false;
            result.healthPercentage = "0%";
            result.scoreContribution = 0;
            result.errorMessage = "Memory read/write verification failed";
        }
    }

    if (!result.testPassed) {
        result.errorMessage = result.errorMessage.empty() ? "No memory detected" : result.errorMessage;
    }

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
