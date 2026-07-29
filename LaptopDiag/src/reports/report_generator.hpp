#pragma once

#include "cloud/api_client.hpp"
#include "testing/grading.hpp"
#include <vector>
#include "hardware/hw_common.hpp"

namespace laptopdiag {

class ReportGenerator {
public:
    bool GeneratePdf(const ScanReport& report, const GradeResult& grade,
                     const std::vector<ComponentResult>& components,
                     const std::string& outputPath);
    bool GenerateHtml(const ScanReport& report, const GradeResult& grade,
                      const std::vector<ComponentResult>& components,
                      const std::string& outputPath);
    bool GenerateTextSummary(const ScanReport& report, const GradeResult& grade,
                             const std::vector<ComponentResult>& components,
                             const std::string& outputPath);
};

class PrintManager {
public:
    void SetPrinterName(const std::string& name) { printerName_ = name; }
    bool PrintReport(const ScanReport& report, const GradeResult& grade,
                     const std::vector<ComponentResult>& components);
    bool PrintLabel(const ScanReport& report, const GradeResult& grade);

private:
    std::string printerName_;
};

} // namespace laptopdiag
