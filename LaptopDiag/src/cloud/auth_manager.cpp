#include "cloud/auth_manager.hpp"
#include "core/logger.hpp"

#include <Windows.h>
#include <wincrypt.h>
#include <vector>
#include <chrono>
#include <nlohmann/json.hpp>
#include <sstream>

#pragma comment(lib, "crypt32.lib")

namespace laptopdiag {

AuthManager::AuthManager(LocalDatabase& db) : db_(db) {}

std::string AuthManager::Encrypt(const std::string& plaintext) {
    DATA_BLOB input = {};
    input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(plaintext.data()));
    input.cbData = static_cast<DWORD>(plaintext.size());

    DATA_BLOB output = {};
    if (!CryptProtectData(&input, L"LaptopDiag", nullptr, nullptr, nullptr, 0, &output)) {
        return plaintext;
    }

    std::string result(reinterpret_cast<char*>(output.pbData), output.cbData);
    LocalFree(output.pbData);
    return result;
}

std::string AuthManager::Decrypt(const std::string& ciphertext) {
    DATA_BLOB input = {};
    input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(ciphertext.data()));
    input.cbData = static_cast<DWORD>(ciphertext.size());

    DATA_BLOB output = {};
    if (!CryptUnprotectData(&input, nullptr, nullptr, nullptr, nullptr, 0, &output)) {
        return ciphertext;
    }

    std::string result(reinterpret_cast<char*>(output.pbData), output.cbData);
    LocalFree(output.pbData);
    return result;
}

bool AuthManager::ParseJwtExpiry(const std::string& jwt) {
    auto dot1 = jwt.find('.');
    auto dot2 = jwt.find('.', dot1 + 1);
    if (dot1 == std::string::npos || dot2 == std::string::npos) return false;

    std::string payload = jwt.substr(dot1 + 1, dot2 - dot1 - 1);
    while (payload.size() % 4) payload += '=';

    DWORD decodedLen = 0;
    if (!CryptStringToBinaryA(payload.c_str(), static_cast<DWORD>(payload.size()),
                              CRYPT_STRING_BASE64, nullptr, &decodedLen, nullptr, nullptr)) {
        return false;
    }

    std::vector<BYTE> decoded(decodedLen);
    CryptStringToBinaryA(payload.c_str(), static_cast<DWORD>(payload.size()),
                         CRYPT_STRING_BASE64, decoded.data(), &decodedLen, nullptr, nullptr);

    try {
        auto j = nlohmann::json::parse(std::string(decoded.begin(), decoded.end()));
        if (j.contains("exp")) {
            auto exp = std::chrono::system_clock::from_time_t(j["exp"].get<int64_t>());
            tokenExpiry_ = exp;
            return true;
        }
    } catch (...) {}

    return false;
}

bool AuthManager::StoreTokens(const std::string& email, const std::string& jwt,
                               const std::string& refresh, const std::string& companyName) {
    storedEmail_ = email;
    ParseJwtExpiry(jwt);
    return db_.SaveClient(email, companyName, Encrypt(jwt), Encrypt(refresh));
}

bool AuthManager::LoadTokens(std::string& email, std::string& jwt, std::string& refresh) {
    std::string company;
    std::string encJwt, encRefresh;
    if (!db_.LoadClient(email, company, encJwt, encRefresh)) return false;
    jwt = Decrypt(encJwt);
    refresh = Decrypt(encRefresh);
    storedEmail_ = email;
    ParseJwtExpiry(jwt);
    return true;
}

void AuthManager::ClearTokens() {
    db_.ClearClient();
    storedEmail_.clear();
    tokenExpiry_.reset();
}

bool AuthManager::HasStoredCredentials() const {
    std::string email, jwt, refresh;
    return const_cast<AuthManager*>(this)->LoadTokens(email, jwt, refresh);
}

bool AuthManager::IsTokenExpired() const {
    if (!tokenExpiry_) return true;
    return std::chrono::system_clock::now() >= *tokenExpiry_;
}

} // namespace laptopdiag
