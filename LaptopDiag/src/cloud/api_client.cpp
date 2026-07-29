#include "cloud/api_client.hpp"
#include "core/logger.hpp"
#include "utils/string_utils.hpp"

#include <cpr/cpr.h>
#include <chrono>

namespace laptopdiag {

CloudAPI::CloudAPI() = default;

bool CloudAPI::ValidateHttpsUrl(const std::string& url) const {
    return url.rfind("https://", 0) == 0;
}

void CloudAPI::SetBaseUrl(const std::string& url) {
    if (ValidateHttpsUrl(url)) baseUrl_ = url;
}

void CloudAPI::SetTokens(const std::string& jwt, const std::string& refresh) {
    jwtToken_ = jwt;
    refreshToken_ = refresh;
}

bool CloudAPI::HasValidToken() const {
    return !jwtToken_.empty();
}

nlohmann::json CloudAPI::MakeRequest(const std::string& method, const std::string& endpoint,
                                      const nlohmann::json& body, bool requireAuth) {
    if (!ValidateHttpsUrl(baseUrl_)) {
        LOG_ERROR("Rejected non-HTTPS API URL");
        return {{"error", "HTTPS required"}};
    }

    cpr::Header headers = {{"Content-Type", "application/json"}};
    if (requireAuth && !jwtToken_.empty()) {
        headers["Authorization"] = "Bearer " + jwtToken_;
    }

    std::string url = baseUrl_ + endpoint;
    cpr::Response response;

    if (method == "GET") {
        response = cpr::Get(cpr::Url{url}, headers, cpr::Timeout{15000});
    } else if (method == "POST") {
        response = cpr::Post(cpr::Url{url}, headers, cpr::Body{body.dump()}, cpr::Timeout{15000});
    } else {
        return {{"error", "Unsupported method"}};
    }

    if (response.status_code == 0) {
        LOG_ERROR("Network error: " + response.error.message);
        return {{"error", response.error.message}, {"status", 0}};
    }

    try {
        auto j = nlohmann::json::parse(response.text);
        j["_status"] = response.status_code;
        return j;
    } catch (...) {
        return {{"error", "Invalid JSON response"}, {"status", response.status_code}};
    }
}

bool CloudAPI::Login(const std::string& email, const std::string& password) {
    auto resp = MakeRequest("POST", "/auth/login", {{"email", email}, {"password", password}}, false);
    if (resp.value("_status", 0) != 200) {
        LOG_ERROR("Login failed");
        return false;
    }
    jwtToken_ = resp.value("token", "");
    refreshToken_ = resp.value("refreshToken", "");
    return !jwtToken_.empty();
}

bool CloudAPI::Register(const std::string& email, const std::string& password,
                         const std::string& companyName) {
    auto resp = MakeRequest("POST", "/auth/register",
        {{"email", email}, {"password", password}, {"companyName", companyName}}, false);
    if (resp.value("_status", 0) != 200 && resp.value("_status", 0) != 201) return false;
    jwtToken_ = resp.value("token", "");
    refreshToken_ = resp.value("refreshToken", "");
    return !jwtToken_.empty();
}

void CloudAPI::Logout() {
    jwtToken_.clear();
    refreshToken_.clear();
}

bool CloudAPI::RefreshToken() {
    if (refreshToken_.empty()) return false;
    auto resp = MakeRequest("POST", "/auth/refresh", {{"refreshToken", refreshToken_}}, false);
    if (resp.value("_status", 0) != 200) return false;
    jwtToken_ = resp.value("token", "");
    if (resp.contains("refreshToken")) refreshToken_ = resp["refreshToken"];
    return !jwtToken_.empty();
}

std::optional<CloudAPI::SubscriptionInfo> CloudAPI::GetSubscription() {
    auto resp = MakeRequest("GET", "/subscription");
    if (resp.value("_status", 0) != 200) return std::nullopt;

    SubscriptionInfo info;
    info.tierName = resp.value("tier", resp.value("tierName", "Free"));
    info.totalQuota = resp.value("quota", resp.value("totalQuota", 10));
    info.usedQuota = resp.value("used", resp.value("usedQuota", 0));
    info.remainingQuota = info.totalQuota - info.usedQuota;
    info.expiryDate = resp.value("expiry", resp.value("expiryDate", ""));
    info.isActive = resp.value("isActive", true);
    return info;
}

bool CloudAPI::CheckQuota() {
    auto sub = GetSubscription();
    if (!sub) return false;
    return sub->isActive && sub->remainingQuota > 0;
}

bool CloudAPI::UploadScan(const ScanReport& report) {
    nlohmann::json body = {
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
    auto resp = MakeRequest("POST", "/scans", body);
    return resp.value("_status", 0) == 200 || resp.value("_status", 0) == 201;
}

std::vector<ScanSummary> CloudAPI::GetScanHistory(int page, int limit) {
    std::vector<ScanSummary> scans;
    auto resp = MakeRequest("GET", "/scans?page=" + std::to_string(page) + "&limit=" + std::to_string(limit));
    if (resp.value("_status", 0) != 200 || !resp.contains("scans")) return scans;

    for (const auto& s : resp["scans"]) {
        ScanSummary summary;
        summary.scanId = s.value("scanId", "");
        summary.localUuid = s.value("localUuid", "");
        summary.scanDate = s.value("scanDate", "");
        summary.manufacturer = s.value("manufacturer", "");
        summary.model = s.value("model", "");
        summary.gradeLetter = s.value("gradeLetter", "");
        summary.gradeScore = s.value("gradeScore", 0);
        summary.runtimeMode = s.value("runtimeMode", "");
        scans.push_back(summary);
    }
    return scans;
}

std::optional<ScanReport> CloudAPI::GetScanById(const std::string& scanId) {
    auto resp = MakeRequest("GET", "/scans/" + scanId);
    if (resp.value("_status", 0) != 200) return std::nullopt;

    ScanReport report;
    report.scanId = resp.value("scanId", scanId);
    report.localUuid = resp.value("localUuid", "");
    report.scanDate = resp.value("scanDate", "");
    report.gradeLetter = resp.value("gradeLetter", "");
    report.gradeScore = resp.value("gradeScore", 0);
    report.components = resp.value("components", nlohmann::json{});
    return report;
}

bool CloudAPI::Ping() {
    auto resp = MakeRequest("GET", "/subscription", {}, false);
    return resp.value("_status", 0) == 200 || resp.value("_status", 0) == 401;
}

} // namespace laptopdiag
