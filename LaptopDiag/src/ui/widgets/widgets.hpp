#pragma once

#include <imgui.h>
#include <string>

namespace laptopdiag::ui {

void RenderGradeBadge(char grade, int score, float size = 150.0f);
void RenderProgressRing(float progress, float radius, const ImVec4& color);
void RenderHardwareCard(const std::string& name, const std::string& category,
                        bool passed, const std::string& health, const std::string& details);
void ShowNotification(const std::string& message, const ImVec4& color, float duration = 3.0f);
void RenderNotifications();

} // namespace laptopdiag::ui
