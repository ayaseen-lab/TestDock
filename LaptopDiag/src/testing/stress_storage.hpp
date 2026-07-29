#pragma once

#include <string>

namespace laptopdiag::testing {

bool RunStorageBenchmark(const std::string& testFilePath, double& readMbps, double& writeMbps);

} // namespace laptopdiag::testing
