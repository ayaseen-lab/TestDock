#pragma once

#include <imgui.h>

namespace laptopdiag::ui {

struct ThemeColors {
    ImVec4 primary;
    ImVec4 success;
    ImVec4 warning;
    ImVec4 danger;
    ImVec4 gradeA;
    ImVec4 gradeB;
    ImVec4 gradeC;
    ImVec4 gradeD;
    ImVec4 gradeF;
};

void ApplyTheme();
ThemeColors GetThemeColors();
ImVec4 GetGradeColor(char grade);
void LoadFonts(const char* assetsPath);
ImFont* GetFontRegular();
ImFont* GetFontBold();
ImFont* GetFontIcons();

} // namespace laptopdiag::ui
