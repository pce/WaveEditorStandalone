#ifndef IMGUI_WAVEDIT_STANDALONE_H
#define IMGUI_WAVEDIT_STANDALONE_H

#include <vector>
#include <string>
#include <memory>
#include <SDL.h>
#include <SDL_audio.h>
#include <SDL_render.h>
#include "imgui.h"

#include "WaveGenerator.hpp"

class WaveEditor {
public:
    WaveEditor();
    ~WaveEditor();

    void Init();
    void Update();
    void Render();
    void Shutdown();

    void LoadFile(const std::string& filePath);
    void ProcessBuffer();

    // Waveform manipulation
    void Trim();
    void Cut();
    void Slice();
    void ClearBuffer();
    void ApplyFade(bool fadeIn, float duration);
    void ApplyGain(float gain);
    void Normalize();
    void Reverse();
    void AddSilence(float duration, bool atStart = false);

    // Sound generation methods
    void GenerateWaveform(const std::string& preset, float frequency, float duration, float velocity = 1.0f);
    void GenerateScale(const std::string& preset, const std::string& root_note, const std::string& scale_type, int octave);
    void GenerateArpeggio(const std::string& preset, const std::string& root_note, const std::string& chord_type, int octave, float tempo);
    void GenerateEuclidean(const std::string& preset, const std::string& root_note, const std::string& scale_type, int octave, int steps, int pulses, float tempo);
    void UpdateSequenceFromGrid();

    // Export/Save
    void SaveAsWAV(const std::string& filename);

    // Getters
    const std::vector<float>& GetBuffer() const { return buffer; }
    bool HasContent() const { return !buffer.empty(); }
    float GetDuration() const { return buffer.size() / 44100.0f; }
    float GetSampleRate() const { return sample_rate_; }

    // Setters
    void SetBuffer(const std::vector<float>& new_buffer) { buffer = new_buffer; }
    void SetSampleRate(float sample_rate) { sample_rate_ = sample_rate; }

private:
    std::vector<float> buffer;
    std::vector<float> downsampledBuffer;
    int selectedRegionStart;
    int selectedRegionEnd;
    bool isStereo;
    float sample_rate_;

    // Sound generation
    std::unique_ptr<WaveGenerator> wave_generator_;
    std::string current_preset_;
    char note_input_[32];
    float generation_duration_;
    float generation_velocity_;
    int generation_octave_;

    // Sequence Grid State
    std::vector<NoteInfo> sequence_notes_;
    int grid_steps_;
    float grid_tempo_;

    // UI state
    bool show_generation_panel_;
    bool show_effects_panel_;
    bool show_export_panel_;
    bool show_sequence_grid_;

    // Generation status
    bool last_generation_success_;
    char generation_status_[256];

    // Audio output
    SDL_AudioDeviceID audio_device_;
    SDL_AudioSpec audio_spec_;
    std::vector<float> audio_buffer_;
    size_t audio_position_;
    bool audio_initialized_;
    float playback_volume_;

    // Editing state
    std::vector<float> clipboard_;
    bool is_playing_;
    float playback_position_;

    void Downsample();
    void DrawWaveform();
    void DrawToolbar();
    void DrawGenerationPanel();
    void DrawSequenceGrid();
    void DrawEffectsPanel();
    void DrawExportPanel();
    void DrawPlaybackControls();
    void UpdatePlayback();

    // Audio methods
    void InitAudio();
    void ShutdownAudio();
    void StartPlayback();
    void StopPlayback();
    static void AudioCallback(void* userdata, Uint8* stream, int len);

    // Helper methods
    void SelectRegion(int start, int end);
    void HandleWaveformClick(const ImVec2& mouse_pos, const ImVec2& canvas_pos, const ImVec2& canvas_size);
    std::vector<float> GetSelectedRegion();
    void ReplaceSelectedRegion(const std::vector<float>& new_data);

    void ApplyTheme();
};

#endif // IMGUI_WAVEDIT_STANDALONE_H
