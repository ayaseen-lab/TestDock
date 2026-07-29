#include "hardware/cpu.hpp"

#include <mmsystem.h>

#pragma comment(lib, "winmm.lib")

namespace laptopdiag::hardware {

ComponentResult DetectAudio() {
    ComponentResult result;
    result.category = "Audio";
    result.detected = false;
    result.testPassed = true;

    nlohmann::json details;
    int outputs = waveOutGetNumDevs();
    int inputs = waveInGetNumDevs();

    details["speakerDevices"] = outputs;
    details["microphoneDevices"] = inputs;
    details["manualVerificationRequired"] = true;

    result.detected = outputs > 0;
    result.name = outputs > 0 ? "Audio System" : "No Audio";
    result.healthPercentage = result.detected ? "100%" : "0%";
    result.scoreContribution = result.detected ? 100 : 0;
    result.details = details.dump();
    return result;
}

} // namespace laptopdiag::hardware
