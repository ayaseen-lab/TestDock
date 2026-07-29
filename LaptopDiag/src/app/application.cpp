#include "app/application.hpp"
#include "ui/screens/screens.hpp"
#include "ui/theme.hpp"
#include "ui/widgets/widgets.hpp"
#include "testing/test_engine.hpp"
#include "testing/grading.hpp"
#include "cloud/auth_manager.hpp"
#include "cloud/subscription.hpp"
#include "app/config.hpp"
#include "core/logger.hpp"
#include "reports/report_generator.hpp"
#include "reports/qr_generator.hpp"

#include <imgui.h>

namespace laptopdiag {

static bool g_scanActive = false;

Application::Application()
    : syncEngine_(apiClient_, database_) {}

Application::~Application() {
    syncEngine_.Stop();
}

void Application::Initialize() {
    runtimeMode_ = Environment::Detect();
    LOG_INFO("Runtime mode: " + std::string(runtimeMode_ == RuntimeMode::WinPE ? "WinPE" : "Normal Windows"));
    LOG_INFO("OS: " + Environment::GetOSVersion());

    std::string dataDir = Environment::GetDataDirectory();
    Logger::Instance().Initialize(dataDir + "\\laptopdiag.log");
    Config::Instance().Load();
    apiClient_.SetBaseUrl(Config::Instance().GetApiBaseUrl());
    database_.Initialize(dataDir + "\\laptopdiag.db");

    AuthManager auth(database_);
    std::string email, jwt, refresh;
    if (auth.LoadTokens(email, jwt, refresh)) {
        apiClient_.SetTokens(jwt, refresh);
        if (auth.IsTokenExpired()) {
            apiClient_.RefreshToken();
        }
        state_ = AppState::Dashboard;
    } else if (Config::Instance().GetOfflineMode()) {
        state_ = AppState::Dashboard;
    } else if (!Environment::HasInternetConnection()) {
        state_ = AppState::OfflineBlocked;
    } else {
        state_ = AppState::Login;
    }

    syncEngine_.Start();
    splashTimer_ = 0.0f;
}

void Application::SetState(AppState state) {
    previousState_ = state_;
    state_ = state;
}

bool Application::IsLoggedIn() const {
    return apiClient_.HasValidToken() || Config::Instance().GetOfflineMode();
}

void Application::OnLoginSuccess() {
    state_ = AppState::Dashboard;
    errorMessage_.clear();
}

void Application::OnLogout() {
    apiClient_.Logout();
    AuthManager auth(database_);
    auth.ClearTokens();
    state_ = AppState::Login;
}

void Application::CheckSubscriptionBeforeScan() {
    SubscriptionManager subMgr(apiClient_, database_);
    std::string blockReason;
    if (!subMgr.CanStartScan(blockReason)) {
        errorMessage_ = blockReason;
        state_ = AppState::Dashboard;
        ui::ShowNotification(blockReason, ui::GetThemeColors().danger, 5.0f);
        g_scanActive = false;
        return;
    }
    subMgr.IncrementUsedQuota();
}

void Application::StartNewScan() {
    if (g_scanActive) return;

    std::string blockReason;
    SubscriptionManager subMgr(apiClient_, database_);
    if (!subMgr.CanStartScan(blockReason)) {
        errorMessage_ = blockReason;
        ui::ShowNotification(blockReason, ui::GetThemeColors().danger, 5.0f);
        return;
    }

    g_scanActive = true;
    scanRunning_.store(true);
    state_ = AppState::Testing;

    subMgr.IncrementUsedQuota();

    testEngine_.SetProgressCallback([this](const TestProgress& progress) {
        if (progress.phase == TestPhase::Complete) {
            std::lock_guard<std::mutex> lock(resultsMutex_);
            lastResults_ = progress.results;

            GradingEngine grader;
            lastGrade_ = grader.Calculate(lastResults_, runtimeMode_);

            lastScanUuid_ = SaveScanResults();

            ScanReport report;
            report.localUuid = lastScanUuid_;
            report.scanDate = "";
            report.technicianName = Config::Instance().GetTechnicianName();
            report.runtimeMode = runtimeMode_ == RuntimeMode::WinPE ? "WinPE" : "NormalWindows";
            report.serialNumber = Environment::GetSerialNumber();
            report.manufacturer = Environment::GetManufacturer();
            report.model = Environment::GetModel();
            report.gradeLetter = lastGrade_.GetDisplayGrade();
            report.gradeScore = lastGrade_.numericScore;
            for (const auto& r : lastResults_) {
                report.components[r.category] = r.ToJson();
            }
            report.reportUrl = "https://portal.laptopdiag.com/report/" + lastScanUuid_;

            std::string qrPath = Environment::GetDataDirectory() + "\\qr_" + lastScanUuid_ + ".png";
            QrGenerator::GeneratePng(report.reportUrl, qrPath);

            if (Environment::HasInternetConnection()) {
                syncEngine_.QueueScan(report);
                syncEngine_.ForceSync();
            } else {
                syncEngine_.QueueScan(report);
            }

            scanRunning_.store(false);
            g_scanActive = false;
            SetState(AppState::Results);
        }
    });

    testEngine_.StartAllTests(runtimeMode_, false);
}

void Application::CancelScan() {
    testEngine_.Cancel();
    scanRunning_.store(false);
    g_scanActive = false;
}

std::string Application::SaveScanResults() {
    return database_.SaveScan(
        lastResults_, lastGrade_,
        runtimeMode_ == RuntimeMode::WinPE ? "WinPE" : "NormalWindows",
        Config::Instance().GetTechnicianName(),
        Environment::GetSerialNumber(),
        Environment::GetManufacturer(),
        Environment::GetModel());
}

void Application::RenderWinPEBanner() {
    if (runtimeMode_ != RuntimeMode::WinPE) return;

    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.8f, 0.5f, 0.1f, 0.9f));
    ImGui::BeginChild("WinPEBanner", ImVec2(-1, 30), false);
    ImGui::Text("⚠ WINPE MODE — Battery & Software tests unavailable");
    ImGui::EndChild();
    ImGui::PopStyleColor();
}

