#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "ui/theme.hpp"
#include "ui/widgets/widgets.hpp"
#include "reports/report_generator.hpp"
#include "core/environment.hpp"
#include "app/config.hpp"

#include <imgui.h>

namespace laptopdiag::ui {

void RenderResultsScreen(Application& app) {
  ImGui::Begin("Results", nullptr, ImGuiWindowFlags_NoCollapse);

  const auto& grade = app.GetLastGrade();
  const auto& results = app.GetLastResults();

  if (app.GetRuntimeMode() == RuntimeMode::WinPE) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.8f, 0.6f, 0.1f, 0.3f));
    ImGui::BeginChild("WinPEWarning", ImVec2(-1, 50), true);
    ImGui::TextWrapped("⚠ Complete test in Windows for full battery grade. WinPE grade marked with *");
    ImGui::EndChild();
    ImGui::PopStyleColor();
    ImGui::Spacing();
  }

  ImGui::Columns(2, nullptr, false);
  RenderGradeBadge(grade.letter, grade.numericScore, 150.0f);
  ImGui::NextColumn();

  if (ImFont* font = GetFontBold()) ImGui::PushFont(font);
  ImGui::Text("%d/100 — %s", grade.numericScore, grade.label.c_str());
  if (grade.isWinPE) {
    ImGui::TextColored(GetThemeColors().warning, "Grade: %s", grade.GetDisplayGrade().c_str());
  }
  if (ImFont* font = GetFontBold()) ImGui::PopFont();

  for (const auto& w : grade.warnings) {
    ImGui::TextColored(GetThemeColors().warning, "• %s", w.c_str());
  }

  ImGui::Columns(1);
  ImGui::Separator();

  ImGui::Text("Component Results");
  ImGui::BeginChild("Components", ImVec2(0, 200), true);
  for (const auto& r : results) {
    RenderHardwareCard(r.name, r.category, r.testPassed, r.healthPercentage, r.details);
  }
  ImGui::EndChild();

  ImGui::Spacing();
  if (ImGui::Button("Print Report", ImVec2(150, 36))) {
    ScanReport report;
    report.localUuid = app.GetLastScanUuid();
    report.gradeLetter = grade.GetDisplayGrade();
    report.gradeScore = grade.numericScore;
    report.manufacturer = Environment::GetManufacturer();
    report.model = Environment::GetModel();
    report.serialNumber = Environment::GetSerialNumber();

    PrintManager printer;
    printer.SetPrinterName(Config::Instance().GetPrinterName());
    printer.PrintReport(report, grade, results);
    ShowNotification("Report sent to printer", GetThemeColors().success);
  }
  ImGui::SameLine();
  if (ImGui::Button("Print Label", ImVec2(150, 36))) {
    ScanReport report;
    report.localUuid = app.GetLastScanUuid();
    report.gradeLetter = grade.GetDisplayGrade();
    report.manufacturer = Environment::GetManufacturer();
    report.model = Environment::GetModel();
    report.serialNumber = Environment::GetSerialNumber();
    PrintManager printer;
    printer.PrintLabel(report, grade);
  }
  ImGui::SameLine();
  if (ImGui::Button("Save PDF", ImVec2(150, 36))) {
    ScanReport report;
    report.localUuid = app.GetLastScanUuid();
    report.gradeLetter = grade.GetDisplayGrade();
    report.gradeScore = grade.numericScore;
    report.manufacturer = Environment::GetManufacturer();
    report.model = Environment::GetModel();
    report.serialNumber = Environment::GetSerialNumber();
    std::string path = Environment::GetDataDirectory() + "\\report_" + report.localUuid + ".html";
    ReportGenerator gen;
    gen.GenerateHtml(report, grade, results, path);
    ShowNotification("Report saved: " + path, GetThemeColors().success);
  }
  ImGui::SameLine();
  if (ImGui::Button("New Scan", ImVec2(150, 36))) {
    app.SetState(AppState::Dashboard);
  }

  ImGui::End();
}

} // namespace laptopdiag::ui
