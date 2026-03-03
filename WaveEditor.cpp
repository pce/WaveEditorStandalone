#include "WaveEditor.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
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
    , playback_position_(0.0f)
{
    wave_generator_ = std::make_unique<WaveGenerator>();
    memset(note_input_, 0, sizeof(note_input_));
    strcpy(note_input_, "C");
    memset(generation_status_, 0, sizeof(generation_status_));
}

WaveEditor::~WaveEditor() {
    ShutdownAudio();
}

void WaveEditor::Init() {
    InitAudio();
    ApplyTheme();
}

void WaveEditor::Update() {
    UpdatePlayback();
}

void WaveEditor::Shutdown() {
    ShutdownAudio();
}

void WaveEditor::ApplyTheme() {
    ImGuiStyle& style = ImGui::GetStyle();
    ImVec4* colors = style.Colors;

    style.WindowRounding = 4.0f;
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;
    style.ScrollbarRounding = 3.0f;
    style.TabRounding = 3.0f;
    style.WindowBorderSize = 1.0f;

    // Dark Modern Theme
    colors[ImGuiCol_Text]                   = ImVec4(0.95f, 0.95f, 0.95f, 1.00f);
    colors[ImGuiCol_TextDisabled]           = ImVec4(0.50f, 0.50f, 0.50f, 1.00f);
    colors[ImGuiCol_WindowBg]               = ImVec4(0.07f, 0.07f, 0.09f, 1.00f);
    colors[ImGuiCol_ChildBg]                = ImVec4(0.10f, 0.10f, 0.12f, 0.00f);
    colors[ImGuiCol_PopupBg]                = ImVec4(0.08f, 0.08f, 0.10f, 0.94f);
    colors[ImGuiCol_Border]                 = ImVec4(0.20f, 0.20f, 0.25f, 0.50f);
    colors[ImGuiCol_FrameBg]                = ImVec4(0.15f, 0.15f, 0.18f, 1.00f);
    colors[ImGuiCol_FrameBgHovered]         = ImVec4(0.25f, 0.25f, 0.30f, 1.00f);
    colors[ImGuiCol_FrameBgActive]          = ImVec4(0.30f, 0.30f, 0.35f, 1.00f);
    colors[ImGuiCol_TitleBg]                = ImVec4(0.04f, 0.04f, 0.05f, 1.00f);
    colors[ImGuiCol_TitleBgActive]          = ImVec4(0.10f, 0.10f, 0.15f, 1.00f);
    colors[ImGuiCol_MenuBarBg]              = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    colors[ImGuiCol_CheckMark]              = ImVec4(0.30f, 0.60f, 0.90f, 1.00f);
    colors[ImGuiCol_SliderGrab]             = ImVec4(0.30f, 0.60f, 0.90f, 0.80f);
    colors[ImGuiCol_SliderGrabActive]       = ImVec4(0.40f, 0.70f, 1.00f, 1.00f);
    colors[ImGuiCol_Button]                 = ImVec4(0.20f, 0.25f, 0.35f, 1.00f);
    colors[ImGuiCol_ButtonHovered]          = ImVec4(0.30f, 0.40f, 0.60f, 1.00f);
    colors[ImGuiCol_ButtonActive]           = ImVec4(0.40f, 0.50f, 0.80f, 1.00f);
    colors[ImGuiCol_Header]                 = ImVec4(0.20f, 0.25f, 0.35f, 0.55f);
    colors[ImGuiCol_HeaderHovered]          = ImVec4(0.30f, 0.40f, 0.60f, 0.80f);
    colors[ImGuiCol_HeaderActive]           = ImVec4(0.40f, 0.50f, 0.80f, 1.00f);
    colors[ImGuiCol_Tab]                    = ImVec4(0.10f, 0.10f, 0.15f, 0.86f);
    colors[ImGuiCol_TabHovered]             = ImVec4(0.30f, 0.40f, 0.60f, 1.00f);
    colors[ImGuiCol_TabActive]              = ImVec4(0.20f, 0.30f, 0.50f, 1.00f);
    colors[ImGuiCol_PlotLines]              = ImVec4(0.00f, 0.80f, 1.00f, 1.00f);
    colors[ImGuiCol_PlotHistogram]          = ImVec4(0.00f, 0.80f, 1.00f, 1.00f);
}

