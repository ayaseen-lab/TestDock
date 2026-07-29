#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "ui/theme.hpp"
#include "cloud/subscription.hpp"
#include "core/environment.hpp"

#include <imgui.h>
#include <sstream>

namespace laptopdiag::ui {

void RenderDashboardScreen(Application& app) {
  ImGui::Begin("Dashboard", nullptr, ImGuiWindowFlags_NoCollapse);

  if (ImFont* font = GetFontBold()) ImGui::PushFont(font);
  ImGui::Text("LaptopDiag Dashboard");
  if (ImFont* font = GetFontBold()) ImGui::PopFont();

  ImGui::SameLine(ImGui::GetWindowWidth() - 200);
  if (ImGui::Button("Settings")) app.SetState(AppState::Settings);
  ImGui::SameLine();
  if (ImGui::Button("Logout")) app.OnLogout();

  ImGui::Separator();
  ImGui::Spacing();

  SubscriptionManager subMgr(app.GetApiClient(), app.GetDatabase());
  auto sub = subMgr.GetCurrentSubscription();

  int scansThisMonth = app.GetDatabase().GetScansThisMonth();
  int pendingSync = app.GetSyncEngine().GetPendingCount();
  std::string syncStatus = app.GetSyncEngine().GetLastSyncStatus();

  ImGui::Columns(2, nullptr, false);

  ImGui::BeginChild("Stats1", ImVec2(0, 80), true);
  ImGui::Text("Scans This Month");
  if (ImFont* f = GetFontBold()) ImGui::PushFont(f);
  ImGui::Text("%d", scansThisMonth);
  if (ImFont* f = GetFontBold()) ImGui::PopFont();
  ImGui::EndChild();

  ImGui::NextColumn();
  ImGui::BeginChild("Stats2", ImVec2(0, 80), true);
  ImGui::Text("Remaining Quota");
  if (ImFont* f = GetFontBold()) ImGui::PushFont(f);
  ImGui::Text("%d", sub ? sub->remainingQuota : 0);
  if (ImFont* f = GetFontBold()) ImGui::PopFont();
  ImGui::EndChild();

  ImGui::NextColumn();
  ImGui::BeginChild("Stats3", ImVec2(0, 80), true);
  ImGui::Text("Subscription");
  ImGui::Text("%s", sub ? sub->tierName.c_str() : "Unknown");
  ImGui::EndChild();

  ImGui::NextColumn();
  ImGui::BeginChild("Stats4", ImVec2(0, 80), true);
  ImGui::Text("Sync Status");
  ImGui::Text("%s", pendingSync > 0 ? ("⚡ " + std::to_string(pendingSync) + " pending").c_str() : syncStatus.c_str());
  ImGui::EndChild();

  ImGui::Columns(1);
  ImGui::Spacing();

  ImGui::PushStyleColor(ImGuiCol_Button, GetThemeColors().success);
  if (ImGui::Button("START NEW SCAN", ImVec2(-1, 60))) {
    app.StartNewScan();
  }
  ImGui::PopStyleColor();

  ImGui::Spacing();
  if (ImGui::Button("View History")) app.SetState(AppState::History);
  ImGui::SameLine();
  if (ImGui::Button("Subscription")) app.SetState(AppState::Subscription);

  ImGui::Separator();
  ImGui::Text("Recent Scans");
  auto recent = app.GetDatabase().GetRecentScans(10);
  if (ImGui::BeginTable("RecentScans", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg)) {
    ImGui::TableSetupColumn("Date");
    ImGui::TableSetupColumn("Model");
    ImGui::TableSetupColumn("Grade");
    ImGui::TableSetupColumn("Score");
    ImGui::TableSetupColumn("Mode");
    ImGui::TableHeadersRow();
    for (const auto& scan : recent) {
      ImGui::TableNextRow();
      ImGui::TableSetColumnIndex(0);
      ImGui::Text("%s", scan.scanDate.c_str());
      ImGui::TableSetColumnIndex(1);
      ImGui::Text("%s %s", scan.manufacturer.c_str(), scan.model.c_str());
      ImGui::TableSetColumnIndex(2);
      ImGui::TextColored(GetGradeColor(scan.gradeLetter.empty() ? 'F' : scan.gradeLetter[0]), "%s",
                         scan.gradeLetter.c_str());
      ImGui::TableSetColumnIndex(3);
      ImGui::Text("%d", scan.gradeScore);
      ImGui::TableSetColumnIndex(4);
      ImGui::Text("%s", scan.runtimeMode.c_str());
    }
    ImGui::EndTable();
  }

  ImGui::End();
}

} // namespace laptopdiag::ui
