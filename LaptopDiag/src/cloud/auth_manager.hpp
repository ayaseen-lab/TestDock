#pragma once

#include <string>
#include <optional>
#include <vector>
#include <chrono>
#include "cloud/api_client.hpp"

namespace laptopdiag {

/**
 * @brief JWT token storage with Windows DPAPI encryption.
 */
class AuthManager {
public:
    explicit AuthManager(class LocalDatabase& db);

    bool StoreTokens(const std::string& email, const std::string& jwt,
                     const std::string& refresh, const std::string& companyName = "");
    bool LoadTokens(std::string& email, std::string& jwt, std::string& refresh);
    void ClearTokens();
    bool HasStoredCredentials() const;
    bool IsTokenExpired() const;

    std::string GetStoredEmail() const { return storedEmail_; }

private:
    std::string Encrypt(const std::string& plaintext);
    std::string Decrypt(const std::string& ciphertext);
    bool ParseJwtExpiry(const std::string& jwt);

    LocalDatabase& db_;
    std::string storedEmail_;
    std::optional<std::chrono::system_clock::time_point> tokenExpiry_;
};

} // namespace laptopdiag
