#include "ui/theme.hpp"

#include <imgui.h>
#include <filesystem>

namespace laptopdiag::ui {

static ImFont* g_fontRegular = nullptr;
static ImFont* g_fontBold = nullptr;
static ImFont* g_fontIcons = nullptr;

void ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();

    ImVec4 primary    = ImVec4(0.13f, 0.59f, 0.95f, 1.0f);
    ImVec4 success    = ImVec4(0.20f, 0.80f, 0.20f, 1.0f);
    ImVec4 warning    = ImVec4(1.00f, 0.70f, 0.20f, 1.0f);
    ImVec4 danger     = ImVec4(0.90f, 0.20f, 0.20f, 1.0f);

    ImVec4* colors = style.Colors;
    colors[ImGuiCol_WindowBg]         = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_ChildBg]          = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    colors[ImGuiCol_PopupBg]          = ImVec4(0.12f, 0.12f, 0.14f, 0.98f);
    colors[ImGuiCol_Border]           = ImVec4(0.25f, 0.25f, 0.28f, 1.00f);
    colors[ImGuiCol_FrameBg]          = ImVec4(0.18f, 0.18f, 0.20f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]   = ImVec4(0.22f, 0.22f, 0.25f, 1.00f);
    colors[ImGuiCol_FrameBgActive]    = ImVec4(0.25f, 0.25f, 0.28f, 1.00f);
    colors[ImGuiCol_TitleBg]          = ImVec4(0.08f, 0.08f, 0.10f, 1.00f);
    colors[ImGuiCol_TitleBgActive]    = primary;
    colors[ImGuiCol_Button]           = primary;
    colors[ImGuiCol_ButtonHovered]    = ImVec4(0.20f, 0.65f, 1.00f, 1.00f);
    colors[ImGuiCol_ButtonActive]     = ImVec4(0.10f, 0.50f, 0.85f, 1.00f);
    colors[ImGuiCol_Header]           = ImVec4(primary.x, primary.y, primary.z, 0.40f);
    colors[ImGuiCol_HeaderHovered]    = ImVec4(primary.x, primary.y, primary.z, 0.60f);
    colors[ImGuiCol_HeaderActive]     = ImVec4(primary.x, primary.y, primary.z, 0.80f);
    colors[ImGuiCol_CheckMark]        = success;
    colors[ImGuiCol_SliderGrab]       = primary;
    colors[ImGuiCol_SliderGrabActive] = ImVec4(0.20f, 0.65f, 1.00f, 1.00f);
    colors[ImGuiCol_Text]             = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled]     = ImVec4(0.50f, 0.50f, 0.55f, 1.00f);

    style.WindowRounding = 8.0f;
    style.FrameRounding = 6.0f;
    style.GrabRounding = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.WindowPadding = ImVec2(12, 12);
    style.FramePadding = ImVec2(8, 4);
    style.ItemSpacing = ImVec2(8, 6);
}

ThemeColors GetThemeColors() {
    return {
        ImVec4(0.13f, 0.59f, 0.95f, 1.0f),
        ImVec4(0.20f, 0.80f, 0.20f, 1.0f),
        ImVec4(1.00f, 0.70f, 0.20f, 1.0f),
        ImVec4(0.90f, 0.20f, 0.20f, 1.0f),
        ImVec4(0.20f, 0.80f, 0.40f, 1.0f),
        ImVec4(0.40f, 0.70f, 0.20f, 1.0f),
        ImVec4(0.90f, 0.70f, 0.10f, 1.0f),
        ImVec4(0.90f, 0.50f, 0.10f, 1.0f),
        ImVec4(0.90f, 0.20f, 0.20f, 1.0f)
    };
}

ImVec4 GetGradeColor(char grade) {
    auto colors = GetThemeColors();
    switch (toupper(grade)) {
        case 'A': return colors.gradeA;
        case 'B': return colors.gradeB;
        case 'C': return colors.gradeC;
        case 'D': return colors.gradeD;
        default: return colors.gradeF;
    }
}

void LoadFonts(const char* assetsPath) {
    ImGuiIO& io = ImGui::GetIO();

    std::string robotoRegular = std::string(assetsPath) + "/fonts/Roboto-Regular.ttf";
    std::string robotoBold = std::string(assetsPath) + "/fonts/Roboto-Bold.ttf";

    if (std::filesystem::exists(robotoRegular)) {
        g_fontRegular = io.Fonts->AddFontFromFileTTF(robotoRegular.c_str(), 16.0f);
        if (std::filesystem::exists(robotoBold))
            g_fontBold = io.Fonts->AddFontFromFileTTF(robotoBold.c_str(), 18.0f);
    }

    if (!g_fontRegular) {
        g_fontRegular = io.Fonts->AddFontDefault();
        g_fontBold = g_fontRegular;
    }

    io.Fonts->Build();
}

ImFont* GetFontRegular() { return g_fontRegular; }
ImFont* GetFontBold() { return g_fontBold ? g_fontBold : g_fontRegular; }
ImFont* GetFontIcons() { return g_fontIcons ? g_fontIcons : g_fontRegular; }

} // namespace laptopdiag::ui
