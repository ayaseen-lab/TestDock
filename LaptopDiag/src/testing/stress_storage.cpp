#include "testing/stress_storage.hpp"

#include <fstream>
#include <vector>
#include <chrono>
#include <filesystem>

namespace laptopdiag::testing {

bool RunStorageBenchmark(const std::string& testFilePath, double& readMbps, double& writeMbps) {
    const size_t blockSize = 1024 * 1024;
    const size_t totalBlocks = 50;
    std::vector<char> buffer(blockSize, 'X');

    try {
        {
            std::ofstream out(testFilePath, std::ios::binary | std::ios::trunc);
            if (!out) return false;

            auto start = std::chrono::steady_clock::now();
            for (size_t i = 0; i < totalBlocks; ++i) {
                out.write(buffer.data(), static_cast<std::streamsize>(blockSize));
            }
            out.flush();
            auto end = std::chrono::steady_clock::now();
            double seconds = std::chrono::duration<double>(end - start).count();
            double mbWritten = (blockSize * totalBlocks) / (1024.0 * 1024.0);
            writeMbps = seconds > 0 ? mbWritten / seconds : 0;
        }

        {
            std::ifstream in(testFilePath, std::ios::binary);
            if (!in) return false;

            auto start = std::chrono::steady_clock::now();
            for (size_t i = 0; i < totalBlocks; ++i) {
                in.read(buffer.data(), static_cast<std::streamsize>(blockSize));
            }
            auto end = std::chrono::steady_clock::now();
            double seconds = std::chrono::duration<double>(end - start).count();
            double mbRead = (blockSize * totalBlocks) / (1024.0 * 1024.0);
            readMbps = seconds > 0 ? mbRead / seconds : 0;
        }

        std::filesystem::remove(testFilePath);
        return writeMbps > 1.0 && readMbps > 1.0;
    } catch (...) {
        std::filesystem::remove(testFilePath);
        return false;
    }
}

} // namespace laptopdiag::testing
