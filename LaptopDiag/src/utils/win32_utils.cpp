#include "utils/win32_utils.hpp"
#include "utils/string_utils.hpp"

#include <ShlObj.h>
#include <filesystem>

namespace laptopdiag {

std::string GetExecutableDirectory() {
    wchar_t path[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring wpath(path);
    auto pos = wpath.find_last_of(L"\\/");
    if (pos != std::wstring::npos) wpath = wpath.substr(0, pos);
    return ToUtf8(wpath);
}

bool DirectoryExists(const std::string& path) {
    return std::filesystem::exists(path) && std::filesystem::is_directory(path);
}

bool CreateDirectoryRecursive(const std::string& path) {
    try {
        return std::filesystem::create_directories(path);
    } catch (...) {
        return false;
    }
}

std::string ReadRegistryString(HKEY root, const std::string& subKey, const std::string& valueName) {
    HKEY hKey = nullptr;
    if (RegOpenKeyExA(root, subKey.c_str(), 0, KEY_READ, &hKey) != ERROR_SUCCESS) {
        return "";
    }

    char buffer[512] = {};
    DWORD size = sizeof(buffer);
    DWORD type = REG_SZ;
    if (RegQueryValueExA(hKey, valueName.c_str(), nullptr, &type,
                         reinterpret_cast<LPBYTE>(buffer), &size) == ERROR_SUCCESS) {
        RegCloseKey(hKey);
        return std::string(buffer);
    }
    RegCloseKey(hKey);
    return "";
}

bool FileExists(const std::string& path) {
    return std::filesystem::exists(path) && std::filesystem::is_regular_file(path);
}

std::string GetLocalAppDataPath() {
    wchar_t path[MAX_PATH] = {};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, path))) {
        return ToUtf8(path);
    }
    return "";
}

} // namespace laptopdiag
