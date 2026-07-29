#include "database/local_db.hpp"
#include "core/logger.hpp"
#include "utils/string_utils.hpp"

#include <sqlite3.h>
#include <random>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <filesystem>

namespace laptopdiag {

struct LocalDatabase::Impl {
    sqlite3* db = nullptr;
};

LocalDatabase::LocalDatabase() : impl_(std::make_unique<Impl>()) {}

LocalDatabase::~LocalDatabase() { Close(); }

bool LocalDatabase::Initialize(const std::string& dbPath) {
    std::filesystem::create_directories(std::filesystem::path(dbPath).parent_path());

    if (sqlite3_open(dbPath.c_str(), &impl_->db) != SQLITE_OK) {
        LOG_ERROR("Failed to open database");
        return false;
    }

    CreateTables();
    return true;
}

void LocalDatabase::Close() {
    if (impl_->db) {
        sqlite3_close(impl_->db);
        impl_->db = nullptr;
    }
}

void LocalDatabase::CreateTables() {
    const char* sql = R"(
        CREATE TABLE IF NOT EXISTS clients (
            id INTEGER PRIMARY KEY,
            email TEXT UNIQUE NOT NULL,
            company_name TEXT,
            jwt_token TEXT,
            refresh_token TEXT,
            logged_in_at TIMESTAMP
        );
        CREATE TABLE IF NOT EXISTS subscriptions (
            id INTEGER PRIMARY KEY,
            client_id INTEGER,
            tier_name TEXT,
            total_quota INTEGER,
            used_quota INTEGER,
            expiry_date TEXT,
            cached_at TIMESTAMP
        );
        CREATE TABLE IF NOT EXISTS scans (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            cloud_id TEXT,
            local_uuid TEXT UNIQUE NOT NULL,
            scan_date TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            technician_name TEXT,
            runtime_mode TEXT,
            serial_number TEXT,
            manufacturer TEXT,
            model TEXT,
            grade_letter TEXT,
            grade_score INTEGER,
            cpu_data TEXT, ram_data TEXT, storage_data TEXT, display_data TEXT,
            battery_data TEXT, gpu_data TEXT, network_data TEXT, ports_data TEXT,
            audio_data TEXT, input_data TEXT, webcam_data TEXT,
            report_pdf_path TEXT, qr_code_path TEXT,
            synced BOOLEAN DEFAULT 0, sync_error TEXT, retry_count INTEGER DEFAULT 0
        );
        CREATE TABLE IF NOT EXISTS pending_queue (
            id INTEGER PRIMARY KEY AUTOINCREMENT,
            scan_uuid TEXT NOT NULL,
            scan_json TEXT NOT NULL,
            created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
            retry_count INTEGER DEFAULT 0,
            last_error TEXT
        );
        CREATE TABLE IF NOT EXISTS settings (
            key TEXT PRIMARY KEY,
            value TEXT
        );
    )";

    char* errMsg = nullptr;
    sqlite3_exec(impl_->db, sql, nullptr, nullptr, &errMsg);
    if (errMsg) {
        LOG_ERROR(std::string("DB schema error: ") + errMsg);
        sqlite3_free(errMsg);
    }
}

std::string LocalDatabase::GenerateUuid() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 15);
    static std::uniform_int_distribution<> dis2(8, 11);

    std::ostringstream oss;
    oss << std::hex;
    for (int i = 0; i < 8; i++) oss << dis(gen);
    oss << "-";
    for (int i = 0; i < 4; i++) oss << dis(gen);
    oss << "-4";
    for (int i = 0; i < 3; i++) oss << dis(gen);
    oss << "-";
    oss << dis2(gen);
    for (int i = 0; i < 3; i++) oss << dis(gen);
    oss << "-";
    for (int i = 0; i < 12; i++) oss << dis(gen);
    return oss.str();
}

bool LocalDatabase::SaveClient(const std::string& email, const std::string& companyName,
                                const std::string& jwtEncrypted, const std::string& refreshEncrypted) {
    sqlite3_exec(impl_->db, "DELETE FROM clients", nullptr, nullptr, nullptr);

    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO clients (email, company_name, jwt_token, refresh_token, logged_in_at) VALUES (?, ?, ?, ?, datetime('now'))";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, email.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, companyName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, jwtEncrypted.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, refreshEncrypted.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

bool LocalDatabase::LoadClient(std::string& email, std::string& companyName,
                                std::string& jwtEncrypted, std::string& refreshEncrypted) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT email, company_name, jwt_token, refresh_token FROM clients LIMIT 1";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        email = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        companyName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        jwtEncrypted = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        refreshEncrypted = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        found = true;
    }
    sqlite3_finalize(stmt);
    return found;
}

