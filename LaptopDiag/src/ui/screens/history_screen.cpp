#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "ui/theme.hpp"

#include <imgui.h>

namespace laptopdiag::ui {

void RenderHistoryScreen(Application& app) {
  ImGui::Begin("History", nullptr);
  if (ImGui::Button("Back")) app.SetState(AppState::Dashboard);
  ImGui::Separator();

  auto scans = app.GetDatabase().GetAllScans(1, 50);
  if (ImGui::BeginTable("History", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY,
                        ImVec2(0, -30))) {
    ImGui::TableSetupColumn("Date");
    ImGui::TableSetupColumn("Device");
    ImGui::TableSetupColumn("Serial");
    ImGui::TableSetupColumn("Grade");
    ImGui::TableSetupColumn("Score");
    ImGui::TableSetupColumn("Synced");
    ImGui::TableHeadersRow();

    for (const auto& s : scans) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s", s.scanDate.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%s %s", s.manufacturer.c_str(), s.model.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::Text("%s", s.serialNumber.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::TextColored(GetGradeColor(s.gradeLetter.empty() ? 'F' : s.gradeLetter[0]), "%s",
                         s.gradeLetter.c_str());
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%d", s.gradeScore);
      ImGui::TableSetColumnIndex(5);
      ImGui::Text("%s", s.synced ? "Yes" : "No");
    }
    ImGui::EndTable();
  }
  ImGui::End();
}

} // namespace laptopdiag::ui
