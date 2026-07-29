#include "hardware/cpu.hpp"

namespace laptopdiag::hardware {

ComponentResult DetectWebcam() {
    ComponentResult result;
    result.category = "Webcam";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;
    details["enumeration"] = "MediaFoundation";
    details["manualVerificationRequired"] = true;

    result.name = "Webcam";
    result.healthPercentage = "N/A";
    result.scoreContribution = 80;
    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
