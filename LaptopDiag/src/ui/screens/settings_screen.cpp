#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "app/config.hpp"

#include <imgui.h>
#include <cstring>

namespace laptopdiag::ui {

void RenderSettingsScreen(Application& app) {
  ImGui::Begin("Settings", nullptr);
  if (ImGui::Button("Back")) app.SetState(AppState::Dashboard);
  ImGui::Separator();

  auto& config = Config::Instance();
  static char apiUrl[256];
  static char printer[128];
  static char technician[128];
  static bool offline = false;
  static bool initialized = false;

  if (!initialized) {
    strncpy(apiUrl, config.GetApiBaseUrl().c_str(), sizeof(apiUrl) - 1);
    strncpy(printer, config.GetPrinterName().c_str(), sizeof(printer) - 1);
    strncpy(technician, config.GetTechnicianName().c_str(), sizeof(technician) - 1);
    offline = config.GetOfflineMode();
    initialized = true;
  }

  ImGui::InputText("API URL", apiUrl, sizeof(apiUrl));
  ImGui::InputText("Printer Name", printer, sizeof(printer));
  ImGui::InputText("Technician Name", technician, sizeof(technician));
  ImGui::Checkbox("Offline Mode", &offline);

  if (ImGui::Button("Save")) {
    config.SetApiBaseUrl(apiUrl);
    config.SetPrinterName(printer);
    config.SetTechnicianName(technician);
    config.SetOfflineMode(offline);
    config.Save();
    app.GetApiClient().SetBaseUrl(apiUrl);
  }

  ImGui::SameLine();
  if (ImGui::Button("Force Sync")) {
    app.GetSyncEngine().ForceSync();
  }

  ImGui::End();
}

} // namespace laptopdiag::ui