void WaveEditor::Render() {
    Update(); // Handle audio logic

    ImGui::BeginChild("WaveEditorMain", ImVec2(0, 0), true);

    // Waveform Visualization
    DrawWaveform();

    ImGui::Separator();

    // Playback and Toolbar
    DrawToolbar();
    DrawPlaybackControls();

    ImGui::Separator();

    // Bottom Panel with Tabs
    if (ImGui::BeginTabBar("WaveEditorTabs")) {
        if (ImGui::BeginTabItem("Generator")) {
            DrawGenerationPanel();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Sequence Grid")) {
            DrawSequenceGrid();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Effects")) {
            DrawEffectsPanel();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Export")) {
            DrawExportPanel();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::EndChild();
}

void WaveEditor::DrawWaveform() {
    ImVec2 canvas_size = ImVec2(ImGui::GetContentRegionAvail().x, 200);
    ImVec2 canvas_pos = ImGui::GetCursorScreenPos();

    ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.05f, 0.05f, 0.07f, 1.0f));
    ImGui::PlotLines("##Waveform", buffer.data(), (int)buffer.size(), 0, nullptr, -1.0f, 1.0f, canvas_size);
    ImGui::PopStyleColor();

    HandleWaveformClick(ImGui::GetIO().MousePos, canvas_pos, canvas_size);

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
    if (ImGui::Button("Clear")) ClearBuffer();
    ImGui::SameLine();
    if (ImGui::Button("Trim")) Trim();
    ImGui::SameLine();
    if (ImGui::Button("Reverse")) Reverse();
    ImGui::SameLine();
    if (ImGui::Button("Normalize")) Normalize();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::SliderFloat("Volume", &playback_volume_, 0.0f, 1.0f);
}

void WaveEditor::DrawPlaybackControls() {
    if (is_playing_) {
        if (ImGui::Button("Stop")) StopPlayback();
    } else {
        if (ImGui::Button("Play")) StartPlayback();
    }

    ImGui::SameLine();
    float progress = buffer.empty() ? 0.0f : (float)audio_position_ / buffer.size();
    ImGui::ProgressBar(progress, ImVec2(-1, 0));
}

