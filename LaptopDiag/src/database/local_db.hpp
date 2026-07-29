#pragma once

#include <string>
#include <vector>
#include <optional>
#include <memory>
#include <nlohmann/json.hpp>
#include "cloud/api_client.hpp"
#include "hardware/hw_common.hpp"
#include "testing/grading.hpp"

namespace laptopdiag {

struct ScanRecord {
    int id = 0;
    std::string cloudId;
    std::string localUuid;
    std::string scanDate;
    std::string technicianName;
    std::string runtimeMode;
    std::string serialNumber;
    std::string manufacturer;
    std::string model;
    std::string gradeLetter;
    int gradeScore = 0;
    bool synced = false;
    std::string syncError;
    int retryCount = 0;
};

/**
 * @brief SQLite local database for offline operation.
 */
class LocalDatabase {
public:
    LocalDatabase();
    ~LocalDatabase();

    bool Initialize(const std::string& dbPath);
    void Close();

    bool SaveClient(const std::string& email, const std::string& companyName,
                    const std::string& jwtEncrypted, const std::string& refreshEncrypted);
    bool LoadClient(std::string& email, std::string& companyName,
                    std::string& jwtEncrypted, std::string& refreshEncrypted);
    void ClearClient();

    bool SaveSubscription(const CloudAPI::SubscriptionInfo& info);
    std::optional<CloudAPI::SubscriptionInfo> LoadSubscription();

    std::string SaveScan(const std::vector<ComponentResult>& results,
                         const GradeResult& grade, const std::string& runtimeMode,
                         const std::string& technician, const std::string& serial,
                         const std::string& manufacturer, const std::string& model);
    std::vector<ScanRecord> GetRecentScans(int limit = 10);
    std::vector<ScanRecord> GetAllScans(int page = 1, int limit = 50);
    std::optional<ScanRecord> GetScanByUuid(const std::string& uuid);
    void MarkScanSynced(const std::string& uuid, const std::string& cloudId);
    void UpdateScanSyncError(const std::string& uuid, const std::string& error, int retryCount);

    void QueuePendingScan(const std::string& uuid, const std::string& json);
    struct PendingScan {
        int id;
        std::string uuid;
        std::string json;
        int retryCount;
        std::string lastError;
    };
    std::vector<PendingScan> GetPendingScans();
    void RemovePendingScan(const std::string& uuid);
    int GetPendingCount() const;

    std::string GetSetting(const std::string& key, const std::string& defaultValue = "");
    void SetSetting(const std::string& key, const std::string& value);

    int GetScansThisMonth() const;

private:
    void CreateTables();
    std::string GenerateUuid();

    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace laptopdiag
