#pragma once

#include <string>
#include <vector>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include "cloud/api_client.hpp"
#include "database/local_db.hpp"

namespace laptopdiag {

/**
 * @brief Offline-first sync engine for pending scan uploads.
 */
class SyncEngine {
public:
    SyncEngine(CloudAPI& api, LocalDatabase& db);
    ~SyncEngine();

    void Start();
    void Stop();
    void QueueScan(const ScanReport& report);
    void AttemptSync();
    void ForceSync();

    int GetPendingCount() const;
    std::string GetLastSyncStatus() const;
    void SetStatusCallback(std::function<void(const std::string&)> callback);

private:
    void SyncLoop();
    bool UploadPendingScan(const std::string& uuid, const std::string& json, int retryCount);

    CloudAPI& api_;
    LocalDatabase& db_;
    std::atomic<bool> running_{false};
    std::thread syncThread_;
    mutable std::mutex mutex_;
    std::string lastStatus_;
    std::function<void(const std::string&)> statusCallback_;
    static constexpr int SYNC_INTERVAL_SEC = 30;
    static constexpr int MAX_RETRIES = 10;
};

} // namespace laptopdiag
