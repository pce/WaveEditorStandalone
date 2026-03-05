#ifndef UI_THEME_MANAGER_HPP
#define UI_THEME_MANAGER_HPP

#include "ProjectSettings.hpp"
#include <imgui.h>

struct ThemeColors {
    ImVec4 waveform_bg;
    ImVec4 waveform_line;
    ImVec4 waveform_selection;
    ImVec4 grid_bg;
    ImVec4 grid_active;
    ImVec4 grid_beat;
};

class UIThemeManager {
public:
    /**
     * @brief Applies the selected theme to the global ImGui style.
     * @param theme The UITheme enum value to apply.
     */
    static void ApplyTheme(UITheme theme);

    /**
     * @brief Returns colors specifically for the waveform view based on the current theme.
     * @param theme The current UITheme.
     * @return ThemeColors struct containing background, line, and selection colors.
     */
    static ThemeColors GetWaveformColors(UITheme theme);

    /**
     * @brief Helper to check if a theme is considered "light".
     * @param theme The UITheme to check.
     */
    static bool IsLightTheme(UITheme theme);

private:
    // Internal helper to set the "Modern Dark (Deep Space)" base defaults
    static void ApplySaneDefaults(ImGuiStyle& style);
};

#endif // UI_THEME_MANAGER_HPP
