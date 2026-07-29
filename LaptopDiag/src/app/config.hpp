#pragma once

#include <string>
#include <nlohmann/json.hpp>

namespace laptopdiag {

/**
 * @brief Local application configuration stored as JSON.
 */
class Config {
public:
    static Config& Instance();

    bool Load();
    bool Save() const;

    std::string GetApiBaseUrl() const;
    void SetApiBaseUrl(const std::string& url);

    std::string GetPrinterName() const;
    void SetPrinterName(const std::string& name);

    bool GetOfflineMode() const;
    void SetOfflineMode(bool enabled);

    std::string GetTechnicianName() const;
    void SetTechnicianName(const std::string& name);

    nlohmann::json ToJson() const;
    void FromJson(const nlohmann::json& j);

private:
    Config() = default;
    std::string configPath_;
    nlohmann::json data_;
};

} // namespace laptopdiag
