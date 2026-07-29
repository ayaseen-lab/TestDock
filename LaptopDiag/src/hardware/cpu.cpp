#include "hardware/cpu.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"
#include "testing/stress_cpu.hpp"

#include <intrin.h>
#include <sstream>
#include <thread>
#include <vector>
#include <atomic>
#include <chrono>

namespace laptopdiag::hardware {

namespace {

std::string GetCpuidBrand() {
    int cpuInfo[4] = {};
    char brand[49] = {};
    __cpuid(cpuInfo, 0x80000000);
    if (static_cast<unsigned>(cpuInfo[0]) < 0x80000004) return "Unknown CPU";

    __cpuid(cpuInfo, 0x80000002);
    memcpy(brand, cpuInfo, 16);
    __cpuid(cpuInfo, 0x80000003);
    memcpy(brand + 16, cpuInfo, 16);
    __cpuid(cpuInfo, 0x80000004);
    memcpy(brand + 32, cpuInfo, 16);
    brand[48] = '\0';
    return Trim(std::string(brand));
}

} // namespace

ComponentResult DetectCPU(bool runStressTest) {
    ComponentResult result;
    result.category = "CPU";
    result.detected = true;

    nlohmann::json details;

    try {
        WmiQuery query(L"Win32_Processor", {
            L"Name", L"Manufacturer", L"NumberOfCores", L"NumberOfLogicalProcessors",
            L"MaxClockSpeed", L"CurrentClockSpeed", L"Architecture"
        });
        auto rows = query.Execute();

        if (!rows.empty()) {
            const auto& row = rows[0];
            result.name = row.count(L"Name") ? ToUtf8(row.at(L"Name")) : GetCpuidBrand();
            details["manufacturer"] = row.count(L"Manufacturer") ? ToUtf8(row.at(L"Manufacturer")) : "";
            details["cores"] = row.count(L"NumberOfCores") ? std::stoi(ToUtf8(row.at(L"NumberOfCores"))) : 0;
            details["threads"] = row.count(L"NumberOfLogicalProcessors") ?
                std::stoi(ToUtf8(row.at(L"NumberOfLogicalProcessors"))) : 0;
            details["maxClockMHz"] = row.count(L"MaxClockSpeed") ? ToUtf8(row.at(L"MaxClockSpeed")) : "0";
            details["currentClockMHz"] = row.count(L"CurrentClockSpeed") ? ToUtf8(row.at(L"CurrentClockSpeed")) : "0";
        } else {
            result.name = GetCpuidBrand();
            details["brand"] = result.name;
        }
    } catch (const std::exception& e) {
        result.name = GetCpuidBrand();
        details["wmiError"] = e.what();
    }

    int logicalCores = std::thread::hardware_concurrency();
    details["logicalCoresDetected"] = logicalCores;
    details["cpuidBrand"] = GetCpuidBrand();

    result.testPassed = true;
    result.healthPercentage = "100%";
    result.scoreContribution = 100;

    if (runStressTest) {
        bool stressPassed = testing::RunCpuStressTest(15);
        details["stressTestPassed"] = stressPassed;
        details["stressDurationSec"] = 15;
        if (!stressPassed) {
            result.testPassed = false;
            result.healthPercentage = "60%";
            result.scoreContribution = 60;
            result.errorMessage = "CPU stress test failed or thermal throttling detected";
        }
    }

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
