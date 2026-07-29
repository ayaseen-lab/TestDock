#include "cloud/sync_engine.hpp"
#include "core/environment.hpp"
#include "core/logger.hpp"

#include <thread>
#include <chrono>

namespace laptopdiag {

SyncEngine::SyncEngine(CloudAPI& api, LocalDatabase& db) : api_(api), db_(db) {}

SyncEngine::~SyncEngine() { Stop(); }

void SyncEngine::Start() {
    if (running_.load()) return;
    running_.store(true);
    syncThread_ = std::thread(&SyncEngine::SyncLoop, this);
}

void SyncEngine::Stop() {
    running_.store(false);
    if (syncThread_.joinable()) syncThread_.join();
}

void SyncEngine::SyncLoop() {
    while (running_.load()) {
        if (Environment::HasInternetConnection()) {
            AttemptSync();
        }
        for (int i = 0; i < SYNC_INTERVAL_SEC * 10 && running_.load(); ++i) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }
}

void SyncEngine::QueueScan(const ScanReport& report) {
    nlohmann::json j = {
        {"localUuid", report.localUuid},
        {"scanDate", report.scanDate},
        {"technicianName", report.technicianName},
        {"runtimeMode", report.runtimeMode},
        {"serialNumber", report.serialNumber},
        {"manufacturer", report.manufacturer},
        {"model", report.model},
        {"gradeLetter", report.gradeLetter},
        {"gradeScore", report.gradeScore},
        {"components", report.components}
    };
    db_.QueuePendingScan(report.localUuid, j.dump());
    {
        std::lock_guard<std::mutex> lock(mutex_);
        lastStatus_ = std::to_string(db_.GetPendingCount()) + " scans pending upload";
    }
}

void SyncEngine::AttemptSync() {
    auto pending = db_.GetPendingScans();
    for (const auto& p : pending) {
        if (p.retryCount >= MAX_RETRIES) continue;
        UploadPendingScan(p.uuid, p.json, p.retryCount);
    }

    std::lock_guard<std::mutex> lock(mutex_);
    int count = db_.GetPendingCount();
    lastStatus_ = count > 0 ? std::to_string(count) + " scans pending upload" : "All synced";
    if (statusCallback_) statusCallback_(lastStatus_);
}

void SyncEngine::ForceSync() { AttemptSync(); }

bool SyncEngine::UploadPendingScan(const std::string& uuid, const std::string& json, int retryCount) {
    try {
        auto j = nlohmann::json::parse(json);
        ScanReport report;
        report.localUuid = j.value("localUuid", uuid);
        report.scanDate = j.value("scanDate", "");
        report.technicianName = j.value("technicianName", "");
        report.runtimeMode = j.value("runtimeMode", "");
        report.serialNumber = j.value("serialNumber", "");
        report.manufacturer = j.value("manufacturer", "");
        report.model = j.value("model", "");
        report.gradeLetter = j.value("gradeLetter", "");
        report.gradeScore = j.value("gradeScore", 0);
        report.components = j.value("components", nlohmann::json{});

        if (api_.UploadScan(report)) {
            db_.MarkScanSynced(uuid, "cloud-" + uuid);
            db_.RemovePendingScan(uuid);
            LOG_INFO("Synced scan: " + uuid);
            return true;
        }
    } catch (const std::exception& e) {
        db_.UpdateScanSyncError(uuid, e.what(), retryCount + 1);
    }
    return false;
}

int SyncEngine::GetPendingCount() const { return db_.GetPendingCount(); }

std::string SyncEngine::GetLastSyncStatus() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return lastStatus_;
}

void SyncEngine::SetStatusCallback(std::function<void(const std::string&)> callback) {
    statusCallback_ = std::move(callback);
}

} // namespace laptopdiag
