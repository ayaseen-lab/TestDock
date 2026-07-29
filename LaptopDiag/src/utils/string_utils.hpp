#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace laptopdiag {

std::wstring ToWide(const std::string& str);
std::string ToUtf8(const std::wstring& wstr);
std::string Trim(const std::string& str);
std::string ToLower(const std::string& str);
std::vector<std::string> Split(const std::string& str, char delimiter);
std::string MaskEmail(const std::string& email);
std::string FormatBytes(uint64_t bytes);

} // namespace laptopdiag
