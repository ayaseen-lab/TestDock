#include "hardware/cpu.hpp"
#include "utils/wmi_helper.hpp"
#include "utils/string_utils.hpp"

namespace laptopdiag::hardware {

ComponentResult DetectThermal() {
    ComponentResult result;
    result.category = "Thermal";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;

    try {
        WmiQuery query(L"MSAcpi_ThermalZoneTemperature", {L"CurrentTemperature"});
        auto rows = query.Execute();
        if (!rows.empty() && rows[0].count(L"CurrentTemperature")) {
            int tempKelvin = std::stoi(ToUtf8(rows[0].at(L"CurrentTemperature")));
            double tempC = (tempKelvin / 10.0) - 273.15;
            details["temperatureC"] = tempC;
            result.detected = true;
            result.name = "Thermal Sensors";
            result.healthPercentage = tempC < 85 ? "100%" : "70%";
            result.scoreContribution = tempC < 85 ? 100 : 70;
        }
    } catch (...) {}

    if (!result.detected) {
        result.name = "Thermal (N/A)";
        result.healthPercentage = "N/A";
        result.scoreContribution = 80;
    }

    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
