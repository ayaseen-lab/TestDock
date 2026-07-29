#pragma once

#include <string>
#include <vector>
#include <optional>
#include <nlohmann/json.hpp>

namespace laptopdiag {

struct ScanSummary {
    std::string scanId;
    std::string localUuid;
    std::string scanDate;
    std::string manufacturer;
    std::string model;
    std::string gradeLetter;
    int gradeScore = 0;
    std::string runtimeMode;
};

struct ScanReport {
    std::string scanId;
    std::string localUuid;
    std::string scanDate;
    std::string technicianName;
    std::string runtimeMode;
    std::string serialNumber;
    std::string manufacturer;
    std::string model;
    std::string gradeLetter;
    int gradeScore = 0;
    nlohmann::json components;
    std::string reportUrl;
};

/**
 * @brief HTTP client for cloud backend API.
 */
class CloudAPI {
public:
    CloudAPI();

    bool Login(const std::string& email, const std::string& password);
    bool Register(const std::string& email, const std::string& password,
                  const std::string& companyName);
    void Logout();
    bool RefreshToken();

    struct SubscriptionInfo {
        std::string tierName;
        int totalQuota = 0;
        int usedQuota = 0;
        int remainingQuota = 0;
        std::string expiryDate;
        bool isActive = false;
    };

    std::optional<SubscriptionInfo> GetSubscription();
    bool CheckQuota();

    bool UploadScan(const ScanReport& report);
    std::vector<ScanSummary> GetScanHistory(int page = 1, int limit = 50);
    std::optional<ScanReport> GetScanById(const std::string& scanId);

    bool Ping();

    void SetBaseUrl(const std::string& url);
    std::string GetBaseUrl() const { return baseUrl_; }
    void SetTokens(const std::string& jwt, const std::string& refresh);
    std::string GetJwtToken() const { return jwtToken_; }
    std::string GetRefreshToken() const { return refreshToken_; }
    bool HasValidToken() const;

private:
    std::string baseUrl_ = "https://api.laptopdiag.com/v1";
    std::string jwtToken_;
    std::string refreshToken_;

    nlohmann::json MakeRequest(const std::string& method, const std::string& endpoint,
                               const nlohmann::json& body = {},
                               bool requireAuth = true);
    bool ValidateHttpsUrl(const std::string& url) const;
};

} // namespace laptopdiag
