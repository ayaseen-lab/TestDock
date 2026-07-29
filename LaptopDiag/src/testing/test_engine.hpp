#pragma once

#include <string>
#include <vector>
#include <optional>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include "hardware/hw_common.hpp"
#include "core/environment.hpp"

namespace laptopdiag {

enum class TestPhase {
    Idle,
    Detecting,
    StressTesting,
    ManualVerification,
    Complete,
    Cancelled
};

struct TestProgress {
    TestPhase phase = TestPhase::Idle;
    float overallProgress = 0.0f;
    std::string currentComponent;
    std::string currentAction;
    std::vector<ComponentResult> results;
};

/**
 * @brief Orchestrates hardware tests with background threading.
 */
class TestEngine {
public:
    TestEngine();
    ~TestEngine();

    void StartAllTests(RuntimeMode mode, bool includeStressTests = false);
    void Cancel();
    bool IsRunning() const { return running_.load(); }
    TestProgress GetProgress() const;

    void SetProgressCallback(std::function<void(const TestProgress&)> callback);

private:
    void RunTests(RuntimeMode mode, bool includeStressTests);
    void UpdateProgress(const std::string& component, const std::string& action, float progress);

    std::atomic<bool> running_{false};
    std::atomic<bool> cancelRequested_{false};
    std::thread workerThread_;
    mutable std::mutex mutex_;
    TestProgress progress_;
    std::function<void(const TestProgress&)> progressCallback_;
    RuntimeMode mode_ = RuntimeMode::NormalWindows;
};

} // namespace laptopdiag
