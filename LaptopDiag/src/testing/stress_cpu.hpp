#pragma once

namespace laptopdiag::testing {

bool RunCpuStressTest(int durationSeconds);
bool RunMemoryStressTest();
bool RunStorageBenchmark(const std::string& drivePath, double& readMbps, double& writeMbps);

} // namespace laptopdiag::testing
