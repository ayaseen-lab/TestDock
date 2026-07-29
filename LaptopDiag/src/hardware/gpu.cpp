#include "hardware/cpu.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"

namespace laptopdiag::hardware {

ComponentResult DetectGPU() {
    ComponentResult result;
    result.category = "GPU";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;
    nlohmann::json adapters = nlohmann::json::array();

    try {
        WmiQuery query(L"Win32_VideoController", {
            L"Name", L"AdapterRAM", L"DriverVersion", L"VideoProcessor", L"Status"
        });
        auto rows = query.Execute();

        for (const auto& row : rows) {
            nlohmann::json gpu;
            std::string name = row.count(L"Name") ? ToUtf8(row.at(L"Name")) : "GPU";
            gpu["name"] = name;
            if (row.count(L"AdapterRAM")) {
                uint64_t vram = std::stoull(ToUtf8(row.at(L"AdapterRAM")));
                gpu["vram"] = FormatBytes(vram);
            }
            if (row.count(L"DriverVersion")) gpu["driver"] = ToUtf8(row.at(L"DriverVersion"));
            adapters.push_back(gpu);
            result.detected = true;
            if (result.name.empty()) result.name = name;
        }
    } catch (...) {}

    details["adapters"] = adapters;
    result.healthPercentage = result.detected ? "100%" : "N/A";
    result.scoreContribution = result.detected ? 100 : 80;
    if (result.name.empty()) result.name = "Integrated Graphics";

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
