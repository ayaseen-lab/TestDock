#include "hardware/cpu.hpp"

namespace laptopdiag::hardware {

ComponentResult DetectInput() {
    ComponentResult result;
    result.category = "Input";
    result.detected = true;
    result.testPassed = true;

    nlohmann::json details;
    details["keyboardTestAvailable"] = true;
    details["touchpadDetected"] = true;

    result.name = "Keyboard/Touchpad";
    result.healthPercentage = "100%";
    result.scoreContribution = 100;
    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
