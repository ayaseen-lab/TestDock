#include "ui/screens/screens.hpp"
#include "app/application.hpp"
#include "ui/theme.hpp"
#include "cloud/subscription.hpp"

#include <imgui.h>

namespace laptopdiag::ui {

void RenderSubscriptionScreen(Application& app) {
  ImGui::Begin("Subscription", nullptr);
  if (ImGui::Button("Back")) app.SetState(AppState::Dashboard);
  ImGui::Separator();

  SubscriptionManager mgr(app.GetApiClient(), app.GetDatabase());
  auto sub = mgr.GetCurrentSubscription();

  if (sub) {
    ImGui::Text("Plan: %s", sub->tierName.c_str());
    ImGui::Text("Quota: %d / %d used", sub->usedQuota, sub->totalQuota);
    ImGui::Text("Remaining: %d scans", sub->remainingQuota);
    ImGui::Text("Expires: %s", sub->expiryDate.c_str());
    ImGui::Text("Status: %s", sub->isActive ? "Active" : "Expired");
    ImGui::ProgressBar(static_cast<float>(sub->usedQuota) / static_cast<float>(sub->totalQuota),
                       ImVec2(-1, 20));
  } else {
    ImGui::Text("Unable to load subscription info.");
  }

  ImGui::Spacing();
  ImGui::Text("Tiers:");
  ImGui::BulletText("Free/Trial: 10 scans");
  ImGui::BulletText("Starter ($5): 100 scans");
  ImGui::BulletText("Pro ($19): 500 scans");
  ImGui::BulletText("Enterprise ($49): Unlimited");

  ImGui::End();
}

} // namespace laptopdiag::ui
