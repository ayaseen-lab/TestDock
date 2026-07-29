#include "testing/grading.hpp"
#include "utils/string_utils.hpp"

#include <algorithm>
#include <sstream>

namespace laptopdiag {

std::string GradeResult::GetDisplayGrade() const {
    std::string grade(1, letter);
    if (isWinPE) grade += "*";
    return grade;
}

const ComponentResult* GradingEngine::FindByCategory(
    const std::vector<ComponentResult>& results, const std::string& category) const {
    for (const auto& r : results) {
        if (r.category == category) return &r;
    }
    return nullptr;
}

int GradingEngine::CalculateCPUScore(const ComponentResult& r) const {
    if (!r.detected || !r.testPassed) return 30;
    return std::min(100, r.scoreContribution);
}

int GradingEngine::CalculateRAMScore(const ComponentResult& r) const {
    if (!r.detected || !r.testPassed) return 0;
    return 100;
}

int GradingEngine::CalculateStorageScore(const ComponentResult& r) const {
    if (!r.detected || !r.testPassed) return 20;
    return std::min(100, r.scoreContribution);
}

int GradingEngine::CalculateDisplayScore(const ComponentResult& r) const {
    if (!r.detected) return 40;
    return r.testPassed ? 100 : 60;
}

int GradingEngine::CalculateBatteryScore(const ComponentResult& r) const {
    if (!r.detected) return 80;
    try {
        if (!r.details.empty()) {
            auto j = nlohmann::json::parse(r.details);
            if (j.value("skipped", false)) return 0;
            if (j.contains("healthPercent")) {
                return std::min(100, j["healthPercent"].get<int>());
            }
        }
    } catch (...) {}
    if (!r.healthPercentage.empty() && r.healthPercentage != "N/A") {
        std::string pct = r.healthPercentage;
        pct.erase(std::remove(pct.begin(), pct.end(), '%'), pct.end());
        return std::stoi(pct);
    }
    return 70;
}

int GradingEngine::CalculateGPUScore(const ComponentResult& r) const {
    return r.detected ? 100 : 80;
}

int GradingEngine::CalculateNetworkScore(const ComponentResult& r) const {
    return r.detected ? 100 : 50;
}

int GradingEngine::CalculatePortScore(const ComponentResult& r) const {
    return r.detected ? 100 : 70;
}

int GradingEngine::CalculateInputScore(const ComponentResult& r) const {
    return r.testPassed ? 100 : 30;
}

char GradingEngine::ScoreToLetter(int score) const {
    if (score >= 90) return 'A';
    if (score >= 75) return 'B';
    if (score >= 60) return 'C';
    if (score >= 40) return 'D';
    return 'F';
}

std::string GradingEngine::LetterToLabel(char letter) const {
    switch (letter) {
        case 'A': return "Excellent";
        case 'B': return "Good Condition";
        case 'C': return "Fair";
        case 'D': return "Poor";
        default: return "Fail";
    }
}

GradeResult GradingEngine::Calculate(const std::vector<ComponentResult>& results, RuntimeMode mode) {
    GradeResult grade;
    grade.isWinPE = (mode == RuntimeMode::WinPE);

    const auto* cpu = FindByCategory(results, "CPU");
    const auto* ram = FindByCategory(results, "RAM");
    const auto* storage = FindByCategory(results, "Storage");
    const auto* display = FindByCategory(results, "Display");
    const auto* battery = FindByCategory(results, "Battery");
    const auto* gpu = FindByCategory(results, "GPU");
    const auto* network = FindByCategory(results, "Network");
    const auto* ports = FindByCategory(results, "Ports");
    const auto* input = FindByCategory(results, "Input");

    if (ram && (!ram->detected || !ram->testPassed)) {
        grade.letter = 'F';
        grade.numericScore = 0;
        grade.label = "Fail - RAM Error";
        grade.warnings.push_back("RAM test failure - automatic F");
        return grade;
    }

    if (storage && storage->detected && !storage->testPassed) {
        grade.letter = 'F';
        grade.numericScore = 0;
        grade.label = "Fail - Storage SMART Failure";
        grade.warnings.push_back("Storage SMART failure - automatic F");
        return grade;
    }

    double cpuW = 0.20, ramW = 0.15, storageW = 0.20, displayW = 0.15;
    double batteryW = 0.15, gpuW = 0.05, networkW = 0.025, portsW = 0.025, inputW = 0.05;

    if (mode == RuntimeMode::WinPE) {
        batteryW = 0.0;
        double redist = 0.15 / 8.0;
        cpuW += redist; ramW += redist; storageW += redist; displayW += redist;
        gpuW += redist; networkW += redist; portsW += redist; inputW += redist;
        grade.warnings.push_back("Battery not tested (WinPE)");
    }

    int cpuScore = cpu ? CalculateCPUScore(*cpu) : 50;
    int ramScore = ram ? CalculateRAMScore(*ram) : 50;
    int storageScore = storage ? CalculateStorageScore(*storage) : 50;
    int displayScore = display ? CalculateDisplayScore(*display) : 50;
    int batteryScore = battery ? CalculateBatteryScore(*battery) : 0;
    int gpuScore = gpu ? CalculateGPUScore(*gpu) : 80;
    int networkScore = network ? CalculateNetworkScore(*network) : 50;
    int portScore = ports ? CalculatePortScore(*ports) : 70;
    int inputScore = input ? CalculateInputScore(*input) : 50;

    double total = cpuScore * cpuW + ramScore * ramW + storageScore * storageW +
                   displayScore * displayW + batteryScore * batteryW +
                   gpuScore * gpuW + networkScore * (networkW + portsW) +
                   inputScore * inputW;

    grade.numericScore = static_cast<int>(total + 0.5);
    grade.letter = ScoreToLetter(grade.numericScore);
    grade.label = LetterToLabel(grade.letter);

    if (input && input->detected && !input->testPassed) {
        if (grade.letter < 'D') grade.letter = 'D';
        grade.warnings.push_back("Keyboard failure - grade capped at D");
    }

    if (battery && battery->detected && mode == RuntimeMode::NormalWindows) {
        int batHealth = CalculateBatteryScore(*battery);
        if (batHealth < 30 && grade.letter > 'C') {
            grade.letter = 'C';
            grade.warnings.push_back("Battery health below 30% - grade capped at C");
        }
    }

    if (network && !network->detected && grade.letter > 'B') {
        grade.letter = 'B';
        grade.warnings.push_back("No WiFi detected - grade capped at B");
    }

    if (display && display->detected && !display->testPassed && grade.letter > 'C') {
        grade.letter = 'C';
        grade.warnings.push_back("Display issues - grade capped at C");
    }

    if (cpu && (!cpu->detected || !cpu->testPassed) && grade.letter > 'D') {
        grade.letter = 'D';
        grade.warnings.push_back("CPU issues - grade capped at D");
    }

    grade.numericScore = static_cast<int>(total + 0.5);
    return grade;
}

} // namespace laptopdiag
