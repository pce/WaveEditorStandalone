#include "WaveEditor.hpp"
#define _USE_MATH_DEFINES
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <algorithm>
#include <map>
#include <cstdint>
#include <cmath>
#include <fstream>
#include <iostream>
#include <filesystem>
#include <vector>

WaveEditor::WaveEditor()
    : selectedRegionStart(-1)
    , selectedRegionEnd(-1)
    , isStereo(false)
    , sample_rate_(44100.0f)
    , current_preset_("Pure Sine")
    , generation_duration_(1.0f)
    , generation_velocity_(0.8f)
    , generation_octave_(4)
    , grid_steps_(16)
    , grid_tempo_(120.0f)
    , show_generation_panel_(true)
    , show_effects_panel_(true)
    , show_export_panel_(true)
    , show_sequence_grid_(true)
    , last_generation_success_(false)
    , audio_device_(0)
    , audio_position_(0)
    , audio_initialized_(false)
    , playback_volume_(0.5f)
    , is_playing_(false)
    , is_looping_(false)
    , playback_position_(0.0f)
    , is_visual_mode_(false)
{
    wave_generator_ = std::make_unique<WaveGenerator>();
    history_manager_ = std::make_unique<HistoryManager>();
    assets_panel_ = std::make_unique<AssetsPanel>();
    assets_panel_->SetWaveEditorReference(this);
    assets_panel_->SetRootDirectory("sounds"); // Default assets folder
    memset(preset_name_input_, 0, sizeof(preset_name_input_));
    memset(note_input_, 0, sizeof(note_input_));
    strcpy(note_input_, "C");
    memset(generation_status_, 0, sizeof(generation_status_));
}

WaveEditor::~WaveEditor() {
    ShutdownAudio();
}

void WaveEditor::Init() {
    try {
        if (!std::filesystem::exists("sounds")) {
            std::filesystem::create_directories("sounds");
        }
    } catch (const std::exception& e) {
        std::cerr << "Error creating sounds directory: " << e.what() << std::endl;
    }

    InitAudio();

    // Professional User Settings Management
    LoadUserSettings();

    // Force theme application immediately after loading settings
    ApplyTheme();
    assets_panel_->Init();
}

void WaveEditor::Update() {
    HandleShortcuts();
    UpdatePlayback();
}

void WaveEditor::HandleEvent(SDL_Event& event) {
    if (event.type == SDL_DROPFILE) {
        char* dropped_filedir = event.drop.file;
        LoadFromWAV(std::string(dropped_filedir));
        SDL_free(dropped_filedir);
    }
}

void WaveEditor::Shutdown() {
    ShutdownAudio();
}

void WaveEditor::ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;


    style.WindowRounding = 6.0f;
    style.ChildRounding = 3.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 9.0f;
    style.TabRounding = 6.0f;
    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 1.0f;
    style.PopupBorderSize = 1.0f;
    style.FrameBorderSize = 1.0f;
    style.TabBorderSize = 1.0f;

    style.ItemSpacing = ImVec2(3, 3); //  ImVec2(10, 6); // Better tab separation?

    style.ItemInnerSpacing = ImVec2(6, 4);
    style.WindowPadding = ImVec2(3, 3);
    style.FramePadding = ImVec2(6, 4);

    // MODERN DARK (Deep Space) - Default "Sane" Defaults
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
    colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.40f, 0.60f, 1.00f, 1.00f);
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


    // High-precision Theme Overhaul
    switch (current_project_data_.settings.theme) {
        case UITheme::EARTH_TONES_DARK:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.12f, 0.11f, 0.10f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.15f, 0.13f, 0.11f, 0.70f);
            colors[ImGuiCol_PopupBg]            = ImVec4(0.18f, 0.16f, 0.14f, 0.98f);
            colors[ImGuiCol_Text]               = ImVec4(0.95f, 0.90f, 0.80f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.25f, 0.20f, 0.18f, 1.00f);
            colors[ImGuiCol_HeaderHovered]      = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
            colors[ImGuiCol_HeaderActive]       = ImVec4(0.95f, 0.55f, 0.15f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.25f, 0.20f, 0.18f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
            colors[ImGuiCol_ButtonActive]       = ImVec4(0.95f, 0.55f, 0.15f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.08f, 0.07f, 0.06f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
            colors[ImGuiCol_Tab]                = ImVec4(0.20f, 0.16f, 0.14f, 1.00f);
            colors[ImGuiCol_TabHovered]         = ImVec4(0.30f, 0.25f, 0.20f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(0.85f, 0.45f, 0.10f, 1.00f);
            colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.25f, 0.20f, 0.18f, 1.00f);
            colors[ImGuiCol_Separator]          = ImVec4(0.35f, 0.25f, 0.18f, 1.00f);
            colors[ImGuiCol_CheckMark]          = ImVec4(0.95f, 0.55f, 0.10f, 1.00f);
            break;

        case UITheme::SOLARIZED_DARK:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.00f, 0.17f, 0.21f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.03f, 0.21f, 0.26f, 1.00f);
            colors[ImGuiCol_PopupBg]            = ImVec4(0.04f, 0.23f, 0.28f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.51f, 0.58f, 0.59f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
            colors[ImGuiCol_HeaderHovered]      = ImVec4(0.15f, 0.36f, 0.41f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.15f, 0.36f, 0.41f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.00f, 0.13f, 0.16f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(0.16f, 0.50f, 0.44f, 1.00f);
            colors[ImGuiCol_Tab]                = ImVec4(0.00f, 0.13f, 0.16f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
            colors[ImGuiCol_Separator]          = ImVec4(0.04f, 0.26f, 0.32f, 1.00f);
            colors[ImGuiCol_CheckMark]          = ImVec4(0.16f, 0.50f, 0.44f, 1.00f);
            break;

        case UITheme::SOLARIZED_LIGHT:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.99f, 0.96f, 0.89f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.93f, 0.91f, 0.84f, 1.00f);
            colors[ImGuiCol_PopupBg]            = ImVec4(0.99f, 0.96f, 0.89f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.35f, 0.45f, 0.45f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.85f, 0.82f, 0.72f, 1.00f);
            colors[ImGuiCol_HeaderHovered]      = ImVec4(0.93f, 0.91f, 0.84f, 1.00f);
            colors[ImGuiCol_HeaderActive]       = ImVec4(0.80f, 0.77f, 0.67f, 1.00f);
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
            colors[ImGuiCol_Separator]          = ImVec4(0.85f, 0.82f, 0.72f, 1.00f);
            colors[ImGuiCol_CheckMark]          = ImVec4(0.53f, 0.57f, 0.00f, 1.00f);
            break;

        case UITheme::MONOKAI_PRO:
            style.WindowRounding = 4.0f;
            style.ChildRounding = 2.0f;
            style.FrameRounding = 2.0f;
            colors[ImGuiCol_WindowBg]           = ImVec4(0.16f, 0.16f, 0.16f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.11f, 0.11f, 0.11f, 1.00f);
            colors[ImGuiCol_PopupBg]            = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.97f, 0.97f, 0.95f, 1.00f);
            colors[ImGuiCol_TextDisabled]       = ImVec4(0.45f, 0.45f, 0.45f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
            colors[ImGuiCol_HeaderHovered]      = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.25f, 0.25f, 0.25f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.35f, 0.35f, 0.35f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.22f, 0.22f, 0.22f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(1.00f, 0.84f, 0.00f, 1.00f);
            colors[ImGuiCol_SliderGrabActive]   = ImVec4(1.00f, 0.94f, 0.20f, 1.00f);
            colors[ImGuiCol_Tab]                = ImVec4(0.18f, 0.18f, 0.18f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(1.00f, 0.43f, 0.35f, 1.00f);
            colors[ImGuiCol_Separator]          = ImVec4(0.30f, 0.30f, 0.30f, 1.00f);
            break;

        case UITheme::MONOKAI_PRO_OCTAGON:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.11f, 0.12f, 0.13f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.09f, 0.10f, 0.11f, 1.00f);
            colors[ImGuiCol_PopupBg]            = ImVec4(0.11f, 0.12f, 0.13f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.88f, 0.91f, 0.91f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.18f, 0.20f, 0.21f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.18f, 0.20f, 0.21f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.24f, 0.26f, 0.27f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.15f, 0.17f, 0.18f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(1.00f, 0.70f, 0.28f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(0.66f, 0.81f, 0.35f, 1.00f);
            break;

        case UITheme::AYU_EVOLVE:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.08f, 0.09f, 0.13f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.06f, 0.07f, 0.10f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.80f, 0.82f, 0.85f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.15f, 0.18f, 0.25f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.20f, 0.25f, 0.35f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.11f, 0.13f, 0.17f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(0.45f, 0.80f, 1.00f, 1.00f);
            colors[ImGuiCol_Tab]                = ImVec4(0.12f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_TabHovered]         = ImVec4(0.25f, 0.30f, 0.40f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(1.00f, 0.65f, 0.35f, 1.00f);
            break;

        case UITheme::GRUVBOX_LIGHT:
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
            colors[ImGuiCol_Separator]          = ImVec4(0.74f, 0.67f, 0.52f, 1.00f);
            colors[ImGuiCol_CheckMark]          = ImVec4(0.68f, 0.20f, 0.11f, 1.00f);
            break;

        case UITheme::MATERIAL_DARK:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.15f, 0.15f, 0.15f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.12f, 0.12f, 0.12f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.24f, 0.24f, 0.24f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.32f, 0.32f, 0.32f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.20f, 0.20f, 0.20f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(0.00f, 0.74f, 0.83f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(0.00f, 0.74f, 0.83f, 1.00f);
            break;

        case UITheme::MATERIAL_LIGHT:
            colors[ImGuiCol_WindowBg]           = ImVec4(0.98f, 0.98f, 0.98f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.94f, 0.94f, 0.94f, 1.00f);
            colors[ImGuiCol_PopupBg]            = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.13f, 0.13f, 0.13f, 1.00f);
            colors[ImGuiCol_TextDisabled]       = ImVec4(0.60f, 0.60f, 0.60f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
            colors[ImGuiCol_HeaderHovered]      = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.88f, 0.88f, 0.88f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.82f, 0.82f, 0.82f, 1.00f);
            colors[ImGuiCol_ButtonActive]       = ImVec4(0.75f, 0.75f, 0.75f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.92f, 0.92f, 0.92f, 1.00f);
            colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.88f, 0.88f, 0.88f, 1.00f);
            colors[ImGuiCol_FrameBgActive]      = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
            colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.25f, 0.35f, 0.40f, 1.00f);
            colors[ImGuiCol_Tab]                = ImVec4(0.90f, 0.90f, 0.90f, 1.00f);
            colors[ImGuiCol_TabHovered]         = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
            colors[ImGuiCol_Separator]          = ImVec4(0.85f, 0.85f, 0.85f, 1.00f);
            colors[ImGuiCol_CheckMark]          = ImVec4(0.38f, 0.49f, 0.55f, 1.00f);
            colors[ImGuiCol_Border]             = ImVec4(0.85f, 0.85f, 0.85f, 0.50f);
            break;

        case UITheme::DARK_MODERN:
        default: // MODERN DARK (Deep Space) - Handled by sane defaults above
            colors[ImGuiCol_WindowBg]           = ImVec4(0.09f, 0.09f, 0.11f, 1.00f);
            colors[ImGuiCol_ChildBg]            = ImVec4(0.12f, 0.12f, 0.15f, 1.00f);
            colors[ImGuiCol_PopupBg]            = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_Text]               = ImVec4(0.92f, 0.92f, 0.96f, 1.00f);
            colors[ImGuiCol_TextDisabled]       = ImVec4(0.44f, 0.44f, 0.48f, 1.00f);
            colors[ImGuiCol_Header]             = ImVec4(0.18f, 0.18f, 0.25f, 1.00f);
            colors[ImGuiCol_HeaderHovered]      = ImVec4(0.24f, 0.24f, 0.32f, 1.00f);
            colors[ImGuiCol_HeaderActive]       = ImVec4(0.30f, 0.30f, 0.40f, 1.00f);
            colors[ImGuiCol_Button]             = ImVec4(0.16f, 0.16f, 0.22f, 1.00f);
            colors[ImGuiCol_ButtonHovered]      = ImVec4(0.22f, 0.22f, 0.30f, 1.00f);
            colors[ImGuiCol_ButtonActive]       = ImVec4(0.10f, 0.10f, 0.15f, 1.00f);
            colors[ImGuiCol_FrameBg]            = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_FrameBgHovered]     = ImVec4(0.18f, 0.18f, 0.24f, 1.00f);
            colors[ImGuiCol_SliderGrab]         = ImVec4(0.30f, 0.50f, 0.90f, 1.00f);
            colors[ImGuiCol_SliderGrabActive]   = ImVec4(0.40f, 0.60f, 1.00f, 1.00f);
            colors[ImGuiCol_Tab]                = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
            colors[ImGuiCol_TabActive]          = ImVec4(0.20f, 0.40f, 0.85f, 1.00f);
            colors[ImGuiCol_Separator]          = ImVec4(0.20f, 0.20f, 0.26f, 1.00f);
            break;
    }


}