void Application::Update(float deltaTime) {
    if (state_ == AppState::Splash) {
        splashTimer_ += deltaTime;
        if (splashTimer_ >= 2.0f) {
            if (IsLoggedIn()) state_ = AppState::Dashboard;
            else if (!Environment::HasInternetConnection() && !Config::Instance().GetOfflineMode())
                state_ = AppState::OfflineBlocked;
            else if (!IsLoggedIn()) state_ = AppState::Login;
            else state_ = AppState::Dashboard;
        }
    }
}

void Application::Render() {
    RenderWinPEBanner();
    ui::RenderNotifications();

    switch (state_) {
        case AppState::Splash: {
            ImVec2 center = ImGui::GetMainViewport()->GetCenter();
            ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::SetNextWindowSize(ImVec2(400, 200));
            ImGui::Begin("Splash", nullptr,
                         ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar);
            if (ImFont* f = ui::GetFontBold()) ImGui::PushFont(f);
            ImGui::Text("LaptopDiag");
            if (ImFont* f = ui::GetFontBold()) ImGui::PopFont();
            ImGui::Spacing();
            ImGui::Text("Detecting environment...");
            ui::RenderProgressRing(splashTimer_ / 2.0f, 30.0f, ui::GetThemeColors().primary);
            ImGui::End();
            break;
        }
        case AppState::Login:
            ui::RenderLoginScreen(*this);
            break;
        case AppState::Dashboard:
            ui::RenderDashboardScreen(*this);
            break;
        case AppState::Testing:
            ui::RenderTestingScreen(*this);
            break;
        case AppState::Results:
            ui::RenderResultsScreen(*this);
            break;
        case AppState::History:
            ui::RenderHistoryScreen(*this);
            break;
        case AppState::Subscription:
            ui::RenderSubscriptionScreen(*this);
            break;
        case AppState::Settings:
            ui::RenderSettingsScreen(*this);
            break;
        case AppState::OfflineBlocked: {
            ImVec2 center = ImGui::GetMainViewport()->GetCenter();
            ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
            ImGui::Begin("Offline", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
            ImGui::Text("No internet connection and no cached credentials.");
            if (Config::Instance().GetOfflineMode()) {
                if (ImGui::Button("Continue Offline")) state_ = AppState::Dashboard;
            }
            ImGui::End();
            break;
        }
    }
}

} // namespace laptopdiag
