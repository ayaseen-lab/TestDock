#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <atomic>
#include <mutex>
#include "core/environment.hpp"
#include "hardware/hw_common.hpp"
#include "testing/test_engine.hpp"
#include "testing/grading.hpp"
#include "cloud/api_client.hpp"
#include "database/local_db.hpp"
#include "cloud/sync_engine.hpp"

namespace laptopdiag {

enum class AppState {
    Splash,
    Login,
    Dashboard,
    Testing,
    Results,
    History,
    Subscription,
    Settings,
    OfflineBlocked
};

/**
 * @brief Main application controller and state machine.
 */
class Application {
public:
    Application();
    ~Application();

    void Initialize();
    void Update(float deltaTime);
    void Render();

    void SetState(AppState state);
    AppState GetState() const { return state_; }

    RuntimeMode GetRuntimeMode() const { return runtimeMode_; }
    CloudAPI& GetApiClient() { return apiClient_; }
    LocalDatabase& GetDatabase() { return database_; }
    SyncEngine& GetSyncEngine() { return syncEngine_; }
    TestEngine& GetTestEngine() { return testEngine_; }

    void StartNewScan();
    void CancelScan();
    const std::vector<ComponentResult>& GetLastResults() const { return lastResults_; }
    const GradeResult& GetLastGrade() const { return lastGrade_; }
    std::string GetLastScanUuid() const { return lastScanUuid_; }

    bool IsLoggedIn() const;
    void OnLoginSuccess();
    void OnLogout();

    std::string GetErrorMessage() const { return errorMessage_; }
    void SetErrorMessage(const std::string& msg) { errorMessage_ = msg; }

private:
    void RenderWinPEBanner();
    void SaveScanResults();
    void CheckSubscriptionBeforeScan();

    AppState state_ = AppState::Splash;
    AppState previousState_ = AppState::Splash;
    RuntimeMode runtimeMode_ = RuntimeMode::NormalWindows;
    float splashTimer_ = 0.0f;

    CloudAPI apiClient_;
    LocalDatabase database_;
    SyncEngine syncEngine_;
    TestEngine testEngine_;

    std::vector<ComponentResult> lastResults_;
    GradeResult lastGrade_;
    std::string lastScanUuid_;
    std::string errorMessage_;

    std::atomic<bool> scanRunning_{false};
    std::mutex resultsMutex_;
};

} // namespace laptopdiag
