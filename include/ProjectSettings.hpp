#ifndef PROJECT_SETTINGS_HPP
#define PROJECT_SETTINGS_HPP

#include <string>
#include <vector>
#include <map>

struct ProjectMetadata {
    std::string name = "Untitled Project";
    std::string author = "User";
    std::string description = "";
    std::string version = "1.0";
    double created = 0.0;
    double modified = 0.0;
};

// Compact MIDI SysEx / Patch definition for hardware-like initialization
struct MidiSysExPatch {
    uint8_t manufacturer_id = 0x7D; // Educational/Research
    uint8_t model_id = 0x01;
    std::vector<uint8_t> data;     // Raw patch data for FM/Subtractive params
    uint8_t program_change = 0;    // Standard MIDI Program Change
};

enum class ThemeType {
    DARK_MODERN,
    EARTH_TONES_DARK,
    SOLARIZED_DARK,
    SOLARIZED_LIGHT,
    MONOKAI_PRO,
    MONOKAI_PRO_OCTAGON,
    AYU_EVOLVE,
    GRUVBOX_LIGHT,
    MATERIAL_DARK,
    MATERIAL_LIGHT
};

struct ProjectSettings {
    float master_volume = 1.0f;
    float master_tempo = 120.0f;
    int sample_rate = 44100;
    int bit_depth = 16;
    bool auto_save = true;
    int auto_save_interval = 300;
    int audio_buffer_size = 1024;
    std::string audio_driver = "default";
    int audio_channels = 2;
    bool show_wave_editor = true;
    bool show_sequencer = true;
    bool show_properties = true;
    float ui_scale = 1.0f;
    ThemeType theme = ThemeType::DARK_MODERN;
    std::string default_export_path = "./exports/";
    std::string default_export_format = "wav";
    int export_quality = 16;
};

// Simplified Track representation for future use
struct ProjectTrack {
    std::string name;
    int steps = 16;
    float gain = 1.0f;
    float pan = 0.0f;
    bool muted = false;
    bool solo = false;
    int type = 0;
    float tune = 1.0f;
    float attack = 0.01f;
    float decay = 0.1f;
    float sustain = 0.7f;
    float release = 0.1f;
    float cutoff = 1000.0f;
    float resonance = 0.7f;
    std::string wav_file = "";

    // Full Engine Parameters
    int osc1_type = 0;
    int osc2_type = 1;
    float osc_mix = 0.5f;
    float osc_detune = 0.005f;

    float env_attack = 0.01f;
    float env_decay = 0.1f;
    float env_sustain = 0.7f;
    float env_release = 0.2f;

    int filter_type = 0;
    float filter_env_mod = 0.0f;

    // Track FX
    bool eq_enabled = false;
    float eq_freq = 1000.0f;
    float eq_gain = 0.0f;
    float eq_q = 1.0f;

    bool delay_enabled = false;
    float delay_ms = 250.0f;
    float delay_feedback = 0.4f;
    float delay_mix = 0.3f;
};

struct UpnPreset {
    std::string name;
    std::string category;
    ProjectTrack engine_settings;
};

// Represents a frozen pattern or loop block
struct MidiBlock {
    std::string name;
    std::vector<ProjectTrack> tracks; // Snapshot of the 4 tracks
    int length_steps = 16;
    float tempo = 120.0f;
};

struct ProjectData {
    ProjectMetadata metadata;
    ProjectSettings settings;

    // 4 Parallel Voices/Tracks
    std::vector<ProjectTrack> tracks;
    float track_mix[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    bool track_muted[4] = { false, false, false, false };

    // Arrangement
    std::vector<MidiBlock> blocks;
    std::vector<int> arranger_timeline; // Sequence of block indices

    // Compact Sequence Storage (MIDI-ready)
    std::map<int, MidiSysExPatch> track_patches; // track_id -> patch
    int grid_tempo = 120;
    int grid_resolution = 16;
};

#endif // PROJECT_SETTINGS_HPP
