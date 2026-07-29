#pragma once

#include <string>
#include <Windows.h>

namespace laptopdiag {

std::string GetExecutableDirectory();
bool DirectoryExists(const std::string& path);
bool CreateDirectoryRecursive(const std::string& path);
std::string ReadRegistryString(HKEY root, const std::string& subKey, const std::string& valueName);
bool FileExists(const std::string& path);
std::string GetLocalAppDataPath();

} // namespace laptopdiag
