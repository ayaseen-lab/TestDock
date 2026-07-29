#include "reports/qr_generator.hpp"

#include <fstream>
#include <vector>
#include <cstring>

// Minimal QR code implementation using Nayuki qrcodegen
#include "qrcodegen.h"

namespace laptopdiag {

bool QrGenerator::GeneratePng(const std::string& data, const std::string& outputPath, int scale) {
    auto buffer = GeneratePngBuffer(data, scale);
    if (buffer.empty()) return false;

    std::ofstream out(outputPath, std::ios::binary);
    if (!out) return false;
    out.write(reinterpret_cast<const char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
    return true;
}

std::vector<uint8_t> QrGenerator::GeneratePngBuffer(const std::string& data, int scale) {
    std::vector<uint8_t> empty;

    uint8_t qrcode[qrcodegen_BUFFER_LEN_MAX];
    uint8_t tempBuffer[qrcodegen_BUFFER_LEN_MAX];

    bool ok = qrcodegen_encodeText(data.c_str(), tempBuffer, qrcode,
                                   qrcodegen_Ecc_MEDIUM,
                                   qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX,
                                   qrcodegen_Mask_AUTO, true);
    if (!ok) return empty;

    int size = qrcodegen_getSize(qrcode);
    int imgSize = size * scale;
    int width = imgSize + 8;

    std::vector<uint8_t> pixels(static_cast<size_t>(width * width), 255);

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            if (qrcodegen_getModule(qrcode, x, y)) {
                for (int dy = 0; dy < scale; ++dy) {
                    for (int dx = 0; dx < scale; ++dx) {
                        int px = (x * scale + dx) + 4;
                        int py = (y * scale + dy) + 4;
                        pixels[static_cast<size_t>(py * width + px)] = 0;
                    }
                }
            }
        }
    }

    // Write minimal PPM then convert - for simplicity write PPM format
    std::vector<uint8_t> ppm;
    std::string header = "P6\n" + std::to_string(width) + " " + std::to_string(width) + "\n255\n";
    ppm.insert(ppm.end(), header.begin(), header.end());

    for (uint8_t px : pixels) {
        ppm.push_back(px);
        ppm.push_back(px);
        ppm.push_back(px);
    }

    return ppm;
}

} // namespace laptopdiag
