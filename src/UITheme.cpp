#include "UITheme.hpp"

namespace UITheme {

    /**
     * @namespace Internal
     * Encapsulates the core building blocks for style and palette construction.
     * This keeps the public namespace clean and focused on high-level UI intent.
     */
    namespace Internal {

        /**
         * @brief Sets the structural "Sane Defaults" (rounding, spacing, borders).
         * This creates the professional look shared across all themes.
         */
        void SetGlobalStyle(ImGuiStyle& style) {
            style.WindowRounding    = 6.0f;
            style.ChildRounding     = 3.0f;
            style.FrameRounding     = 3.0f;
            style.GrabRounding      = 4.0f;
            style.PopupRounding     = 4.0f;
            style.ScrollbarRounding = 9.0f;
            style.TabRounding       = 6.0f;

            style.WindowBorderSize  = 0.0f;
            style.ChildBorderSize   = 1.0f;
            style.PopupBorderSize   = 1.0f;
            style.FrameBorderSize   = 1.0f;
            style.TabBorderSize     = 1.0f;

            style.ItemSpacing       = ImVec2(4, 4);
            style.ItemInnerSpacing  = ImVec2(6, 4);
            style.WindowPadding     = ImVec2(4, 4);
            style.FramePadding      = ImVec2(6, 4);
        }

