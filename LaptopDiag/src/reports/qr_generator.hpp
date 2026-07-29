#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace laptopdiag {

class QrGenerator {
public:
    static bool GeneratePng(const std::string& data, const std::string& outputPath, int scale = 4);
    static std::vector<uint8_t> GeneratePngBuffer(const std::string& data, int scale = 4);
};

} // namespace laptopdiag
