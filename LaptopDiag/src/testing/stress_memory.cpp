#include "testing/stress_memory.hpp"

#include <Windows.h>
#include <vector>
#include <cstdint>

namespace laptopdiag::testing {

bool RunMemoryStressTest() {
    MEMORYSTATUSEX status = {};
    status.dwLength = sizeof(status);
    if (!GlobalMemoryStatusEx(&status)) return false;

    size_t allocSize = static_cast<size_t>(status.ullAvailPhys * 0.8);
    if (allocSize < 64 * 1024 * 1024) allocSize = static_cast<size_t>(status.ullAvailPhys * 0.5);
    if (allocSize < 1024 * 1024) return true;

    std::vector<uint32_t> buffer(allocSize / sizeof(uint32_t), 0xDEADBEEF);

    for (size_t i = 0; i < buffer.size(); ++i) {
        if (buffer[i] != 0xDEADBEEF) return false;
        buffer[i] = static_cast<uint32_t>(i);
    }

    for (size_t i = 0; i < buffer.size(); ++i) {
        if (buffer[i] != static_cast<uint32_t>(i)) return false;
    }

    return true;
}

} // namespace laptopdiag::testing