void LocalDatabase::ClearClient() {
    sqlite3_exec(impl_->db, "DELETE FROM clients", nullptr, nullptr, nullptr);
}

bool LocalDatabase::SaveSubscription(const CloudAPI::SubscriptionInfo& info) {
    sqlite3_exec(impl_->db, "DELETE FROM subscriptions", nullptr, nullptr, nullptr);
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO subscriptions (tier_name, total_quota, used_quota, expiry_date, cached_at) VALUES (?, ?, ?, ?, datetime('now'))";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) != SQLITE_OK) return false;

    sqlite3_bind_text(stmt, 1, info.tierName.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 2, info.totalQuota);
    sqlite3_bind_int(stmt, 3, info.usedQuota);
    sqlite3_bind_text(stmt, 4, info.expiryDate.c_str(), -1, SQLITE_TRANSIENT);

    bool ok = sqlite3_step(stmt) == SQLITE_DONE;
    sqlite3_finalize(stmt);
    return ok;
}

std::optional<CloudAPI::SubscriptionInfo> LocalDatabase::LoadSubscription() {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT tier_name, total_quota, used_quota, expiry_date FROM subscriptions ORDER BY cached_at DESC LIMIT 1";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) != SQLITE_OK) return std::nullopt;

    std::optional<CloudAPI::SubscriptionInfo> info;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        CloudAPI::SubscriptionInfo sub;
        sub.tierName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
        sub.totalQuota = sqlite3_column_int(stmt, 1);
        sub.usedQuota = sqlite3_column_int(stmt, 2);
        sub.expiryDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        sub.remainingQuota = sub.totalQuota - sub.usedQuota;
        sub.isActive = true;
        info = sub;
    }
    sqlite3_finalize(stmt);
    return info;
}

std::string LocalDatabase::SaveScan(const std::vector<ComponentResult>& results,
                                     const GradeResult& grade, const std::string& runtimeMode,
                                     const std::string& technician, const std::string& serial,
                                     const std::string& manufacturer, const std::string& model) {
    std::string uuid = GenerateUuid();

    auto findData = [&](const std::string& cat) -> std::string {
        for (const auto& r : results) {
            if (r.category == cat) return r.details;
        }
        return "{}";
    };

    sqlite3_stmt* stmt = nullptr;
    const char* sql = R"(
        INSERT INTO scans (local_uuid, technician_name, runtime_mode, serial_number,
            manufacturer, model, grade_letter, grade_score,
            cpu_data, ram_data, storage_data, display_data, battery_data,
            gpu_data, network_data, ports_data, audio_data, input_data, webcam_data)
        VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)
    )";

    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) != SQLITE_OK) return "";

    std::string gradeStr = grade.GetDisplayGrade();
    sqlite3_bind_text(stmt, 1, uuid.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, technician.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, runtimeMode.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, serial.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, manufacturer.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, model.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 7, gradeStr.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 8, grade.numericScore);
    sqlite3_bind_text(stmt, 9, findData("CPU").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 10, findData("RAM").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 11, findData("Storage").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 12, findData("Display").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 13, findData("Battery").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 14, findData("GPU").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 15, findData("Network").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 16, findData("Ports").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 17, findData("Audio").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 18, findData("Input").c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 19, findData("Webcam").c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(stmt) != SQLITE_DONE) uuid.clear();
    sqlite3_finalize(stmt);
    return uuid;
}

std::vector<ScanRecord> LocalDatabase::GetRecentScans(int limit) {
    return GetAllScans(1, limit);
}

