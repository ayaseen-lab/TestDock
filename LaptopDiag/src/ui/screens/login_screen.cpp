#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "ui/theme.hpp"
#include "ui/widgets/widgets.hpp"
#include "cloud/auth_manager.hpp"
#include "app/config.hpp"

#include <imgui.h>
#include <cstring>

namespace laptopdiag::ui {

void RenderLoginScreen(Application& app) {
  ImVec2 center = ImGui::GetMainViewport()->GetCenter();
  ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
  ImGui::SetNextWindowSize(ImVec2(400, 320));

  static char email[128] = "";
  static char password[128] = "";
  static char company[128] = "";
  static bool showRegister = false;

  ImGui::Begin("Login", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

  if (ImFont* font = GetFontBold()) ImGui::PushFont(font);
  ImGui::Text("LaptopDiag");
  if (ImFont* font = GetFontBold()) ImGui::PopFont();
  ImGui::Separator();
  ImGui::Spacing();

  ImGui::InputText("Email", email, sizeof(email));
  ImGui::InputText("Password", password, sizeof(password), ImGuiInputTextFlags_Password);

  if (showRegister) {
    ImGui::InputText("Company", company, sizeof(company));
  }

  if (!app.GetErrorMessage().empty()) {
    ImGui::TextColored(GetThemeColors().danger, "%s", app.GetErrorMessage().c_str());
  }

  ImGui::Spacing();
  if (ImGui::Button(showRegister ? "Register" : "Sign In", ImVec2(-1, 36))) {
    app.SetErrorMessage("");
    auto& api = app.GetApiClient();
    api.SetBaseUrl(Config::Instance().GetApiBaseUrl());
    bool ok = showRegister
                  ? api.Register(email, password, company)
                  : api.Login(email, password);
    if (ok) {
      AuthManager auth(app.GetDatabase());
      auth.StoreTokens(email, api.GetJwtToken(), api.GetRefreshToken(), company);
      app.OnLoginSuccess();
      ShowNotification("Login successful", GetThemeColors().success);
    } else {
      app.SetErrorMessage("Invalid credentials or network error");
      ShowNotification("Login failed", GetThemeColors().danger);
    }
  }

  if (ImGui::Button(showRegister ? "Back to Sign In" : "Create Account", ImVec2(-1, 0))) {
    showRegister = !showRegister;
    app.SetErrorMessage("");
  }

  if (Config::Instance().GetOfflineMode()) {
    if (ImGui::Button("Continue Offline", ImVec2(-1, 0))) {
      app.SetState(AppState::Dashboard);
    }
  }

  ImGui::End();
}

} // namespace laptopdiag::ui
