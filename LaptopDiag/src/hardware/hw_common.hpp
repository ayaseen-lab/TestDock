#pragma once

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

namespace laptopdiag {

/**
 * @brief Standardized hardware test result for a single component.
 */
struct ComponentResult {
    std::string name;
    std::string category;
    bool detected = false;
    bool testPassed = false;
    std::string healthPercentage = "N/A";
    std::string details;
    std::string errorMessage;
    int scoreContribution = 0;

    nlohmann::json ToJson() const;
    static ComponentResult FromJson(const nlohmann::json& j);
};

using ComponentStatus = ComponentResult;

} // namespace laptopdiag