        /**
         * @brief Defines the "Modern Dark (Deep Space)" baseline palette.
         * All themes are built by layering specific overrides on top of this.
         */
        void SetModernDarkBaseline(ImVec4* colors) {
            colors[ImGuiCol_Text]                   = ImVec4(0.92f, 0.92f, 0.96f, 1.00f);
            colors[ImGuiCol_TextDisabled]           = ImVec4(0.44f, 0.44f, 0.48f, 1.00f);
            colors[ImGuiCol_WindowBg]               = ImVec4(0.09f, 0.09f, 0.11f, 1.00f);
            colors[ImGuiCol_ChildBg]                = ImVec4(0.12f, 0.12f, 0.15f, 0.00f);
            colors[ImGuiCol_PopupBg]                = ImVec4(0.14f, 0.14f, 0.18f, 0.96f);
            colors[ImGuiCol_Border]                 = ImVec4(0.20f, 0.20f, 0.26f, 0.50f);
            colors[ImGuiCol_FrameBg]                = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.18f, 0.18f, 0.24f, 1.00f);
            colors[ImGuiCol_FrameBgActive]          = ImVec4(0.22f, 0.22f, 0.30f, 1.00f);
            colors[ImGuiCol_TitleBg]                = ImVec4(0.06f, 0.06f, 0.08f, 1.00f);
            colors[ImGuiCol_TitleBgActive]          = ImVec4(0.10f, 0.10f, 0.15f, 1.00f);
            colors[ImGuiCol_MenuBarBg]              = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
            colors[ImGuiCol_CheckMark]              = ImVec4(0.30f, 0.50f, 0.90f, 1.00f);
            colors[ImGuiCol_SliderGrab]             = ImVec4(0.30f, 0.50f, 0.90f, 0.80f);
            colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.50f, 0.70f, 1.00f, 1.00f);
            colors[ImGuiCol_Button]                 = ImVec4(0.16f, 0.16f, 0.22f, 1.00f);
            colors[ImGuiCol_ButtonHovered]          = ImVec4(0.22f, 0.22f, 0.30f, 1.00f);
            colors[ImGuiCol_ButtonActive]           = ImVec4(0.28f, 0.28f, 0.38f, 1.00f);
            colors[ImGuiCol_Header]                 = ImVec4(0.18f, 0.18f, 0.25f, 1.00f);
            colors[ImGuiCol_HeaderHovered]          = ImVec4(0.24f, 0.24f, 0.32f, 1.00f);
            colors[ImGuiCol_HeaderActive]           = ImVec4(0.30f, 0.30f, 0.40f, 1.00f);
            colors[ImGuiCol_Tab]                    = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_TabHovered]             = ImVec4(0.20f, 0.40f, 0.85f, 0.80f);
            colors[ImGuiCol_TabActive]              = ImVec4(0.20f, 0.40f, 0.85f, 1.00f);
            colors[ImGuiCol_TabUnfocused]           = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
            colors[ImGuiCol_TabUnfocusedActive]     = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_PlotLines]              = ImVec4(0.30f, 0.50f, 0.90f, 1.00f);
            colors[ImGuiCol_PlotHistogram]          = ImVec4(0.30f, 0.50f, 0.90f, 1.00f);
            colors[ImGuiCol_Separator]              = ImVec4(0.20f, 0.20f, 0.26f, 1.00f);
        }
    }

    void Apply(ThemeType theme) {
        ImGuiStyle& style = ImGui::GetStyle();
        ImVec4* colors = style.Colors;

        Internal::SetGlobalStyle(style);
        Internal::SetModernDarkBaseline(colors);

        switch (theme) {
            case ThemeType::EARTH_TONES_DARK:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.12f, 0.11f, 0.10f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.15f, 0.13f, 0.11f, 0.70f);
                colors[ImGuiCol_Text]               = ImVec4(0.95f, 0.90f, 0.80f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.25f, 0.20f, 0.18f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.35f, 0.30f, 0.25f, 1.00f);
                colors[ImGuiCol_HeaderActive]       = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.25f, 0.20f, 0.18f, 1.00f);
                colors[ImGuiCol_ButtonHovered]      = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
                colors[ImGuiCol_FrameBg]            = ImVec4(0.08f, 0.07f, 0.06f, 1.00f);
                colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.25f, 0.20f, 0.18f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.35f, 0.25f, 0.20f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.95f, 0.55f, 0.15f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.20f, 0.16f, 0.14f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.30f, 0.25f, 0.20f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
                colors[ImGuiCol_CheckMark]          = ImVec4(0.95f, 0.55f, 0.10f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
                break;

            case ThemeType::SOLARIZED_DARK:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.00f, 0.17f, 0.21f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.03f, 0.21f, 0.26f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.51f, 0.58f, 0.59f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.15f, 0.36f, 0.41f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
                colors[ImGuiCol_ButtonHovered]      = ImVec4(0.15f, 0.36f, 0.41f, 1.00f);
                colors[ImGuiCol_FrameBg]            = ImVec4(0.00f, 0.13f, 0.16f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.03f, 0.21f, 0.26f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.16f, 0.50f, 0.44f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.26f, 0.60f, 0.54f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.16f, 0.50f, 0.44f, 1.00f);
                break;

            case ThemeType::SOLARIZED_LIGHT:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.99f, 0.96f, 0.89f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.93f, 0.91f, 0.84f, 1.00f);
                colors[ImGuiCol_PopupBg]            = ImVec4(0.99f, 0.96f, 0.89f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.35f, 0.45f, 0.45f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.85f, 0.82f, 0.72f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.93f, 0.91f, 0.84f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.85f, 0.82f, 0.72f, 1.00f);
                colors[ImGuiCol_ButtonHovered]      = ImVec4(0.90f, 0.87f, 0.77f, 1.00f);
                colors[ImGuiCol_ButtonActive]       = ImVec4(0.80f, 0.77f, 0.67f, 1.00f);
                colors[ImGuiCol_FrameBg]            = ImVec4(0.96f, 0.94f, 0.87f, 1.00f);
                colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.93f, 0.91f, 0.84f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.85f, 0.82f, 0.72f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.53f, 0.57f, 0.00f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.40f, 0.43f, 0.00f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.85f, 0.82f, 0.72f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.93f, 0.91f, 0.84f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.99f, 0.96f, 0.89f, 1.00f);
                colors[ImGuiCol_CheckMark]          = ImVec4(0.53f, 0.57f, 0.00f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.53f, 0.57f, 0.00f, 1.00f);
                break;

            case ThemeType::MONOKAI_PRO:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.11f, 0.11f, 0.11f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.97f, 0.97f, 0.95f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
                colors[ImGuiCol_FrameBg]            = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.28f, 0.28f, 0.28f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(1.00f, 0.84f, 0.00f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(1.00f, 0.94f, 0.20f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
                break;

            case ThemeType::MONOKAI_PRO_OCTAGON:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.11f, 0.12f, 0.13f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.09f, 0.10f, 0.11f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.88f, 0.91f, 0.91f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.18f, 0.20f, 0.21f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.24f, 0.26f, 0.27f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.22f, 0.24f, 0.25f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.18f, 0.20f, 0.21f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(1.00f, 0.70f, 0.28f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(1.00f, 0.80f, 0.38f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.15f, 0.17f, 0.18f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.20f, 0.22f, 0.23f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.66f, 0.81f, 0.35f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.66f, 0.81f, 0.35f, 1.00f);
                break;

            case ThemeType::AYU_EVOLVE:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.08f, 0.09f, 0.13f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.06f, 0.07f, 0.10f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.80f, 0.82f, 0.85f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.15f, 0.18f, 0.25f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.20f, 0.25f, 0.35f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.18f, 0.22f, 0.30f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.15f, 0.18f, 0.25f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.45f, 0.80f, 1.00f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.60f, 0.90f, 1.00f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.12f, 0.14f, 0.18f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.25f, 0.30f, 0.40f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(1.00f, 0.65f, 0.35f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(1.00f, 0.65f, 0.35f, 1.00f);
                break;

            case ThemeType::GRUVBOX_LIGHT:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.98f, 0.95f, 0.78f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.92f, 0.86f, 0.70f, 1.00f);
                colors[ImGuiCol_PopupBg]            = ImVec4(0.98f, 0.95f, 0.78f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.16f, 0.18f, 0.19f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.84f, 0.77f, 0.62f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.74f, 0.67f, 0.52f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.84f, 0.77f, 0.62f, 1.00f);
                colors[ImGuiCol_ButtonHovered]      = ImVec4(0.74f, 0.67f, 0.52f, 1.00f);
                colors[ImGuiCol_ButtonActive]       = ImVec4(0.64f, 0.57f, 0.42f, 1.00f);
                colors[ImGuiCol_FrameBg]            = ImVec4(1.00f, 1.00f, 1.00f, 0.60f);
                colors[ImGuiCol_FrameBgHovered]     = ImVec4(1.00f, 1.00f, 1.00f, 0.90f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.92f, 0.86f, 0.70f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.28f, 0.46f, 0.45f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.18f, 0.36f, 0.35f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.84f, 0.77f, 0.62f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.74f, 0.67f, 0.52f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.68f, 0.20f, 0.11f, 1.00f);
                colors[ImGuiCol_CheckMark]          = ImVec4(0.68f, 0.20f, 0.11f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.68f, 0.20f, 0.11f, 1.00f);
                break;

            case ThemeType::MATERIAL_DARK:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.32f, 0.32f, 0.32f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.00f, 0.74f, 0.83f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.00f, 0.85f, 0.95f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.00f, 0.74f, 0.83f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.00f, 0.74f, 0.83f, 1.00f);
                break;

            case ThemeType::MATERIAL_LIGHT:
                colors[ImGuiCol_WindowBg]           = ImVec4(0.98f, 0.98f, 0.98f, 1.00f);
                colors[ImGuiCol_ChildBg]            = ImVec4(0.94f, 0.94f, 0.94f, 1.00f);
                colors[ImGuiCol_PopupBg]            = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
                colors[ImGuiCol_Text]               = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
                colors[ImGuiCol_Header]             = ImVec4(0.92f, 0.92f, 0.92f, 1.00f);
                colors[ImGuiCol_HeaderHovered]      = ImVec4(0.88f, 0.88f, 0.88f, 1.00f);
                colors[ImGuiCol_HeaderActive]       = ImVec4(0.84f, 0.84f, 0.84f, 1.00f);
                colors[ImGuiCol_Button]             = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
                colors[ImGuiCol_ButtonHovered]      = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
                colors[ImGuiCol_ButtonActive]       = ImVec4(0.80f, 0.80f, 0.80f, 1.00f);
                colors[ImGuiCol_FrameBg]            = ImVec4(0.94f, 0.94f, 0.94f, 1.00f);
                colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
                colors[ImGuiCol_FrameBgActive]      = ImVec4(0.88f, 0.88f, 0.88f, 1.00f);
                colors[ImGuiCol_SliderGrab]         = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
                colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.45f, 0.55f, 0.60f, 1.00f);
                colors[ImGuiCol_Tab]                = ImVec4(0.92f, 0.92f, 0.92f, 1.00f);
                colors[ImGuiCol_TabHovered]         = ImVec4(0.88f, 0.88f, 0.88f, 1.00f);
                colors[ImGuiCol_TabActive]          = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
                colors[ImGuiCol_PlotHistogram]      = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
                colors[ImGuiCol_CheckMark]          = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
                break;

            case ThemeType::DARK_MODERN:
            default:
                // Implicitly handled by Internal::SetModernDarkBaseline
                break;
        }
    }

    VisualMetadata GetMetadata(ThemeType theme) {
        VisualMetadata meta;

        if (IsLight(theme)) {
            meta.waveform_bg         = ImVec4(0.95f, 0.92f, 0.85f, 1.00f);
            meta.waveform_line       = ImVec4(0.20f, 0.40f, 0.60f, 1.00f);
            meta.waveform_selection  = ImVec4(0.10f, 0.30f, 0.60f, 0.25f);
            meta.grid_active         = ImVec4(0.20f, 0.40f, 0.60f, 1.00f);
            meta.grid_bg             = ImVec4(0.90f, 0.87f, 0.80f, 1.00f);
            meta.grid_beat           = ImVec4(0.85f, 0.82f, 0.75f, 1.00f);
        } else if (theme == ThemeType::EARTH_TONES_DARK) {
            meta.waveform_bg         = ImVec4(0.08f, 0.07f, 0.06f, 1.00f);
            meta.waveform_line       = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
            meta.waveform_selection  = ImVec4(0.95f, 0.55f, 0.15f, 0.20f);
            meta.grid_active         = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
            meta.grid_bg             = ImVec4(0.06f, 0.05f, 0.04f, 1.00f);
            meta.grid_beat           = meta.grid_bg; // Subtle
        } else if (theme == ThemeType::MONOKAI_PRO || theme == ThemeType::MONOKAI_PRO_OCTAGON) {
            meta.waveform_bg         = ImVec4(0.10f, 0.10f, 0.10f, 1.00f);
            meta.waveform_line       = (theme == ThemeType::MONOKAI_PRO) ? ImVec4(1.00f, 0.84f, 0.00f, 1.00f) : ImVec4(0.66f, 0.81f, 0.35f, 1.00f);
            meta.waveform_selection  = ImVec4(1.00f, 1.00f, 1.00f, 0.15f);
            meta.grid_active         = meta.waveform_line;
            meta.grid_bg             = ImVec4(0.11f, 0.11f, 0.11f, 1.00f);
            meta.grid_beat           = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);
        } else {
            // Modern Dark / Default
            meta.waveform_bg         = ImVec4(0.05f, 0.05f, 0.07f, 1.00f);
            meta.waveform_line       = ImVec4(0.30f, 0.50f, 0.90f, 1.00f);
            meta.waveform_selection  = ImVec4(0.39f, 0.59f, 1.00f, 0.25f);
            meta.grid_active         = ImVec4(0.30f, 0.50f, 0.90f, 1.00f);
            meta.grid_bg             = ImVec4(0.05f, 0.05f, 0.07f, 1.00f);
            meta.grid_beat           = ImVec4(0.10f, 0.10f, 0.15f, 1.00f);
        }

        return meta;
    }

    bool IsLight(ThemeType theme) {
        return (theme == ThemeType::SOLARIZED_LIGHT ||
                theme == ThemeType::GRUVBOX_LIGHT ||
                theme == ThemeType::MATERIAL_LIGHT);
    }

} // namespace UITheme