void WaveEditor::Render() {
    Update(); // Handle audio logic

    if (is_visual_mode_) {
        ImGui::Begin("VISUAL MODE", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoNav);
        ImGui::SetWindowPos(ImVec2(10, 10));
        ImGui::TextColored(ImVec4(1, 0.8f, 0, 1), "-- VISUAL --");
        ImGui::End();
    }

    ImGui::BeginChild("WaveEditorMain", ImVec2(0, 0), true);

    // Handle Drag and Drop for the whole window
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_WAV")) {
            const char* path = (const char*)payload->Data;
            LoadFromWAV(path);
        }
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PROJ")) {
            const char* path = (const char*)payload->Data;
            LoadProject(path);
        }
        ImGui::EndDragDropTarget();
    }

    // Waveform Visualization
    DrawWaveform();

    if (buffer.empty()) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        ImVec2 window_pos = ImGui::GetWindowPos();
        ImVec2 window_size = ImGui::GetWindowSize();
        const char* msg = "DRAG WAV AUDIO HERE";
        ImVec2 text_size = ImGui::CalcTextSize(msg);
        draw_list->AddText(ImVec2(window_pos.x + (window_size.x - text_size.x) * 0.5f,
                                 window_pos.y + 100),
                          IM_COL32(100, 100, 110, 200), msg);
    }

    ImGui::Separator();

    // Playback and Toolbar
    DrawToolbar();
    DrawPlaybackControls();

    ImGui::Separator();

    // Bottom Panel with Tabs
    if (ImGui::BeginTabBar("WaveEditorTabs", ImGuiTabBarFlags_None)) {
        if (ImGui::BeginTabItem(" Assets ")) {
            assets_panel_->Render();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" Presets ")) {
            DrawPresetsTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" Generator ")) {
            DrawGenerationPanel();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" Sequence Grid ")) {
            DrawSequenceGrid();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" Effects ")) {
            DrawEffectsPanel();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" MIDI & Arranger ")) {
            DrawMIDITab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" Settings ")) {
            DrawSettingsTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem(" Export ")) {
            DrawExportPanel();
            if (ImGui::Button("Export Compact MIDI (with SysEx Init)", ImVec2(-1, 0))) {
                std::string midiPath = "sounds/sequence.mid";
                if (SaveAsMIDI(midiPath)) {
                    std::cout << "MIDI Exported to: " << midiPath << std::endl;
                }
            }
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::EndChild();
}

void WaveEditor::DrawWaveform() {
    ImVec2 canvas_size = ImVec2(ImGui::GetContentRegionAvail().x, 200);
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();

    // Adjust Waveform background and line color for specific themes
    bool is_light_theme = (current_project_data_.settings.theme == UITheme::SOLARIZED_LIGHT ||
                          current_project_data_.settings.theme == UITheme::GRUVBOX_LIGHT ||
                          current_project_data_.settings.theme == UITheme::MATERIAL_LIGHT);

    bool is_earth_tones = (current_project_data_.settings.theme == UITheme::EARTH_TONES_DARK);

    ImVec4 bg_col = is_light_theme ? ImVec4(0.95f, 0.92f, 0.85f, 1.00f) :
                    (is_earth_tones ? ImVec4(0.08f, 0.07f, 0.06f, 1.00f) : ImVec4(0.05f, 0.05f, 0.07f, 1.00f));

    ImVec4 line_col = is_light_theme ? ImVec4(0.20f, 0.40f, 0.60f, 1.00f) :
                      (is_earth_tones ? ImVec4(0.85f, 0.45f, 0.10f, 1.00f) : ImVec4(0.00f, 0.80f, 1.00f, 1.00f));

    ImGui::PushStyleColor(ImGuiCol_FrameBg, bg_col);
    ImGui::PushStyleColor(ImGuiCol_PlotLines, line_col);
    ImGui::PlotLines("##Waveform", buffer.data(), (int)buffer.size(), 0, nullptr, -1.0f, 1.0f, canvas_size);
    ImGui::PopStyleColor(2);

    HandleWaveformClick(ImGui::GetIO().MousePos, canvas_pos, canvas_size);

    // Waveform Drag and Drop Target
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_WAV")) {
            const char* path = (const char*)payload->Data;
            LoadFromWAV(path);
        }
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET_PROJ")) {
            const char* path = (const char*)payload->Data;
            LoadProject(path);
        }
        ImGui::EndDragDropTarget();
    }

    // Draw Selection Overlay
    if (selectedRegionStart != -1 && selectedRegionEnd != -1) {
        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        float start_x = canvas_pos.x + (float)selectedRegionStart / buffer.size() * canvas_size.x;
        float end_x = canvas_pos.x + (float)selectedRegionEnd / buffer.size() * canvas_size.x;
        draw_list->AddRectFilled(ImVec2(start_x, canvas_pos.y), ImVec2(end_x, canvas_pos.y + canvas_size.y), IM_COL32(100, 150, 255, 60));
    }
}

void WaveEditor::HandleWaveformClick(const ImVec2& mouse_pos, const ImVec2& canvas_pos, const ImVec2& canvas_size) {
    if (ImGui::IsItemHovered() && ImGui::IsMouseDown(0)) {
        float rel_x = (mouse_pos.x - canvas_pos.x) / canvas_size.x;
        int sample_pos = (int)(rel_x * buffer.size());
        sample_pos = std::clamp(sample_pos, 0, (int)buffer.size());

        if (ImGui::IsMouseClicked(0)) {
            selectedRegionStart = sample_pos;
            selectedRegionEnd = sample_pos;
        } else {
            selectedRegionEnd = sample_pos;
        }
    }
}

void WaveEditor::DrawToolbar() {
    if (ImGui::Button("Undo") || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Z))) Undo();
    ImGui::SameLine();
    if (ImGui::Button("Redo") || (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_Y))) Redo();
    ImGui::SameLine();
    ImGui::Text("|");
    ImGui::SameLine();

    // Selection-based tools
    if (ImGui::Button("Copy (y)")) Copy();
    ImGui::SameLine();
    if (ImGui::Button("Paste (p)")) Paste();
    ImGui::SameLine();
    if (ImGui::Button("Cut (x)")) Cut();
    ImGui::SameLine();
    if (ImGui::Button("Trim")) Trim();
    ImGui::SameLine();
    if (ImGui::Button("Rev Sel")) ReverseSelection();
    ImGui::SameLine();

    static float slice_threshold = 0.1f;
    ImGui::SetNextItemWidth(80);
    ImGui::SliderFloat("##thr", &slice_threshold, 0.001f, 0.5f);
    ImGui::SameLine();
    if (ImGui::Button("Slice Thr")) SliceByThreshold(slice_threshold);

    ImGui::Separator();

    // Global Sample Tools
    if (ImGui::Button("Reverse All")) Reverse();
    ImGui::SameLine();
    if (ImGui::Button("Normalize All")) Normalize();
    ImGui::SameLine();

    static bool show_clear_confirm = false;
    if (ImGui::Button("Clear...")) show_clear_confirm = true;

    if (show_clear_confirm) {
        ImGui::OpenPopup("Clear Buffer?");
    }

    if (ImGui::BeginPopupModal("Clear Buffer?", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("This will delete the entire waveform.\nThis operation cannot be undone!\n\n");
        if (ImGui::Button("OK", ImVec2(120, 0))) { ClearBuffer(); show_clear_confirm = false; ImGui::CloseCurrentPopup(); }
        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(120, 0))) { show_clear_confirm = false; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }
}

void WaveEditor::DrawPlaybackControls() {
    if (is_playing_) {
        if (ImGui::Button("Stop")) StopPlayback();
    } else {
        if (ImGui::Button("Play")) StartPlayback();
    }

    ImGui::SameLine();
    ImGui::Checkbox("Loop", &is_looping_);

    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("Vol", &playback_volume_, 0.0f, 1.0f);

    ImGui::SameLine();
    float progress = buffer.empty() ? 0.0f : (float)audio_position_ / buffer.size();
    ImGui::ProgressBar(progress, ImVec2(-1, 0));
}

