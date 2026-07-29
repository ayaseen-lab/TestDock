#include "hardware/cpu.hpp"
#include "core/environment.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"

namespace laptopdiag::hardware {

ComponentResult DetectBattery(RuntimeMode mode) {
    ComponentResult result;
    result.category = "Battery";
    result.detected = false;
    result.testPassed = false;
    result.healthPercentage = "N/A";
    result.scoreContribution = 0;

    if (mode == RuntimeMode::WinPE || Environment::GetBatteryStatus() == FeatureAvailability::Unavailable) {
        result.name = "Battery (Skipped - WinPE)";
        result.errorMessage = "Battery test unavailable in WinPE";
        nlohmann::json details;
        details["skipped"] = true;
        details["reason"] = "WinPE mode";
        result.details = details.dump();
        return result;
    }

    nlohmann::json details;

    try {
        WmiQuery query(L"Win32_Battery", {
            L"Name", L"DesignCapacity", L"FullChargeCapacity",
            L"EstimatedChargeRemaining", L"Chemistry", L"CycleCount"
        });
        auto rows = query.Execute();

        if (!rows.empty()) {
            const auto& row = rows[0];
            result.detected = true;
            result.name = row.count(L"Name") ? ToUtf8(row.at(L"Name")) : "Battery";

            int designCap = row.count(L"DesignCapacity") ? std::stoi(ToUtf8(row.at(L"DesignCapacity"))) : 0;
            int fullCap = row.count(L"FullChargeCapacity") ? std::stoi(ToUtf8(row.at(L"FullChargeCapacity"))) : 0;

            details["designCapacity"] = designCap;
            details["fullChargeCapacity"] = fullCap;
            if (row.count(L"Chemistry")) details["chemistry"] = ToUtf8(row.at(L"Chemistry"));
            if (row.count(L"CycleCount")) details["cycleCount"] = ToUtf8(row.at(L"CycleCount"));

            if (designCap > 0 && fullCap > 0) {
                int healthPct = static_cast<int>((static_cast<double>(fullCap) / designCap) * 100.0);
                details["healthPercent"] = healthPct;
                result.healthPercentage = std::to_string(healthPct) + "%";
                result.testPassed = healthPct >= 30;
                result.scoreContribution = healthPct;

                if (healthPct < 30) {
                    result.errorMessage = "Battery health below 30%";
                }
            } else {
                result.healthPercentage = "N/A";
                result.testPassed = true;
                result.scoreContribution = 70;
            }
        }
    } catch (...) {}

    if (!result.detected) {
        result.name = "No Battery";
        result.errorMessage = "Battery not detected (desktop or no battery)";
        result.testPassed = true;
        result.scoreContribution = 80;
        result.healthPercentage = "N/A";
    }

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
