#include "ui/widgets/widgets.hpp"
#include "ui/theme.hpp"

#include <imgui_internal.h>
#include <cmath>

namespace laptopdiag::ui {

void RenderGradeBadge(char grade, int score, float size) {
    ImVec4 color = GetGradeColor(grade);
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 center(pos.x + size * 0.5f, pos.y + size * 0.5f);

    draw->AddCircleFilled(center, size * 0.45f, ImGui::ColorConvertFloat4ToU32(color), 64);

    char gradeStr[4] = {grade, '\0', '\0', '\0'};
    if (ImFont* font = GetFontBold()) ImGui::PushFont(font);

    ImVec2 textSize = ImGui::CalcTextSize(gradeStr);
    draw->AddText(ImVec2(center.x - textSize.x * 0.5f, center.y - textSize.y * 0.5f - 10),
                  IM_COL32(255, 255, 255, 255), gradeStr);

    std::string scoreStr = std::to_string(score) + "/100";
    ImVec2 scoreSize = ImGui::CalcTextSize(scoreStr.c_str());
    draw->AddText(ImVec2(center.x - scoreSize.x * 0.5f, center.y + 10),
                  IM_COL32(255, 255, 255, 200), scoreStr.c_str());

    if (ImFont* font = GetFontBold()) ImGui::PopFont();
    ImGui::Dummy(ImVec2(size, size));
}

void RenderProgressRing(float progress, float radius, const ImVec4& color) {
    ImDrawList* draw = ImGui::GetWindowDrawList();
    ImVec2 pos = ImGui::GetCursorScreenPos();
    ImVec2 center(pos.x + radius, pos.y + radius);

    draw->AddCircle(center, radius, IM_COL32(60, 60, 60, 255), 64, 4.0f);

    const float startAngle = -IM_PI * 0.5f;
    const float endAngle = startAngle + progress * IM_PI * 2.0f;
    draw->PathArcTo(center, radius - 2, startAngle, endAngle, 64);
    draw->PathStroke(ImGui::ColorConvertFloat4ToU32(color), 0, 4.0f);

    ImGui::Dummy(ImVec2(radius * 2, radius * 2));
}

void RenderHardwareCard(const std::string& name, const std::string& category,
                        bool passed, const std::string& health, const std::string& details) {
    ImGui::BeginChild(category.c_str(), ImVec2(200, 100), true);
    ImVec4 statusColor = passed ? GetThemeColors().success : GetThemeColors().danger;
    ImGui::TextColored(statusColor, "%s", passed ? "PASS" : "FAIL");
    ImGui::Text("%s", category.c_str());
    ImGui::TextWrapped("%s", name.c_str());
    ImGui::Text("Health: %s", health.c_str());
    if (ImGui::IsItemHovered() && !details.empty()) {
        ImGui::SetTooltip("%s", details.c_str());
    }
    ImGui::EndChild();
    ImGui::SameLine();
}

struct Notification {
    std::string message;
    ImVec4 color;
    float remaining;
};

static std::vector<Notification> g_notifications;

void ShowNotification(const std::string& message, const ImVec4& color, float duration) {
    g_notifications.push_back({message, color, duration});
}

void RenderNotifications() {
    float dt = ImGui::GetIO().DeltaTime;
    ImVec2 displaySize = ImGui::GetIO().DisplaySize;

    for (auto it = g_notifications.begin(); it != g_notifications.end();) {
        it->remaining -= dt;
        if (it->remaining <= 0) {
            it = g_notifications.erase(it);
        } else {
            ++it;
        }
    }

    float y = 20.0f;
    for (const auto& n : g_notifications) {
        ImGui::SetNextWindowPos(ImVec2(displaySize.x - 320, y));
        ImGui::SetNextWindowSize(ImVec2(300, 0));
        ImGui::Begin(("##notif" + n.message).c_str(), nullptr,
                     ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav);
        ImGui::TextColored(n.color, "%s", n.message.c_str());
        ImGui::End();
        y += 60.0f;
    }
}

} // namespace laptopdiag::ui
