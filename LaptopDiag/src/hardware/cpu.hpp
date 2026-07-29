#pragma once

#include "hardware/hw_common.hpp"
#include "core/environment.hpp"

namespace laptopdiag::hardware {

ComponentResult DetectCPU(bool runStressTest = false);
ComponentResult DetectMemory(bool runStressTest = false);
ComponentResult DetectStorage(bool runBenchmark = false);
ComponentResult DetectDisplay();
ComponentResult DetectGPU();
ComponentResult DetectBattery(RuntimeMode mode);
ComponentResult DetectNetwork();
ComponentResult DetectPorts();
ComponentResult DetectAudio();
ComponentResult DetectInput();
ComponentResult DetectWebcam();
ComponentResult DetectThermal();

} // namespace laptopdiag::hardware
