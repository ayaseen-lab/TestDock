#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "ui/theme.hpp"
#include "ui/widgets/widgets.hpp"
#include "testing/test_engine.hpp"

#include <imgui.h>
#include <algorithm>

namespace laptopdiag::ui {

void RenderTestingScreen(Application& app) {
  auto& testEngine = app.GetTestEngine();
  auto progress = testEngine.GetProgress();

  ImGui::Begin("Testing", nullptr, ImGuiWindowFlags_NoCollapse);

  ImGui::Text("Scan in Progress");
  ImGui::Separator();

  ImGui::Columns(2, nullptr, false);

  ImGui::BeginChild("ComponentList", ImVec2(250, 0), true);
  for (const auto& r : progress.results) {
    const char* icon = r.testPassed ? "✅" : (r.errorMessage.empty() ? "🔄" : "❌");
    if (!r.detected && r.category == "Battery") icon = "⛔";
    ImGui::Text("%s %s", icon, r.category.c_str());
  }
  if (!progress.currentComponent.empty() &&
      std::find_if(progress.results.begin(), progress.results.end(),
                   [&](const ComponentResult& r) { return r.category == progress.currentComponent; }) ==
          progress.results.end()) {
    ImGui::Text("🔄 %s", progress.currentComponent.c_str());
  }
  ImGui::EndChild();

  ImGui::NextColumn();
  ImGui::BeginChild("TestDetail", ImVec2(0, 0), true);
  ImGui::Text("Current: %s", progress.currentComponent.c_str());
  ImGui::Text("Action: %s", progress.currentAction.c_str());
  ImGui::Spacing();

  RenderProgressRing(progress.overallProgress, 50.0f, GetThemeColors().primary);
  ImGui::SameLine();
  ImGui::Text("%.0f%%", progress.overallProgress * 100.0f);

  ImGui::Spacing();
  ImGui::ProgressBar(progress.overallProgress, ImVec2(-1, 20));

  ImGui::EndChild();
  ImGui::Columns(1);

  ImGui::Spacing();
  if (ImGui::Button("Cancel")) {
    testEngine.Cancel();
    app.CancelScan();
    app.SetState(AppState::Dashboard);
  }

  ImGui::End();
}

} // namespace laptopdiag::ui