void WaveEditor::DrawGenerationPanel() {
    auto presets = wave_generator_->GetPresetNames();

    bool changed = false;
    if (ImGui::BeginCombo("Preset", current_preset_.c_str())) {
        for (int i = 0; i < presets.size(); i++) {
            bool is_selected = (current_preset_ == presets[i]);
            if (ImGui::Selectable(presets[i].c_str(), is_selected)) {
                current_preset_ = presets[i];
                changed = true;
            }
        }
        ImGui::EndCombo();
    }

    // Performance Parameters
    SynthPreset* p = wave_generator_->GetPresetMutable(current_preset_);
    if (p) {
        ImGui::Separator();
        ImGui::Text("Synth Parameters");

        if (ImGui::SliderFloat("Cutoff##Synth", &p->filter.cutoff, 20.0f, 10000.0f)) changed = true;

        if (ImGui::SliderFloat("Resonance##Synth", &p->filter.resonance, 0.1f, 10.0f)) changed = true;

        if (ImGui::SliderFloat("Env Mod##Synth", &p->filter.env_mod, 0.0f, 2.0f)) changed = true;

        if (ImGui::SliderFloat("Decay##Synth", &p->envelope.decay, 0.01f, 2.0f)) changed = true;

        if (changed && !sequence_notes_.empty()) {
            UpdateSequenceFromGrid();
        }
    }

    // Root Note Dropdown
    static const char* root_notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* scale_types_list[] = { "major", "minor", "pentatonic", "chromatic", "phrygian", "lydian", "acid" };
    static const char* arp_modes_list[] = { "up", "down", "updown", "random" };
    static int current_root_idx = 0;
    static int current_scale_idx = 0;
    static int current_arp_mode_idx = 0;

    static int euclid_steps = 16;
    static int euclid_pulses = 7;
    static float tempo = 120.0f;

    if (ImGui::BeginCombo("Root Note##Gen", root_notes[current_root_idx])) {
        for (int n = 0; n < 12; n++) {
            bool is_selected = (current_root_idx == n);
            if (ImGui::Selectable(root_notes[n], is_selected)) {
                current_root_idx = n;
                strcpy(note_input_, root_notes[n]);
            }
        }
        ImGui::EndCombo();
    }

    // Scale Type Dropdown
    if (ImGui::BeginCombo("Scale/Chord##Gen", scale_types_list[current_scale_idx])) {
        for (int n = 0; n < 7; n++) {
            bool is_selected = (current_scale_idx == n);
            if (ImGui::Selectable(scale_types_list[n], is_selected)) {
                current_scale_idx = n;
            }
        }
        ImGui::EndCombo();
    }

    // Arpeggio Mode Dropdown
    if (ImGui::BeginCombo("Arp Mode##Gen", arp_modes_list[current_arp_mode_idx])) {
        for (int n = 0; n < 4; n++) {
            bool is_selected = (current_arp_mode_idx == n);
            if (ImGui::Selectable(arp_modes_list[n], is_selected)) {
                current_arp_mode_idx = n;
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SliderInt("Octave##Gen", &generation_octave_, 0, 8);
    ImGui::SliderFloat("Duration (s)##Gen", &generation_duration_, 0.1f, 5.0f);
    ImGui::SliderFloat("Velocity##Gen", &generation_velocity_, 0.0f, 1.0f);

    ImGui::Separator();
    ImGui::Text("Sequence / Pattern");

    ImGui::SliderInt("Steps", &euclid_steps, 1, 32);
    ImGui::SliderInt("Pulses", &euclid_pulses, 0, euclid_steps);
    ImGui::SliderFloat("Tempo", &tempo, 40.0f, 240.0f);

    if (ImGui::Button("Generate Wave")) {
        PushHistory("Generate Wave");
        GenerateWaveform(current_preset_, WaveGenerator::NoteToFrequency(std::string(note_input_) + std::to_string(generation_octave_)), generation_duration_, generation_velocity_);
    }

    ImGui::SameLine();
    if (ImGui::Button("Arpeggio")) {
        std::string full_type = std::string(scale_types_list[current_scale_idx]) + " " + arp_modes_list[current_arp_mode_idx];
        GenerateArpeggio(current_preset_, note_input_, full_type, generation_octave_, tempo);
    }

    ImGui::SameLine();
    if (ImGui::Button("Euclidean")) {
        GenerateEuclidean(current_preset_, note_input_, scale_types_list[current_scale_idx], generation_octave_, euclid_steps, euclid_pulses, tempo);
    }
}

void WaveEditor::DrawPresetsTab() {
    auto preset_list = wave_generator_->GetPresetNames();
    bool changed = false;

    // Split view: List on left, Editing on right
    if (ImGui::BeginTable("PresetsLayout", 2, ImGuiTableFlags_Resizable)) {
        ImGui::TableSetupColumn("List", ImGuiTableColumnFlags_WidthFixed, 200.0f);
        ImGui::TableSetupColumn("Details", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();

        // --- LEFT COLUMN: PRESET BROWSER ---
        ImGui::TableSetColumnIndex(0);
        ImGui::TextDisabled("SYNTH PRESETS");
        if (ImGui::BeginChild("PresetListScroll", ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 4.5f))) {
            for (int i = 0; i < (int)preset_list.size(); i++) {
                bool is_selected = (current_preset_ == preset_list[i]);
                if (ImGui::Selectable(preset_list[i].c_str(), is_selected)) {
                    current_preset_ = preset_list[i];
                    memset(preset_name_input_, 0, sizeof(preset_name_input_));
                    strncpy(preset_name_input_, current_preset_.c_str(), sizeof(preset_name_input_) - 1);
                }
                if (is_selected) ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndChild();

        ImGui::Separator();
        ImGui::Text("Preset Name:");
        ImGui::SetNextItemWidth(-1);
        ImGui::InputText("##NewPresetName", preset_name_input_, sizeof(preset_name_input_));

        if (ImGui::Button("Save/Rename", ImVec2(ImGui::GetContentRegionAvail().x * 0.5f, 0))) {
            if (strlen(preset_name_input_) > 0) {
                SynthPreset* existing = wave_generator_->GetPresetMutable(current_preset_);
                if (existing) {
                    SynthPreset new_p = *existing;
                    new_p.name = preset_name_input_;
                    if (current_preset_ != new_p.name) {
                        wave_generator_->RemovePreset(current_preset_);
                    }
                    wave_generator_->AddPreset(new_p.name, new_p);
                    wave_generator_->SavePresetToFile(new_p.name);
                    current_preset_ = new_p.name;
                    SaveUserSettings();
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("New (Copy)", ImVec2(-1, 0))) {
            SynthPreset* existing = wave_generator_->GetPresetMutable(current_preset_);
            SynthPreset new_p;
            if (existing) new_p = *existing;

            std::string base_name = existing ? existing->name + " Copy" : "New Preset";
            new_p.name = base_name;
            wave_generator_->AddPreset(new_p.name, new_p);
            wave_generator_->SavePresetToFile(new_p.name);
            current_preset_ = new_p.name;
            strncpy(preset_name_input_, current_preset_.c_str(), sizeof(preset_name_input_) - 1);
        }

        // --- RIGHT COLUMN: ENGINE EDITING ---
        ImGui::TableSetColumnIndex(1);
        SynthPreset* p = wave_generator_->GetPresetMutable(current_preset_);

        if (p) {
            ImGui::BeginChild("EngineEditor", ImVec2(0, 0), false, ImGuiWindowFlags_AlwaysVerticalScrollbar);

            ImGui::TextColored(ImVec4(1, 0.8f, 0, 1), "EDITING: %s", current_preset_.c_str());

            ImGui::SameLine(ImGui::GetContentRegionAvail().x - 220);
            static int preview_octave = 4;
            ImGui::SetNextItemWidth(60);
            ImGui::DragInt("Oct##Preview", &preview_octave, 0.1f, 0, 8);
            ImGui::SameLine();
            if (ImGui::Button("Preview Sound", ImVec2(120, 0))) {
                float freq = 440.0f * std::pow(2.0f, (preview_octave - 4));
                GenerateWaveform(*p, freq, 1.0f, 0.8f);
            }

            ImGui::Separator();

            // ENGINE SELECTION
            if (ImGui::CollapsingHeader("0. ENGINE TYPE", ImGuiTreeNodeFlags_DefaultOpen)) {
                const char* engine_types[] = { "Bass/Lead (Standard)", "Drum/Percussion", "Drone/Texture", "Chord Stab" };
                int current_engine = (int)p->engine_type;

                ImGui::SetNextItemWidth(-1);
                if (ImGui::Combo("##EngineSelect", &current_engine, engine_types, 4)) {
                    p->engine_type = (EngineType)current_engine;
                    changed = true;
                }
                ImGui::TextDisabled("Note: This determines the underlying DSP synthesis model.");
            }

            // OSCILLATORS
            if (ImGui::CollapsingHeader("1. GENERATORS", ImGuiTreeNodeFlags_DefaultOpen)) {
                ImGui::Columns(2, "OscColumns", false);
                static const char* osc_types[] = { "Sine", "Saw", "Square", "Triangle", "Noise" };

                int o1 = (int)p->osc1_type;
                ImGui::Text("Oscillator 1");
                if (ImGui::Combo("##OSC1", &o1, osc_types, 5)) { p->osc1_type = (Upn::OscType)o1; changed = true; }

                ImGui::NextColumn();
                int o2 = (int)p->osc2_type;
                ImGui::Text("Oscillator 2");
                if (ImGui::Combo("##OSC2", &o2, osc_types, 5)) { p->osc2_type = (Upn::OscType)o2; changed = true; }

                ImGui::Columns(1);
                ImGui::Spacing();

                if (ImGui::SliderFloat("Osc Mix", &p->osc_mix, 0.0f, 1.0f, "%.2f")) changed = true;
                if (ImGui::SliderFloat("Detune", &p->detune, 0.0f, 0.1f, "%.4f")) changed = true;
                if (ImGui::SliderInt("Octave Offset", &p->octave_offset, -3, 3)) changed = true;
            }

            // DRUM & NOISE SPECIAL CONTROLS
            if (p->engine_type == EngineType::DRUM_PERC) {
                if (ImGui::CollapsingHeader("2. DRUM & NOISE ENGINE", ImGuiTreeNodeFlags_DefaultOpen)) {
                    if (ImGui::SliderFloat("Noise/Tone Mix", &p->osc_mix, 0.0f, 1.0f, "%.2f")) changed = true;

                    const char* noise_labels = "Brown\0Pink\0White\0\0";
                    if (ImGui::SliderFloat("Noise Color", &p->noise_color, 0.0f, 1.0f, "%.2f")) changed = true;
                    ImGui::SameLine(); ImGui::TextDisabled("(?)");
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Blend from Brown (0.0) to Pink (0.5) to White (1.0)");

                    if (ImGui::SliderFloat("Scale Noise", &p->noise_scale, 0.0f, 1.0f, "%.2f")) changed = true;
                    ImGui::SameLine(); ImGui::TextDisabled("(?)");
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Korg 770 Style: Pitch tracks the noise filter cutoff");

                    if (ImGui::SliderFloat("Tone Ratio", &p->tone_ratio, 0.5f, 4.0f, "%.3f")) changed = true;
                    ImGui::SameLine(); ImGui::TextDisabled("(?)");
                    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Frequency ratio for the second tonal oscillator (Metallic sounds)");
                }
            }

            // ENVELOPE
            if (ImGui::CollapsingHeader(p->engine_type == EngineType::DRUM_PERC ? "3. AMPLITUDE ENVELOPE" : "2. AMPLITUDE ENVELOPE (ADSR)", ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::SliderFloat("Attack", &p->envelope.attack, 0.001f, 1.0f, "%.3f s")) changed = true;
                if (ImGui::SliderFloat("Decay", &p->envelope.decay, 0.01f, 2.0f, "%.3f s")) changed = true;
                if (ImGui::SliderFloat("Sustain", &p->envelope.sustain, 0.0f, 1.0f, "%.2f")) changed = true;
                if (ImGui::SliderFloat("Release", &p->envelope.release, 0.01f, 3.0f, "%.3f s")) changed = true;
            }

            // FILTER
            if (ImGui::CollapsingHeader(p->engine_type == EngineType::DRUM_PERC ? "4. RESONANT FILTER" : "3. RESONANT FILTER", ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::SliderFloat("Cutoff##Preset", &p->filter.cutoff, 20.0f, 10000.0f, "%.0f Hz")) changed = true;
                if (ImGui::SliderFloat("Resonance##Preset", &p->filter.resonance, 0.1f, 10.0f, "%.2f")) changed = true;
                if (ImGui::SliderFloat("Env Mod##Preset", &p->filter.env_mod, 0.0f, 2.0f, "%.2f")) changed = true;
            }

            // EQ
            if (ImGui::CollapsingHeader("4. PARAMETRIC EQ")) {
                if (ImGui::Checkbox("Enable EQ", &p->eq_enabled)) changed = true;
                if (p->eq_enabled) {
                    if (ImGui::SliderFloat("Freq##EQ", &p->eq_freq, 20.0f, 15000.0f, "%.0f Hz")) changed = true;
                    if (ImGui::SliderFloat("Gain##EQ", &p->eq_gain_db, -18.0f, 18.0f, "%.1f dB")) changed = true;
                    if (ImGui::SliderFloat("Q##EQ", &p->eq_q, 0.1f, 10.0f, "%.2f")) changed = true;
                }
            }

            // DELAY
            if (ImGui::CollapsingHeader("5. BBD DELAY")) {
                if (ImGui::Checkbox("Enable Delay", &p->delay_enabled)) changed = true;
                if (p->delay_enabled) {
                    static const char* divisions[] = { "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
                    static int current_div = 2;
                    if (ImGui::Combo("Sync Division", &current_div, divisions, 7)) {
                        float beat_ms = (60000.0f / fx_tempo_);
                        if (current_div == 0) p->delay_ms = beat_ms;
                        else if (current_div == 1) p->delay_ms = beat_ms * 0.666f;
                        else if (current_div == 2) p->delay_ms = beat_ms * 0.5f;
                        else if (current_div == 3) p->delay_ms = beat_ms * 0.333f;
                        else if (current_div == 4) p->delay_ms = beat_ms * 0.25f;
                        else if (current_div == 5) p->delay_ms = beat_ms * 0.166f;
                        else if (current_div == 6) p->delay_ms = beat_ms * 0.125f;
                        changed = true;
                    }
                    if (ImGui::SliderFloat("Time (ms)", &p->delay_ms, 1.0f, 2000.0f, "%.0f ms")) changed = true;
                    if (ImGui::SliderFloat("Feedback", &p->delay_feedback, 0.0f, 0.95f, "%.2f")) changed = true;
                    if (ImGui::SliderFloat("Dry/Wet", &p->delay_mix, 0.0f, 1.0f, "%.2f")) changed = true;
                }
            }

            if (changed) {
                // Auto-save UI/Theme changes to professional user_settings.json
                SaveUserSettings();
            }

            if (changed && !sequence_notes_.empty()) {
                UpdateSequenceFromGrid();
            }

            ImGui::EndChild();
        } else {
            ImGui::Text("Select a preset to edit engine parameters.");
        }

        ImGui::EndTable();
    }
}

void WaveEditor::DrawSettingsTab() {
    ImGui::Text("Global Settings & UI");
    ImGui::Separator();

    static const char* themes[] = { "Modern Dark", "Earth Tones", "Solarized Dark", "Solarized Light", "Monokai Pro", "Monokai Pro Octagon", "Ayu Evolve", "Gruvbox Light", "Material Dark", "Material Light" };
    int current_theme = (int)current_project_data_.settings.theme;
    if (ImGui::Combo("UI Theme", &current_theme, themes, IM_ARRAYSIZE(themes))) {
        current_project_data_.settings.theme = (UITheme)current_theme;
        ApplyTheme();
        SaveUserSettings();
    }

    if (ImGui::SliderFloat("UI Scale", &current_project_data_.settings.ui_scale, 0.75f, 2.5f, "%.2f")) {
        if (current_project_data_.settings.ui_scale < 0.75f) current_project_data_.settings.ui_scale = 0.75f;
        SaveUserSettings();
    }
    ImGui::SameLine();
    if (ImGui::Button("Reset##Scale")) {
        current_project_data_.settings.ui_scale = 1.0f;
        SaveUserSettings();
    }

    if (ImGui::InputFloat("Master Tempo", &fx_tempo_, 1.0f, 300.0f)) {
        current_project_data_.settings.master_tempo = fx_tempo_;
        SaveUserSettings();
    }

    ImGui::Spacing();
    if (ImGui::Button("Save Settings Now", ImVec2(-1, 0))) {
        SaveUserSettings();
    }
}

void WaveEditor::DrawMIDITab() {
    // --- TOP SECTION: 4-TRACK MIXER ---
    ImGui::TextDisabled("4-TRACK MULTI-VOICE MIXER");
    if (ImGui::BeginTable("MixerTable", 4, ImGuiTableFlags_BordersInnerV)) {
        for (int i = 0; i < 4; i++) {
            ImGui::TableNextColumn();
            ImGui::PushID(i);

            // Ensure track exists in project data
            while (current_project_data_.tracks.size() <= i) {
                ProjectTrack new_track;
                new_track.name = "Track " + std::to_string(current_project_data_.tracks.size() + 1);
                current_project_data_.tracks.push_back(new_track);
            }
            ProjectTrack& track = current_project_data_.tracks[i];

            bool is_selected = (current_selected_track_ == i);
            if (is_selected) ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(1, 0.8f, 0, 1));

            ImGui::BeginChild("TrackMixer", ImVec2(0, 180), true);
            ImGui::Text("TRK %d", i + 1);
            ImGui::SameLine();
            if (ImGui::Selectable("##Sel", is_selected, 0, ImVec2(30, 0))) {
                current_selected_track_ = i;
            }

            ImGui::Columns(2, "MixerCols", false);
            ImGui::SetColumnWidth(0, 35);
            ImGui::VSliderFloat("##V", ImVec2(25, 90), &track.gain, 0.0f, 1.2f, "");

            ImGui::NextColumn();
            ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 2));
            if (ImGui::Checkbox("M", &track.muted)) current_project_data_.track_muted[i] = track.muted;
            ImGui::Checkbox("S", &track.solo);
            ImGui::PopStyleVar();

            ImGui::SetNextItemWidth(-1);
            ImGui::SliderFloat("P##T", &track.pan, -1.0f, 1.0f, "%.1f");

            ImGui::Separator();
            ImGui::Checkbox("EQ##M", &track.eq_enabled);
            ImGui::Checkbox("DLY##M", &track.delay_enabled);

            ImGui::Columns(1);
            ImGui::EndChild();

            if (is_selected) ImGui::PopStyleColor();
            ImGui::PopID();
        }
        ImGui::EndTable();
    }

    // --- COLLAPSIBLE FX SECTION ---
    if (current_selected_track_ >= 0 && current_selected_track_ < (int)current_project_data_.tracks.size()) {
        ProjectTrack& track = current_project_data_.tracks[current_selected_track_];
        if (ImGui::CollapsingHeader("TRACK FX TWEAK", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Columns(2, "TrackFXColumns", false);
            if (track.eq_enabled) {
                ImGui::Text("EQ Settings");
                ImGui::SetNextItemWidth(-1); ImGui::SliderFloat("Freq##TrackFX", &track.eq_freq, 20.0f, 10000.0f, "%.0f Hz");
                ImGui::SetNextItemWidth(-1); ImGui::SliderFloat("Gain##TrackFX", &track.eq_gain, -12.0f, 12.0f, "%.1f dB");
                ImGui::SetNextItemWidth(-1); ImGui::SliderFloat("Q##TrackFX", &track.eq_q, 0.1f, 10.0f, "%.2f");
            } else { ImGui::TextDisabled("EQ Disabled"); }

            ImGui::NextColumn();
            if (track.delay_enabled) {
                ImGui::Text("Delay Settings");
                ImGui::SetNextItemWidth(-1); ImGui::SliderFloat("Time##TrackFX", &track.delay_ms, 10.0f, 1000.0f, "%.0f ms");
                ImGui::SetNextItemWidth(-1); ImGui::SliderFloat("Feedback##TrackFX", &track.delay_feedback, 0.0f, 0.9f, "%.2f");
                ImGui::SetNextItemWidth(-1); ImGui::SliderFloat("Mix##TrackFX", &track.delay_mix, 0.0f, 1.0f, "%.2f");
            } else { ImGui::TextDisabled("Delay Disabled"); }
            ImGui::Columns(1);
        }
    }

    ImGui::Separator();

    // --- MIDDLE SECTION: BLOCK ARRANGER ---
    ImGui::TextDisabled("ARRANGER / LOOP BLOCKS");
    ImGui::Columns(2, "ArrangerColumns", false);

    // Left: List of frozen blocks
    ImGui::Text("Library");
    if (ImGui::BeginChild("BlockLibrary", ImVec2(0, 120), true)) {
        for (int i = 0; i < (int)current_project_data_.blocks.size(); i++) {
            if (ImGui::Selectable(current_project_data_.blocks[i].name.c_str(), current_selected_block_ == i)) {
                current_selected_block_ = i;
            }
            if (ImGui::BeginDragDropSource()) {
                ImGui::SetDragDropPayload("MIDI_BLOCK", &i, sizeof(int));
                ImGui::Text("Block: %s", current_project_data_.blocks[i].name.c_str());
                ImGui::EndDragDropSource();
            }
        }
    }
    ImGui::EndChild();

    if (ImGui::Button("Freeze Current to Block", ImVec2(-1, 0))) {
        char name[32];
        snprintf(name, 32, "Loop %zu", current_project_data_.blocks.size() + 1);
        FreezeCurrentToBlock(name);
    }

    ImGui::NextColumn();

    // Right: Timeline / Arrangement
    ImGui::Text("Timeline (Arrangement)");
    if (ImGui::BeginChild("TimelineScroll", ImVec2(0, 120), true)) {
        for (int i = 0; i < (int)current_project_data_.arranger_timeline.size(); i++) {
            int blockIdx = current_project_data_.arranger_timeline[i];
            std::string label = current_project_data_.blocks[blockIdx].name + "##" + std::to_string(i);
            if (ImGui::Button(label.c_str(), ImVec2(80, 0))) {
                current_project_data_.arranger_timeline.erase(current_project_data_.arranger_timeline.begin() + i);
            }
            ImGui::SameLine();
        }

        // Drop target to add to timeline
        ImGui::Dummy(ImVec2(100, 30));
        if (ImGui::BeginDragDropTarget()) {
            if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("MIDI_BLOCK")) {
                int blockIdx = *(const int*)payload->Data;
                AddBlockToTimeline(blockIdx);
            }
            ImGui::EndDragDropTarget();
        }
    }
    ImGui::EndChild();

    ImGui::Columns(1);
    ImGui::Separator();

    // --- BOTTOM SECTION: EXPORT ---
    if (ImGui::Button("Export Full Arrangement MIDI", ImVec2(-1, 0))) {
        SaveAsMIDI("sounds/arrangement_full.mid");
    }
}

void WaveEditor::FreezeCurrentToBlock(const std::string& name) {
    MidiBlock block;
    block.name = name;
    block.length_steps = grid_steps_;
    block.tempo = fx_tempo_;

    // Snapshot current 4 tracks (Simplified: taking current editor as track 1)
    block.tracks.resize(4);
    // For now we just clone the current track data into the block slots
    for(int i=0; i<4; i++) {
        block.tracks[i].name = "Track " + std::to_string(i+1);
        block.tracks[i].steps = grid_steps_;
    }

    current_project_data_.blocks.push_back(block);
}

void WaveEditor::AddBlockToTimeline(int blockIndex) {
    current_project_data_.arranger_timeline.push_back(blockIndex);
}

void WaveEditor::DrawSequenceGrid() {
    if (sequence_notes_.empty()) {
        ImGui::Text("No sequence. Use 'Arpeggio' or 'Euclidean'.");
        return;
    }

    static int octave_offset = 0;
    ImGui::Text("Pattern Grid (16 Steps)");
    ImGui::SameLine();
    if (ImGui::Button("Oct -")) octave_offset--;
    ImGui::SameLine();
    if (ImGui::Button("Oct +")) octave_offset++;
    ImGui::SameLine();
    if (ImGui::Button("Update Waveform")) UpdateSequenceFromGrid();

    float avail_width = ImGui::GetContentRegionAvail().x;
    int visible_steps = std::min(grid_steps_, 16);
    float cell_width = std::max(30.0f, (avail_width - 40) / visible_steps);
    float cell_height = 20.0f;

    ImVec2 grid_start = ImGui::GetCursorScreenPos();
    ImDrawList* draw_list = ImGui::GetWindowDrawList();

    // Compact 12-semitone view (one octave)
    if (ImGui::BeginChild("GridCompact", ImVec2(0, 12 * cell_height + 10), true)) {
        for (int i = 0; i < visible_steps; i++) {
            float step_time = i * (60.0f / grid_tempo_ / 2.0f);

            for (int pitch = 0; pitch < 12; pitch++) {
                ImVec2 p0 = ImVec2(grid_start.x + i * cell_width, grid_start.y + (11 - pitch) * cell_height);
                ImVec2 p1 = ImVec2(p0.x + cell_width - 1, p0.y + cell_height - 1);

                bool active = false;
                for (auto& n : sequence_notes_) {
                    if (std::abs(n.start_time - step_time) < 0.01f) {
                        float freq_oct = n.frequency / std::pow(2.0f, octave_offset);
                        float root_f = WaveGenerator::NoteToFrequency(std::string(note_input_) + std::to_string(generation_octave_));
                        float semitones = 12.0f * std::log2(freq_oct / root_f);
                        if (std::abs(std::round(semitones) - pitch) < 0.1f) active = true;
                    }
                }

                ImU32 col = active ? IM_COL32(100, 200, 255, 255) : IM_COL32(35, 35, 40, 255);
                if (i % 4 == 0 && !active) col = IM_COL32(45, 45, 50, 255); // Beat markers

                draw_list->AddRectFilled(p0, p1, col);

                ImGui::SetCursorScreenPos(p0);
                char label[32]; snprintf(label, sizeof(label), "##c%d_%d", i, pitch);
                if (ImGui::InvisibleButton(label, ImVec2(cell_width, cell_height))) {
                    // Toggle Note Logic
                    float root_f = WaveGenerator::NoteToFrequency(std::string(note_input_) + std::to_string(generation_octave_));
                    float target_freq = root_f * std::pow(2.0f, (pitch + octave_offset * 12.0f) / 12.0f);
                    float note_dur = 60.0f / grid_tempo_ / 2.0f;

                    bool found = false;
                    for (auto it = sequence_notes_.begin(); it != sequence_notes_.end(); ++it) {
                        if (std::abs(it->start_time - step_time) < 0.01f) {
                            if (std::abs(it->frequency - target_freq) < 1.0f) {
                                sequence_notes_.erase(it);
                                found = true;
                            } else {
                                it->frequency = target_freq;
                                found = true;
                            }
                            break;
                        }
                    }

                    if (!found) {
                        NoteInfo n;
                        n.frequency = target_freq;
                        n.start_time = step_time;
                        n.duration = note_dur * 0.8f;
                        n.velocity = 0.8f;
                        sequence_notes_.push_back(n);
                    }
                }
            }
        }
        ImGui::EndChild();
    }
}

void WaveEditor::UpdateSequenceFromGrid() {
    if (sequence_notes_.empty()) return;
    buffer = wave_generator_->GenerateFromSequence(current_preset_, sequence_notes_, sample_rate_);
    audio_position_ = 0;
}

std::vector<uint8_t> WaveEditor::GenerateSysExForPreset(const std::string& presetName) {
    SynthPreset* p = wave_generator_->GetPresetMutable(presetName);
    if (!p) return {};

    // Use the unified engine logic for SysEx generation
    Upn::BassSynth tempSynth;
    tempSynth.osc1_type = p->osc1_type;
    tempSynth.osc2_type = p->osc2_type;
    tempSynth.mix = p->osc_mix;
    tempSynth.detune = p->detune;
    tempSynth.envelope = p->envelope;
    tempSynth.filter = p->filter;

    return tempSynth.GenerateSysEx();
}

bool WaveEditor::SaveAsMIDI(const std::string& filePath) {
    std::ofstream file(filePath, std::ios::binary);
    if (!file.is_open()) return false;

    // --- MIDI HEADER ---
    file.write("MThd", 4);
    uint32_t headerLen = 0x06000000; // Big-endian 6
    file.write((char*)&headerLen, 4);
    uint16_t format = 0x0000; // Single track format
    file.write((char*)&format, 2);
    uint16_t numTracks = 0x0100; // Big-endian 1
    file.write((char*)&numTracks, 2);
    uint16_t division = 0xC001; // 480 PPQ (Big-endian 0x01E0) - using 0x1E0
    uint16_t ppq = 0xE001; // Swapped for endianness
    file.write((char*)&ppq, 2);

    // --- TRACK HEADER ---
    file.write("MTrk", 4);
    std::vector<uint8_t> trackData;

    // 1. Initial SysEx for Patch (Time 0)
    std::vector<uint8_t> sysex = GenerateSysExForPreset(current_preset_);
    trackData.push_back(0x00); // Delta time 0
    trackData.push_back(0xF0); // SysEx
    trackData.push_back((uint8_t)sysex.size() - 1); // Length (excluding F0)
    for(size_t i=1; i<sysex.size(); ++i) trackData.push_back(sysex[i]);

    // 2. Note Sequence
    for (const auto& note : sequence_notes_) {
        // Simple delta time conversion (very simplified for this export)
        trackData.push_back(0x00); // Delta 0
        trackData.push_back(0x90); // Note On Channel 1
        trackData.push_back((uint8_t)WaveGenerator::NoteToFrequency(std::string(note_input_) + "4")); // Note number placeholder
        trackData.push_back((uint8_t)(note.velocity * 127.0f));

        // Note Off (Delta time based on duration)
        trackData.push_back(0x81); // Variable length delta (Simplified: 128 ticks)
        trackData.push_back(0x00);
        trackData.push_back(0x80); // Note Off
        trackData.push_back((uint8_t)WaveGenerator::NoteToFrequency(std::string(note_input_) + "4"));
        trackData.push_back(0x00);
    }

    // End of Track
    trackData.push_back(0x00);
    trackData.push_back(0xFF);
    trackData.push_back(0x2F);
    trackData.push_back(0x00);

    uint32_t trackLen = (uint32_t)trackData.size();
    // Swap endianness for track length
    uint32_t trackLenBE = ((trackLen>>24)&0xff) | ((trackLen<<8)&0xff0000) | ((trackLen>>8)&0xff00) | ((trackLen<<24)&0xff000000);
    file.write((char*)&trackLenBE, 4);
    file.write((char*)trackData.data(), trackData.size());

    return true;
}

bool WaveEditor::LoadProject(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) return false;

    std::string line;
    std::string section;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') continue;
        if (line == "---METADATA---") { section = "METADATA"; continue; }
        if (line == "---SETTINGS---") { section = "SETTINGS"; continue; }
        if (line == "---TRACKS---") { section = "TRACKS"; continue; }

        if (line.find("SYSEX=") == 0) {
            std::string hex = line.substr(6);
            std::vector<uint8_t> data;
            for (size_t i = 0; i < hex.length(); i += 2) {
                data.push_back((uint8_t)std::stoul(hex.substr(i, 2), nullptr, 16));
            }
            if (!current_preset_.empty()) {
                auto* p = wave_generator_->GetPresetMutable(current_preset_);
                if (p) {
                    Upn::BassSynth temp;
                    temp.ApplySysEx(data);
                    p->osc1_type = temp.osc1_type;
                    p->osc2_type = temp.osc2_type;
                    p->osc_mix = temp.mix;
                    p->detune = temp.detune;
                    p->envelope = temp.envelope;
                    p->filter = temp.filter;
                }
            }
            continue;
        }

        size_t sep = line.find('=');
        if (sep == std::string::npos) continue;

        std::string key = line.substr(0, sep);
        std::string val = line.substr(sep + 1);

        if (section == "METADATA") {
            if (key == "name") current_project_data_.metadata.name = val;
            else if (key == "author") current_project_data_.metadata.author = val;
            else if (key == "description") current_project_data_.metadata.description = val;
        } else if (section == "SETTINGS") {
            if (key == "master_volume") current_project_data_.settings.master_volume = std::stof(val);
            else if (key == "master_tempo") {
                current_project_data_.settings.master_tempo = std::stof(val);
                fx_tempo_ = current_project_data_.settings.master_tempo;
            }
            else if (key == "sample_rate") sample_rate_ = std::stof(val);
            else if (key == "ui_scale") current_project_data_.settings.ui_scale = std::stof(val);
            else if (key == "theme") current_project_data_.settings.theme = (UITheme)std::stoi(val);
            else if (key == "current_preset") current_preset_ = val;
        } else if (section == "TRACKS") {
            if (key == "grid_tempo") grid_tempo_ = std::stoi(val);
            if (key == "grid_resolution") grid_steps_ = std::stoi(val);
        }
    }
    return true;
}

bool WaveEditor::SaveProject(const std::string& filePath) {
    std::ofstream file(filePath);
    if (!file.is_open()) return false;

    file << "UPNPROJ\nVERSION=1.0\n";
    file << "---METADATA---\n";
    file << "name=" << current_project_data_.metadata.name << "\n";
    file << "author=" << current_project_data_.metadata.author << "\n";

    file << "---SETTINGS---\n";
    file << "master_volume=" << current_project_data_.settings.master_volume << "\n";
    file << "master_tempo=" << fx_tempo_ << "\n";
    file << "sample_rate=" << sample_rate_ << "\n";
    file << "ui_scale=" << current_project_data_.settings.ui_scale << "\n";
    file << "theme=" << (int)current_project_data_.settings.theme << "\n";
    file << "current_preset=" << current_preset_ << "\n";

    file << "---TRACKS---\n";
    file << "grid_tempo=" << (int)fx_tempo_ << "\n";
    file << "grid_resolution=" << grid_steps_ << "\n";

    if (!current_preset_.empty()) {
        std::vector<uint8_t> sysex = GenerateSysExForPreset(current_preset_);
        file << "SYSEX=";
        for (uint8_t b : sysex) {
            char buf[3];
            snprintf(buf, 3, "%02X", b);
            file << buf;
        }
        file << "\n";
    }

    return true;
}

bool WaveEditor::SaveUserSettings() {
    try {
        if (!std::filesystem::exists("settings")) {
            std::filesystem::create_directories("settings");
        }

        json j;
        j["theme"] = (int)current_project_data_.settings.theme;
        j["ui_scale"] = current_project_data_.settings.ui_scale;
        j["master_tempo"] = fx_tempo_;
        j["current_preset"] = current_preset_;
        j["grid_steps"] = grid_steps_;

        std::ofstream file("settings/user_settings.json");
        if (file.is_open()) {
            file << j.dump(4);
            return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error saving user settings: " << e.what() << std::endl;
    }
    return false;
}

bool WaveEditor::LoadUserSettings() {
    try {
        std::ifstream file("settings/user_settings.json");
        if (!file.is_open()) return false;

        json j;
        file >> j;

        if (j.contains("theme")) current_project_data_.settings.theme = (UITheme)j["theme"].get<int>();
        if (j.contains("ui_scale")) current_project_data_.settings.ui_scale = j["ui_scale"].get<float>();
        if (j.contains("master_tempo")) {
            fx_tempo_ = j["master_tempo"].get<float>();
            current_project_data_.settings.master_tempo = fx_tempo_;
        }
        if (j.contains("current_preset")) current_preset_ = j["current_preset"].get<std::string>();
        if (j.contains("grid_steps")) grid_steps_ = j["grid_steps"].get<int>();

        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading user settings: " << e.what() << std::endl;
    }
    return false;
}

void WaveEditor::DrawEffectsPanel() {
    // --- GAIN & FADES ---
    if (ImGui::CollapsingHeader("Dynamics & Fades", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Columns(2, "GainColumns", false);
        ImGui::Text("Output Gain");
        ImGui::SliderFloat("##Gain", &fx_gain_db_, -24.0f, 24.0f, "%.1f dB");
        if (ImGui::Button("Apply Gain", ImVec2(-1, 0))) {
            ApplyGain(std::pow(10.0f, fx_gain_db_ / 20.0f));
        }

        ImGui::NextColumn();
        if (ImGui::Button("Normalize", ImVec2(-1, 0))) Normalize();
        if (ImGui::Button("Reverse", ImVec2(-1, 0))) Reverse();
        if (ImGui::Button("Add 1s Silence")) AddSilence(1.0f);

        ImGui::Columns(1);
        ImGui::Separator();

        static float fade_dur = 0.5f;
        ImGui::SetNextItemWidth(100);
        ImGui::DragFloat("Duration (s)", &fade_dur, 0.01f, 0.01f, 10.0f);
        ImGui::SameLine();
        if (ImGui::Button("Fade In")) ApplyFade(true, fade_dur);
        ImGui::SameLine();
        if (ImGui::Button("Fade Out")) ApplyFade(false, fade_dur);
    }

    // --- PITCH & TEMPO ---
    if (ImGui::CollapsingHeader("Pitch & Tempo", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::TextDisabled("Resampling-based Pitch (Changes Duration)");

        static const char* intervals[] = { "-12 (Oct)", "-7 (5th)", "-5 (4th)", "-1 (Semi)", "0", "+1 (Semi)", "+5 (4th)", "+7 (5th)", "+12 (Oct)" };
        static int interval_idx = 4;

        ImGui::SetNextItemWidth(150);
        if (ImGui::Combo("Intervals", &interval_idx, intervals, IM_ARRAYSIZE(intervals))) {
            int semi = 0;
            if (interval_idx == 0) semi = -12;
            else if (interval_idx == 1) semi = -7;
            else if (interval_idx == 2) semi = -5;
            else if (interval_idx == 3) semi = -1;
            else if (interval_idx == 5) semi = 1;
            else if (interval_idx == 6) semi = 5;
            else if (interval_idx == 7) semi = 7;
            else if (interval_idx == 8) semi = 12;
            fx_pitch_resample_ = std::pow(2.0f, semi / 12.0f);
        }

        ImGui::SameLine();
        ImGui::SetNextItemWidth(100);
        if (ImGui::InputFloat("Ratio##Pitch", &fx_pitch_resample_, 0.01f, 0.1f, "%.4f")) {
            if (fx_pitch_resample_ < 0.01f) fx_pitch_resample_ = 0.01f;
        }

        if (ImGui::Button("Apply Re-Pitch", ImVec2(-1, 0))) {
            ApplyPitchShift(fx_pitch_resample_);
        }
    }

    // --- TIME STRETCH ---
    if (ImGui::CollapsingHeader("Time Stretch", ImGuiTreeNodeFlags_DefaultOpen)) {
        static const char* stretch_modes[] = { "BEAT (Grains)", "DRONE (PaulStretch-ish)" };
        ImGui::Combo("Algorithm##Stretch", &fx_stretch_mode_, stretch_modes, IM_ARRAYSIZE(stretch_modes));

        ImGui::SliderFloat("Ratio##Stretch", &fx_stretch_ratio_, 0.25f, 4.0f, "%.2fx");

        ImGui::Separator();
        ImGui::Text("Tempo Matching");
        ImGui::SetNextItemWidth(100);
        ImGui::InputFloat("Target BPM##FX", &fx_tempo_, 1.0f, 10.0f, "%.1f");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(80);
        ImGui::InputInt("Bars##FX", &fx_bars_);

        if (ImGui::Button("Calculate Ratio from BPM##FX")) {
            // duration = (60 / bpm) * beats
            float target_dur = (60.0f / fx_tempo_) * (fx_bars_ * 4.0f);
            float current_dur = (float)buffer.size() / sample_rate_;
            if (current_dur > 0) fx_stretch_ratio_ = target_dur / current_dur;
        }

        if (ImGui::Button("Apply Time Stretch", ImVec2(-1, 0))) {
            PushHistory("Time Stretch");
            std::vector<float> processed;

            if (fx_stretch_mode_ == 0) { // BEAT / GRAINS
                int grainSize = (int)(0.04f * sample_rate_); // 40ms grains
                for (float i = 0; i < (float)buffer.size(); i += (grainSize * fx_stretch_ratio_)) {
                    int start = (int)i;
                    for (int j = 0; j < grainSize && (start + j) < (int)buffer.size(); ++j) {
                        processed.push_back(buffer[start + j]);
                    }
                }
            } else { // DRONE / INTERPOLATE
                // PaulStretch-lite: overlapping randomized grains
                int grainSize = (int)(0.15f * sample_rate_); // 150ms grains
                int hopSize = grainSize / 4;
                float targetSamples = buffer.size() * fx_stretch_ratio_;
                processed.resize((size_t)targetSamples, 0.0f);
                std::vector<float> window(grainSize);
                for(int i=0; i<grainSize; ++i) window[i] = 0.5f * (1.0f - cosf(2.0f * M_PI * i / (grainSize-1)));

                for (size_t outPos = 0; outPos < processed.size() - grainSize; outPos += hopSize) {
                    float inPos = (float)outPos / fx_stretch_ratio_;
                    int inIdx = (int)inPos;
                    if (inIdx + grainSize >= buffer.size()) break;

                    for (int j = 0; j < grainSize; ++j) {
                        processed[outPos + j] += buffer[inIdx + j] * window[j];
                    }
                }
            }
            buffer = processed;
            audio_position_ = 0;
        }
    }

    // --- LO-FI & CHARACTER ---
    if (ImGui::CollapsingHeader("Character & Lo-Fi")) {
        static int bit_depth = 12;
        static float downsample_factor = 1.0f;

        ImGui::SliderInt("Bit Depth", &bit_depth, 2, 16);
        ImGui::SliderFloat("Sample Rate Redux", &downsample_factor, 1.0f, 10.0f, "%.1fx");

        if (ImGui::Button("Crush (Mirage Style)", ImVec2(-1, 0))) {
            PushHistory("Bitcrush");
            float levels = std::pow(2.0f, (float)bit_depth);
            std::vector<float> crushed;
            for (float i = 0; i < (float)buffer.size(); i += downsample_factor) {
                float val = buffer[(int)i];
                // Quantize
                val = std::round(val * (levels/2.0f)) / (levels/2.0f);
                // Fill samples for downsampling effect
                for(int j=0; j<(int)downsample_factor && (crushed.size() < buffer.size()); ++j) {
                    crushed.push_back(val);
                }
            }
            buffer = crushed;
        }
    }

    // --- SEGMENTATION ---
    if (ImGui::CollapsingHeader("Auto-Slicer / Segmentation")) {
        static float auto_slice_threshold = 0.1f;
        static char export_base[64] = "segment";
        ImGui::InputText("Base Filename", export_base, 64);
        ImGui::SliderFloat("Threshold", &auto_slice_threshold, 0.001f, 0.5f);

        if (ImGui::Button("Auto-Export Segments", ImVec2(-1, 0))) {
            if (!buffer.empty()) {
                std::vector<int> slice_points;
                bool above = false;
                int min_silence_samples = (int)(0.05f * sample_rate_);
                int silence_counter = 0;

                for (int i = 0; i < (int)buffer.size(); ++i) {
                    float abs_val = std::abs(buffer[i]);
                    if (!above && abs_val > auto_slice_threshold) {
                        slice_points.push_back(i);
                        above = true;
                        silence_counter = 0;
                    } else if (above && abs_val < auto_slice_threshold) {
                        silence_counter++;
                        if (silence_counter > min_silence_samples) {
                            above = false;
                            slice_points.push_back(i); // End of segment
                        }
                    }
                }
                if (above) slice_points.push_back((int)buffer.size());

                // Export each pair of points
                for (size_t i = 0; i + 1 < slice_points.size(); i += 2) {
                    int start = slice_points[i];
                    int end = slice_points[i+1];
                    std::vector<float> segment(buffer.begin() + start, buffer.begin() + end);
                    char out_path[256];
                    snprintf(out_path, 256, "sounds/%s-%zu.wav", export_base, i/2);

                    // Save temporary copy of buffer to export
                    std::vector<float> original = buffer;
                    buffer = segment;
                    SaveAsWAV(out_path);
                    buffer = original;
                }
            }
        }
    }

}

void WaveEditor::DrawExportPanel() {
    static char filename[256] = "output.wav";
    ImGui::InputText("Filename", filename, 256);
    if (ImGui::Button("Export to WAV")) {
        SaveAsWAV(filename);
    }
}

// Sound Generation logic
void WaveEditor::GenerateWaveform(const std::string& preset, float freq, float dur, float vel) {
    auto new_buffer = wave_generator_->GenerateWave(preset, freq, dur, sample_rate_, vel);
    buffer = new_buffer;
    audio_position_ = 0;
}

void WaveEditor::GenerateWaveform(const SynthPreset& preset, float freq, float dur, float vel) {
    auto new_buffer = wave_generator_->GenerateWave(preset, freq, dur, sample_rate_, vel);

    // Apply Mixer Track FX if we are currently in the Mixer context
    if (current_selected_track_ >= 0 && current_selected_track_ < (int)current_project_data_.tracks.size()) {
        const ProjectTrack& track = current_project_data_.tracks[current_selected_track_];

        // Apply Track EQ
        if (track.eq_enabled) {
            Upn::EQBand eq;
            eq.frequency = track.eq_freq;
            eq.gain_db = track.eq_gain;
            eq.Q = track.eq_q;
            eq.UpdateCoefficients(sample_rate_);
            for (float& s : new_buffer) s = eq.Process(s);
        }

        // Apply Track Delay
        if (track.delay_enabled) {
            Upn::Delay delay;
            delay.dry_mix = 1.0f;
            delay.wet_mix = track.delay_mix;
            delay.feedback = track.delay_feedback;
            delay.SetTime(track.delay_ms, sample_rate_);
            for (float& s : new_buffer) s = delay.Process(s);
        }
    }

    buffer = new_buffer;
    audio_position_ = 0;
}

void WaveEditor::HandleShortcuts() {
    if (ImGui::IsAnyItemActive()) return;

    ImGuiIO& io = ImGui::GetIO();

    if (ImGui::IsKeyPressed(ImGuiKey_Q)) exit(0);
    if (ImGui::IsKeyPressed(ImGuiKey_U)) Undo();
    if (ImGui::IsKeyPressed(ImGuiKey_R)) Redo();
    if (ImGui::IsKeyPressed(ImGuiKey_X)) Cut();
    if (ImGui::IsKeyPressed(ImGuiKey_Y)) Copy();
    if (ImGui::IsKeyPressed(ImGuiKey_P)) Paste();
    if (ImGui::IsKeyPressed(ImGuiKey_N)) NewFromClipboard();
    if (ImGui::IsKeyPressed(ImGuiKey_V)) is_visual_mode_ = !is_visual_mode_;
    if (ImGui::IsKeyPressed(ImGuiKey_Space)) {
        if (is_playing_) StopPlayback(); else StartPlayback();
    }
}

void WaveEditor::PushHistory(const std::string& description) {
    if (!buffer.empty()) {
        history_manager_->PushState(buffer, description);
    }
}

void WaveEditor::Undo() {
    auto state = history_manager_->Undo();
    if (state) {
        buffer = state->buffer;
        audio_position_ = 0;
    }
}

void WaveEditor::Redo() {
    auto state = history_manager_->Redo();
    if (state) {
        buffer = state->buffer;
        audio_position_ = 0;
    }
}

void WaveEditor::LoadFromWAV(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);
    if (!file.is_open()) return;

    char header[44];
    file.read(header, 44);

    // Very basic WAV loader (PCM, 16-bit)
    int16_t numChannels = *reinterpret_cast<int16_t*>(&header[22]);
    int32_t sampleRate = *reinterpret_cast<int32_t*>(&header[24]);
    int16_t bitsPerSample = *reinterpret_cast<int16_t*>(&header[34]);

    if (bitsPerSample != 16) return; // Only 16-bit supported currently

    std::vector<float> new_buffer;
    int16_t left, right;

    if (numChannels == 2) {
        // Stereo: Mix to Mono
        while (file.read(reinterpret_cast<char*>(&left), 2) &&
               file.read(reinterpret_cast<char*>(&right), 2)) {
            float mixed = (static_cast<float>(left) + static_cast<float>(right)) * 0.5f;
            new_buffer.push_back(mixed / 32767.0f);
        }
    } else {
        // Mono
        int16_t sample16;
        while (file.read(reinterpret_cast<char*>(&sample16), 2)) {
            new_buffer.push_back(static_cast<float>(sample16) / 32767.0f);
        }
    }

    if (!new_buffer.empty()) {
        PushHistory("Load WAV");
        buffer = new_buffer;
        sample_rate_ = (float)sampleRate;
        audio_position_ = 0;
        selectedRegionStart = -1;
        selectedRegionEnd = -1;
    }
}

void WaveEditor::NewFromClipboard() {
    if (clipboard_.empty()) return;
    PushHistory("New From Clipboard");
    buffer = clipboard_;
    selectedRegionStart = -1;
    selectedRegionEnd = -1;
    audio_position_ = 0;
}

void WaveEditor::GenerateArpeggio(const std::string& preset, const std::string& root, const std::string& type, int oct, float tempo) {
    PushHistory("Generate Arpeggio");
    grid_tempo_ = tempo;
    float note_dur = 60.0f / tempo / 2.0f;

    // We use the generator's internal buffer logic to fill our sequence_notes_
    // This ensures modes like "random" or "updown" are captured for the grid
    std::vector<float> tmp = wave_generator_->GenerateArpeggioBuffer(preset, root, type, oct, tempo, sample_rate_);

    // To keep the grid in sync, we need the NoteInfo.
    // For now, let's manually replicate the logic so the Grid matches the generated sound.
    std::string clean_type = type;
    size_t space = clean_type.find(' ');
    std::string mode = "up";
    if (space != std::string::npos) {
        mode = clean_type.substr(space + 1);
        clean_type = clean_type.substr(0, space);
    }

    std::vector<int> intervals;
    if (clean_type == "minor") intervals = {0, 3, 7, 10, 12, 15, 19};
    else if (clean_type == "major") intervals = {0, 4, 7, 11, 12, 16, 19};
    else if (clean_type == "pentatonic") intervals = {0, 2, 4, 7, 9, 12};
    else if (clean_type == "acid") intervals = {0, 0, 12, 0, 7, 0, 12, 12, 24, 12, 0};
    else intervals = {0, 4, 7, 12};

    if (mode == "down") std::reverse(intervals.begin(), intervals.end());
    else if (mode == "updown") {
        auto rev = intervals; std::reverse(rev.begin(), rev.end());
        if (rev.size() > 2) intervals.insert(intervals.end(), rev.begin() + 1, rev.end() - 1);
    }

    float root_f = WaveGenerator::NoteToFrequency(root + std::to_string(oct));
    sequence_notes_.clear();
    for (size_t i = 0; i < 16; ++i) {
        NoteInfo n;
        int idx = i % intervals.size();
        n.frequency = root_f * std::pow(2.0f, intervals[idx] / 12.0f);
        n.duration = note_dur * 0.9f;
        n.velocity = (i % 4 == 0) ? 1.0f : 0.7f;
        n.start_time = i * note_dur;
        sequence_notes_.push_back(n);
    }
    grid_steps_ = 16;

    buffer = wave_generator_->GenerateFromSequence(preset, sequence_notes_, sample_rate_);
    audio_position_ = 0;
}

void WaveEditor::GenerateEuclidean(const std::string& preset, const std::string& root, const std::string& type, int oct, int steps, int pulses, float tempo) {
    PushHistory("Generate Euclidean");
    grid_tempo_ = tempo;
    grid_steps_ = steps;

    auto pattern = WaveGenerator::GenerateEuclidean(steps, pulses);
    auto scale = WaveGenerator::CreateScale(root, type, oct, 0.5f);
    float step_dur = 60.0f / tempo / 2.0f;

    sequence_notes_.clear();
    for (int i = 0; i < steps; ++i) {
        if (pattern[i]) {
            NoteInfo n;
            n.frequency = scale[i % scale.size()].frequency;
            n.duration = step_dur * 0.8f;
            n.velocity = (i % 4 == 0) ? 1.0f : 0.7f;
            n.start_time = i * step_dur;
            sequence_notes_.push_back(n);
        }
    }

    buffer = wave_generator_->GenerateFromSequence(preset, sequence_notes_, sample_rate_);
    audio_position_ = 0;
}

// Editing logic
void WaveEditor::ClearBuffer() {
    StopPlayback();
    buffer.clear();
    sequence_notes_.clear();
    selectedRegionStart = -1;
    selectedRegionEnd = -1;
}

bool WaveEditor::HasSelection() const {
    return selectedRegionStart != -1 && selectedRegionEnd != -1 && selectedRegionStart != selectedRegionEnd;
}

void WaveEditor::Copy() {
    if (!HasSelection()) return;
    int start = std::min(selectedRegionStart, selectedRegionEnd);
    int end = std::max(selectedRegionStart, selectedRegionEnd);
    clipboard_.assign(buffer.begin() + start, buffer.begin() + end);
}

void WaveEditor::Paste() {
    if (clipboard_.empty()) return;
    PushHistory("Paste");

    if (HasSelection()) {
        int start = std::min(selectedRegionStart, selectedRegionEnd);
        int end = std::max(selectedRegionStart, selectedRegionEnd);
        buffer.erase(buffer.begin() + start, buffer.begin() + end);
        buffer.insert(buffer.begin() + start, clipboard_.begin(), clipboard_.end());
    } else {
        int pos = (selectedRegionStart == -1) ? (int)buffer.size() : selectedRegionStart;
        buffer.insert(buffer.begin() + pos, clipboard_.begin(), clipboard_.end());
    }
    audio_position_ = 0;
}

void WaveEditor::ReverseSelection() {
    if (!HasSelection()) return;
    PushHistory("Reverse Selection");
    int start = std::min(selectedRegionStart, selectedRegionEnd);
    int end = std::max(selectedRegionStart, selectedRegionEnd);
    std::reverse(buffer.begin() + start, buffer.begin() + end);
}

void WaveEditor::Normalize() {
    float max_v = 0.0f;
    for (float s : buffer) max_v = std::max(max_v, std::abs(s));
    if (max_v > 0) {
        for (float& s : buffer) s /= max_v;
    }
}

void WaveEditor::Reverse() {
    std::reverse(buffer.begin(), buffer.end());
}

void WaveEditor::ApplyGain(float gain) {
    for (float& s : buffer) s *= gain;
}

void WaveEditor::ApplyFade(bool fadeIn, float duration) {
    int samples = (int)(duration * sample_rate_);
    samples = std::min(samples, (int)buffer.size());
    for (int i = 0; i < samples; i++) {
        float factor = (float)i / samples;
        if (!fadeIn) factor = 1.0f - factor;
        int idx = fadeIn ? i : (buffer.size() - samples + i);
        buffer[idx] *= factor;
    }
}

void WaveEditor::Trim() {
    if (!HasSelection()) return;
    int start = std::min(selectedRegionStart, selectedRegionEnd);
    int end = std::max(selectedRegionStart, selectedRegionEnd);
    std::vector<float> new_b(buffer.begin() + start, buffer.begin() + end);
    buffer = new_b;
    selectedRegionStart = -1;
    selectedRegionEnd = -1;
    audio_position_ = 0;
}

void WaveEditor::Cut() {
    if (!HasSelection()) return;
    Copy(); // Copy to clipboard first
    int start = std::min(selectedRegionStart, selectedRegionEnd);
    int end = std::max(selectedRegionStart, selectedRegionEnd);
    buffer.erase(buffer.begin() + start, buffer.begin() + end);
    selectedRegionStart = -1;
    selectedRegionEnd = -1;
    audio_position_ = 0;
}

void WaveEditor::Slice() {
    // Basic slice: split at current selection start or current play head
    if (selectedRegionStart != -1) {
        // Implementation depends on multi-track/clip logic,
        // for now we just trim to selection as a "slice" action
        Trim();
    }
}

void WaveEditor::ApplyPitchShift(float pitchSemi) {
    if (buffer.empty()) return;
    PushHistory("Pitch Shift (Resample)");

    // pitchSemi > 1.0 means higher pitch (shorter duration)
    // pitchSemi < 1.0 means lower pitch (longer duration)
    ma_uint32 targetSampleRate = (ma_uint32)(sample_rate_ / pitchSemi);
    ma_data_converter_config config = ma_data_converter_config_init(ma_format_f32, ma_format_f32, 1, 1, (ma_uint32)sample_rate_, targetSampleRate);

    ma_data_converter converter;
    if (ma_data_converter_init(&config, NULL, &converter) != MA_SUCCESS) return;

    ma_uint64 frameCountIn = buffer.size();
    ma_uint64 frameCountOut;
    ma_data_converter_get_expected_output_frame_count(&converter, frameCountIn, &frameCountOut);

    std::vector<float> outputBuffer((size_t)frameCountOut);
    ma_uint64 framesRead = frameCountIn;
    ma_uint64 framesWritten = frameCountOut;

    ma_data_converter_process_pcm_frames(&converter, buffer.data(), &framesRead, outputBuffer.data(), &framesWritten);

    buffer = outputBuffer;
    ma_data_converter_uninit(&converter, NULL);
    audio_position_ = 0;
}

void WaveEditor::SliceByThreshold(float threshold) {
    if (buffer.empty()) return;

    std::vector<int> slice_points;
    bool above = false;
    int min_silence_samples = (int)(0.05f * sample_rate_); // 50ms min gap
    int silence_counter = 0;

    for (int i = 0; i < (int)buffer.size(); ++i) {
        float abs_val = std::abs(buffer[i]);
        if (!above && abs_val > threshold) {
            slice_points.push_back(i);
            above = true;
            silence_counter = 0;
        } else if (above && abs_val < threshold) {
            silence_counter++;
            if (silence_counter > min_silence_samples) {
                above = false;
            }
        }
    }

    if (!slice_points.empty()) {
        // For this standalone editor, we'll select the first detected slice
        selectedRegionStart = slice_points[0];
        selectedRegionEnd = (slice_points.size() > 1) ? slice_points[1] : (int)buffer.size();
        std::cout << "Detected " << slice_points.size() << " slices. Selected first." << std::endl;
    }
}

void WaveEditor::AddSilence(float duration, bool atStart) {
    std::vector<float> silence((int)(duration * sample_rate_), 0.0f);
    if (atStart) buffer.insert(buffer.begin(), silence.begin(), silence.end());
    else buffer.insert(buffer.end(), silence.begin(), silence.end());
}

// WAV Export
void WaveEditor::SaveAsWAV(const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) return;

    int32_t dataSize = (int32_t)(buffer.size() * 2);
    int32_t fileSize = 36 + dataSize;
    int16_t numChannels = 1;
    int32_t sampleRate = (int32_t)sample_rate_;
    int16_t bitsPerSample = 16;
    int32_t byteRate = sampleRate * numChannels * (bitsPerSample / 8);
    int16_t blockAlign = numChannels * (bitsPerSample / 8);

    file.write("RIFF", 4);
    file.write(reinterpret_cast<const char*>(&fileSize), 4);
    file.write("WAVE", 4);
    file.write("fmt ", 4);

    int32_t fmtSize = 16;
    file.write(reinterpret_cast<const char*>(&fmtSize), 4);
    int16_t format = 1; // PCM
    file.write(reinterpret_cast<const char*>(&format), 2);
    file.write(reinterpret_cast<const char*>(&numChannels), 2);
    file.write(reinterpret_cast<const char*>(&sampleRate), 4);
    file.write(reinterpret_cast<const char*>(&byteRate), 4);
    file.write(reinterpret_cast<const char*>(&blockAlign), 2);
    file.write(reinterpret_cast<const char*>(&bitsPerSample), 2);

    file.write("data", 4);
    file.write(reinterpret_cast<const char*>(&dataSize), 4);

    for (float s : buffer) {
        int16_t sample = static_cast<int16_t>(std::clamp(s, -1.0f, 1.0f) * 32767.0f);
        file.write(reinterpret_cast<const char*>(&sample), 2);
    }
    file.close();
}

// Audio Implementation
void WaveEditor::InitAudio() {
    SDL_AudioSpec desired;
    SDL_zero(desired);
    desired.freq = (int)sample_rate_;
    desired.format = AUDIO_F32SYS;
    desired.channels = 1;
    desired.samples = 1024;
    desired.callback = AudioCallback;
    desired.userdata = this;

    audio_device_ = SDL_OpenAudioDevice(NULL, 0, &desired, &audio_spec_, 0);
    if (audio_device_ != 0) audio_initialized_ = true;
}

void WaveEditor::ShutdownAudio() {
    if (audio_device_ != 0) {
        SDL_CloseAudioDevice(audio_device_);
        audio_device_ = 0;
    }
}

void WaveEditor::AudioCallback(void* userdata, Uint8* stream, int len) {
    WaveEditor* editor = (WaveEditor*)userdata;
    float* output = (float*)stream;
    int num_samples = len / sizeof(float);

    for (int i = 0; i < num_samples; i++) {
        if (editor->is_playing_ && !editor->buffer.empty()) {
            if (editor->audio_position_ >= editor->buffer.size()) {
                if (editor->is_looping_) {
                    editor->audio_position_ = 0;
                } else {
                    editor->is_playing_ = false;
                }
            }

            if (editor->is_playing_) {
                output[i] = editor->buffer[editor->audio_position_++] * editor->playback_volume_;
            } else {
                output[i] = 0.0f;
            }
        } else {
            output[i] = 0.0f;
        }
    }
}

void WaveEditor::StartPlayback() {
    if (!audio_initialized_ || buffer.empty()) return;
    audio_position_ = 0;
    is_playing_ = true;
    SDL_PauseAudioDevice(audio_device_, 0);
}

void WaveEditor::StopPlayback() {
    is_playing_ = false;
    SDL_PauseAudioDevice(audio_device_, 1);
}

void WaveEditor::UpdatePlayback() {
    // Logic handled in callback mainly
}
