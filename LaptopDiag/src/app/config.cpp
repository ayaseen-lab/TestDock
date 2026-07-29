#include "app/config.hpp"
#include "core/environment.hpp"
#include "utils/win32_utils.hpp"

#include <fstream>
#include <filesystem>

namespace laptopdiag {

Config& Config::Instance() {
    static Config instance;
    return instance;
}

bool Config::Load() {
    configPath_ = Environment::GetDataDirectory() + "\\config.json";
    if (!FileExists(configPath_)) {
        data_ = {
            {"apiBaseUrl", "https://api.laptopdiag.com/v1"},
            {"printerName", ""},
            {"offlineMode", false},
            {"technicianName", ""}
        };
        return Save();
    }

    std::ifstream file(configPath_);
    if (!file.is_open()) return false;
    try {
        file >> data_;
        return true;
    } catch (...) {
        return false;
    }
}

bool Config::Save() const {
    std::ofstream file(configPath_);
    if (!file.is_open()) return false;
    file << data_.dump(2);
    return true;
}

std::string Config::GetApiBaseUrl() const {
    return data_.value("apiBaseUrl", "https://api.laptopdiag.com/v1");
}

void Config::SetApiBaseUrl(const std::string& url) {
    data_["apiBaseUrl"] = url;
}

std::string Config::GetPrinterName() const {
    return data_.value("printerName", "");
}

void Config::SetPrinterName(const std::string& name) {
    data_["printerName"] = name;
}

bool Config::GetOfflineMode() const {
    return data_.value("offlineMode", false);
}

void Config::SetOfflineMode(bool enabled) {
    data_["offlineMode"] = enabled;
}

std::string Config::GetTechnicianName() const {
    return data_.value("technicianName", "");
}

void Config::SetTechnicianName(const std::string& name) {
    data_["technicianName"] = name;
}

nlohmann::json Config::ToJson() const { return data_; }

void Config::FromJson(const nlohmann::json& j) { data_ = j; }

} // namespace laptopdiag