void WaveEditor::DrawGenerationPanel() {
    auto presets = wave_generator_->GetPresetNames();

    if (ImGui::BeginCombo("Preset", current_preset_.c_str())) {
        for (int i = 0; i < presets.size(); i++) {
            bool is_selected = (current_preset_ == presets[i]);
            if (ImGui::Selectable(presets[i].c_str(), is_selected)) {
                current_preset_ = presets[i];
            }
        }
        ImGui::EndCombo();
    }

    // Root Note Dropdown
    static const char* root_notes[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static int current_root_idx = 0;
    if (ImGui::BeginCombo("Root Note", root_notes[current_root_idx])) {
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
    static const char* scale_types[] = { "major", "minor", "pentatonic", "chromatic", "phrygian", "lydian" };
    static int current_scale_idx = 0;
    if (ImGui::BeginCombo("Scale/Chord", scale_types[current_scale_idx])) {
        for (int n = 0; n < 6; n++) {
            bool is_selected = (current_scale_idx == n);
            if (ImGui::Selectable(scale_types[n], is_selected)) {
                current_scale_idx = n;
            }
        }
        ImGui::EndCombo();
    }

    ImGui::SliderInt("Octave", &generation_octave_, 0, 8);
    ImGui::SliderFloat("Duration (s)", &generation_duration_, 0.1f, 5.0f);
    ImGui::SliderFloat("Velocity", &generation_velocity_, 0.0f, 1.0f);

    ImGui::Separator();
    ImGui::Text("Sequence / Pattern");
    static int euclid_steps = 16;
    static int euclid_pulses = 7;
    static float tempo = 120.0f;
    ImGui::SliderInt("Steps", &euclid_steps, 1, 32);
    ImGui::SliderInt("Pulses", &euclid_pulses, 0, euclid_steps);
    ImGui::SliderFloat("Tempo", &tempo, 40.0f, 240.0f);

    if (ImGui::Button("Generate Wave")) {
        GenerateWaveform(current_preset_, WaveGenerator::NoteToFrequency(std::string(note_input_) + std::to_string(generation_octave_)), generation_duration_, generation_velocity_);
    }

    ImGui::SameLine();
    if (ImGui::Button("Arpeggio")) {
        GenerateArpeggio(current_preset_, note_input_, scale_types[current_scale_idx], generation_octave_, tempo);
    }

    ImGui::SameLine();
    if (ImGui::Button("Euclidean")) {
        GenerateEuclidean(current_preset_, note_input_, scale_types[current_scale_idx], generation_octave_, euclid_steps, euclid_pulses, tempo);
    }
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
                char label[32]; sprintf(label, "##c%d_%d", i, pitch);
                if (ImGui::InvisibleButton(label, ImVec2(cell_width, cell_height))) {
                    // Quick toggle logic could go here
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

void WaveEditor::DrawEffectsPanel() {
    static float gain_val = 1.2f;
    if (ImGui::Button("Apply Gain")) ApplyGain(gain_val);
    ImGui::SameLine(); ImGui::SliderFloat("Gain Amount", &gain_val, 0.0f, 4.0f);

    if (ImGui::Button("Fade In (0.5s)")) ApplyFade(true, 0.5f);
    ImGui::SameLine();
    if (ImGui::Button("Fade Out (0.5s)")) ApplyFade(false, 0.5f);

    if (ImGui::Button("Add 1s Silence")) AddSilence(1.0f);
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

void WaveEditor::GenerateArpeggio(const std::string& preset, const std::string& root, const std::string& type, int oct, float tempo) {
    grid_tempo_ = tempo;
    float note_dur = 60.0f / tempo / 2.0f;
    sequence_notes_ = WaveGenerator::CreateScale(root, type, oct, note_dur);
    for (size_t i = 0; i < sequence_notes_.size(); ++i) {
        sequence_notes_[i].start_time = i * note_dur;
        sequence_notes_[i].duration = note_dur * 0.9f;
    }
    grid_steps_ = sequence_notes_.size();

    buffer = wave_generator_->GenerateFromSequence(preset, sequence_notes_, sample_rate_);
    audio_position_ = 0;
}

void WaveEditor::GenerateEuclidean(const std::string& preset, const std::string& root, const std::string& type, int oct, int steps, int pulses, float tempo) {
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
    selectedRegionStart = -1;
    selectedRegionEnd = -1;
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
    if (selectedRegionStart == -1 || selectedRegionEnd == -1) return;
    int start = std::min(selectedRegionStart, selectedRegionEnd);
    int end = std::max(selectedRegionStart, selectedRegionEnd);
    std::vector<float> new_b(buffer.begin() + start, buffer.begin() + end);
    buffer = new_b;
    selectedRegionStart = -1;
    selectedRegionEnd = -1;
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

    int32_t dataSize = buffer.size() * 2;
    int32_t fileSize = 36 + dataSize;
    int16_t numChannels = 1;
    int32_t sampleRate = (int32_t)sample_rate_;
    int32_t byteRate = sampleRate * numChannels * 2;
    int16_t blockAlign = numChannels * 2;
    int16_t bitsPerSample = 16;

    file << "RIFF";
    file.write((char*)&fileSize, 4);
    file << "WAVEfmt ";
    int32_t fmtSize = 16;
    file.write((char*)&fmtSize, 4);
    int16_t format = 1; // PCM
    file.write((char*)&format, 2);
    file.write((char*)&numChannels, 2);
    file.write((char*)&sampleRate, 4);
    file.write((char*)&byteRate, 4);
    file.write((char*)&blockAlign, 2);
    file.write((char*)&bitsPerSample, 2);
    file << "data";
    file.write((char*)&dataSize, 4);

    for (float s : buffer) {
        int16_t sample = (int16_t)(std::clamp(s, -1.0f, 1.0f) * 32767.0f);
        file.write((char*)&sample, 2);
    }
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
        if (editor->is_playing_ && editor->audio_position_ < editor->buffer.size()) {
            output[i] = editor->buffer[editor->audio_position_++] * editor->playback_volume_;
        } else {
            output[i] = 0.0f;
            if (editor->is_playing_) editor->is_playing_ = false;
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
