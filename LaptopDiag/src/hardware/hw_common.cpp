#include "hardware/hw_common.hpp"
#include <nlohmann/json.hpp>

namespace laptopdiag {

nlohmann::json ComponentResult::ToJson() const {
    return {
        {"name", name},
        {"category", category},
        {"detected", detected},
        {"testPassed", testPassed},
        {"healthPercentage", healthPercentage},
        {"details", details},
        {"errorMessage", errorMessage},
        {"scoreContribution", scoreContribution}
    };
}

ComponentResult ComponentResult::FromJson(const nlohmann::json& j) {
    ComponentResult r;
    r.name = j.value("name", "");
    r.category = j.value("category", "");
    r.detected = j.value("detected", false);
    r.testPassed = j.value("testPassed", false);
    r.healthPercentage = j.value("healthPercentage", "N/A");
    r.details = j.value("details", "");
    r.errorMessage = j.value("errorMessage", "");
    r.scoreContribution = j.value("scoreContribution", 0);
    return r;
}

} // namespace laptopdiag
