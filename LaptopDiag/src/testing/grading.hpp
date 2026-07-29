#pragma once

#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>
#include "core/environment.hpp"
#include "hardware/hw_common.hpp"

namespace laptopdiag {

struct GradeResult {
    char letter = 'F';
    int numericScore = 0;
    std::string label;
    bool isWinPE = false;
    std::vector<std::string> warnings;

    std::string GetDisplayGrade() const;
};

/**
 * @brief Calculates letter grades from component test results.
 */
class GradingEngine {
public:
    GradeResult Calculate(const std::vector<ComponentResult>& results, RuntimeMode mode);

private:
    int CalculateCPUScore(const ComponentResult& r) const;
    int CalculateRAMScore(const ComponentResult& r) const;
    int CalculateStorageScore(const ComponentResult& r) const;
    int CalculateDisplayScore(const ComponentResult& r) const;
    int CalculateBatteryScore(const ComponentResult& r) const;
    int CalculateGPUScore(const ComponentResult& r) const;
    int CalculateNetworkScore(const ComponentResult& r) const;
    int CalculatePortScore(const ComponentResult& r) const;
    int CalculateInputScore(const ComponentResult& r) const;

    const ComponentResult* FindByCategory(const std::vector<ComponentResult>& results,
                                            const std::string& category) const;
    char ScoreToLetter(int score) const;
    std::string LetterToLabel(char letter) const;
};

} // namespace laptopdiag