std::vector<ScanRecord> LocalDatabase::GetAllScans(int page, int limit) {
    std::vector<ScanRecord> records;
    int offset = (page - 1) * limit;

    sqlite3_stmt* stmt = nullptr;
    std::string sql = "SELECT id, cloud_id, local_uuid, scan_date, technician_name, runtime_mode, "
                      "serial_number, manufacturer, model, grade_letter, grade_score, synced "
                      "FROM scans ORDER BY scan_date DESC LIMIT ? OFFSET ?";
    if (sqlite3_prepare_v2(impl_->db, sql.c_str(), -1, &stmt, nullptr) != SQLITE_OK) return records;

    sqlite3_bind_int(stmt, 1, limit);
    sqlite3_bind_int(stmt, 2, offset);

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ScanRecord r;
        r.id = sqlite3_column_int(stmt, 0);
        if (sqlite3_column_text(stmt, 1)) r.cloudId = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        r.localUuid = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        r.scanDate = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
        if (sqlite3_column_text(stmt, 4)) r.technicianName = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        r.runtimeMode = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 5));
        if (sqlite3_column_text(stmt, 6)) r.serialNumber = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 6));
        r.manufacturer = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 7));
        r.model = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 8));
        r.gradeLetter = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 9));
        r.gradeScore = sqlite3_column_int(stmt, 10);
        r.synced = sqlite3_column_int(stmt, 11) != 0;
        records.push_back(r);
    }
    sqlite3_finalize(stmt);
    return records;
}

void LocalDatabase::MarkScanSynced(const std::string& uuid, const std::string& cloudId) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE scans SET synced = 1, cloud_id = ? WHERE local_uuid = ?";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, cloudId.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, uuid.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

void LocalDatabase::QueuePendingScan(const std::string& uuid, const std::string& json) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT INTO pending_queue (scan_uuid, scan_json) VALUES (?, ?)";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, uuid.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, json.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

std::vector<LocalDatabase::PendingScan> LocalDatabase::GetPendingScans() {
    std::vector<PendingScan> pending;
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "SELECT id, scan_uuid, scan_json, retry_count, last_error FROM pending_queue";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) != SQLITE_OK) return pending;

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        PendingScan p;
        p.id = sqlite3_column_int(stmt, 0);
        p.uuid = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
        p.json = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
        p.retryCount = sqlite3_column_int(stmt, 3);
        if (sqlite3_column_text(stmt, 4)) p.lastError = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 4));
        pending.push_back(p);
    }
    sqlite3_finalize(stmt);
    return pending;
}

void LocalDatabase::RemovePendingScan(const std::string& uuid) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "DELETE FROM pending_queue WHERE scan_uuid = ?";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, uuid.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

int LocalDatabase::GetPendingCount() const {
    sqlite3_stmt* stmt = nullptr;
    int count = 0;
    if (sqlite3_prepare_v2(impl_->db, "SELECT COUNT(*) FROM pending_queue", -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) count = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
    }
    return count;
}

std::string LocalDatabase::GetSetting(const std::string& key, const std::string& defaultValue) {
    sqlite3_stmt* stmt = nullptr;
    if (sqlite3_prepare_v2(impl_->db, "SELECT value FROM settings WHERE key = ?", -1, &stmt, nullptr) != SQLITE_OK)
        return defaultValue;
    sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
    std::string value = defaultValue;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        value = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0));
    }
    sqlite3_finalize(stmt);
    return value;
}

void LocalDatabase::SetSetting(const std::string& key, const std::string& value) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "INSERT OR REPLACE INTO settings (key, value) VALUES (?, ?)";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, key.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_text(stmt, 2, value.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

int LocalDatabase::GetScansThisMonth() const {
    sqlite3_stmt* stmt = nullptr;
    int count = 0;
    const char* sql = "SELECT COUNT(*) FROM scans WHERE strftime('%Y-%m', scan_date) = strftime('%Y-%m', 'now')";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) count = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
    }
    return count;
}

std::optional<ScanRecord> LocalDatabase::GetScanByUuid(const std::string& uuid) {
    auto all = GetAllScans(1, 1000);
    for (const auto& r : all) {
        if (r.localUuid == uuid) return r;
    }
    return std::nullopt;
}

void LocalDatabase::UpdateScanSyncError(const std::string& uuid, const std::string& error, int retryCount) {
    sqlite3_stmt* stmt = nullptr;
    const char* sql = "UPDATE scans SET sync_error = ?, retry_count = ? WHERE local_uuid = ?";
    if (sqlite3_prepare_v2(impl_->db, sql, -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, error.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(stmt, 2, retryCount);
        sqlite3_bind_text(stmt, 3, uuid.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

} // namespace laptopdiag
