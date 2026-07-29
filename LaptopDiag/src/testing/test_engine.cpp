#include "testing/test_engine.hpp"
#include "hardware/cpu.hpp"
#include "core/logger.hpp"

namespace laptopdiag {

TestEngine::TestEngine() = default;

TestEngine::~TestEngine() {
    Cancel();
    if (workerThread_.joinable()) workerThread_.join();
}

void TestEngine::SetProgressCallback(std::function<void(const TestProgress&)> callback) {
    progressCallback_ = std::move(callback);
}

void TestEngine::UpdateProgress(const std::string& component, const std::string& action, float progress) {
    std::lock_guard<std::mutex> lock(mutex_);
    progress_.currentComponent = component;
    progress_.currentAction = action;
    progress_.overallProgress = progress;
    if (progressCallback_) progressCallback_(progress_);
}

void TestEngine::StartAllTests(RuntimeMode mode, bool includeStressTests) {
    if (running_.load()) return;
    cancelRequested_.store(false);
    running_.store(true);
    mode_ = mode;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        progress_ = TestProgress{};
        progress_.phase = TestPhase::Detecting;
    }

    if (workerThread_.joinable()) workerThread_.join();
    workerThread_ = std::thread(&TestEngine::RunTests, this, mode, includeStressTests);
}

void TestEngine::Cancel() {
    cancelRequested_.store(true);
}

TestProgress TestEngine::GetProgress() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return progress_;
}

void TestEngine::RunTests(RuntimeMode mode, bool includeStressTests) {
    std::vector<ComponentResult> results;

    struct TestEntry {
        std::string name;
        std::function<ComponentResult()> func;
        bool skipInWinPE;
    };

    std::vector<TestEntry> tests = {
        {"CPU", [&]() { return hardware::DetectCPU(includeStressTests); }, false},
        {"RAM", [&]() { return hardware::DetectMemory(includeStressTests); }, false},
        {"Storage", [&]() { return hardware::DetectStorage(includeStressTests); }, false},
        {"Display", [&]() { return hardware::DetectDisplay(); }, false},
        {"GPU", [&]() { return hardware::DetectGPU(); }, false},
        {"Battery", [&]() { return hardware::DetectBattery(mode); }, true},
        {"Network", [&]() { return hardware::DetectNetwork(); }, false},
        {"Ports", [&]() { return hardware::DetectPorts(); }, false},
        {"Audio", [&]() { return hardware::DetectAudio(); }, false},
        {"Input", [&]() { return hardware::DetectInput(); }, false},
        {"Webcam", [&]() { return hardware::DetectWebcam(); }, false},
        {"Thermal", [&]() { return hardware::DetectThermal(); }, false},
    };

    float step = 1.0f / static_cast<float>(tests.size());
    float progress = 0.0f;

    for (const auto& test : tests) {
        if (cancelRequested_.load()) {
            std::lock_guard<std::mutex> lock(mutex_);
            progress_.phase = TestPhase::Cancelled;
            break;
        }

        if (test.skipInWinPE && mode == RuntimeMode::WinPE && test.name == "Battery") {
            ComponentResult skipped;
            skipped.category = "Battery";
            skipped.name = "Battery (Skipped)";
            skipped.errorMessage = "Unavailable in WinPE";
            results.push_back(skipped);
            progress += step;
            UpdateProgress(test.name, "Skipped (WinPE)", progress);
            continue;
        }

        UpdateProgress(test.name, "Testing...", progress);
        LOG_INFO("Running test: " + test.name);

        try {
            auto result = test.func();
            results.push_back(result);
        } catch (const std::exception& e) {
            ComponentResult err;
            err.category = test.name;
            err.name = test.name;
            err.errorMessage = e.what();
            results.push_back(err);
        }

        progress += step;
        UpdateProgress(test.name, "Complete", progress);
    }

    {
        std::lock_guard<std::mutex> lock(mutex_);
        progress_.results = results;
        progress_.overallProgress = 1.0f;
        progress_.phase = cancelRequested_.load() ? TestPhase::Cancelled : TestPhase::Complete;
        if (progressCallback_) progressCallback_(progress_);
    }

    running_.store(false);
}

} // namespace laptopdiag
