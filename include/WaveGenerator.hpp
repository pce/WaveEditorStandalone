#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <cmath>
#include <random>
#include <nlohmann/json.hpp>
#include "UpnEngine.hpp"

using json = nlohmann::json;

/**
 * SynthPreset: High-level configuration for a sound.
 * Now wraps UpnEngine types to ensure single source of truth for synthesis logic.
 */
enum class EngineType {
    BASS_LEAD,
    DRUM_PERC,
    DRONE_TEXTURE,
    CHORD_STAB
};

NLOHMANN_JSON_SERIALIZE_ENUM(EngineType, {
    {EngineType::BASS_LEAD, "BASS_LEAD"},
    {EngineType::DRUM_PERC, "DRUM_PERC"},
    {EngineType::DRONE_TEXTURE, "DRONE_TEXTURE"},
    {EngineType::CHORD_STAB, "CHORD_STAB"},
})

struct SynthPreset {
    std::string name;
    EngineType engine_type = EngineType::BASS_LEAD;
    Upn::OscType osc1_type = Upn::OscType::SAWTOOTH;
    Upn::OscType osc2_type = Upn::OscType::SQUARE;
    float osc_mix = 0.5f;
    float detune = 0.005f;

    Upn::ADSR envelope;
    Upn::Filter filter;
    int octave_offset = 0;

    // Enhanced Drum/Noise parameters
    float noise_color = 0.5f;   // 0: Brown, 0.5: Pink, 1: White
    float noise_scale = 0.0f;   // Korg 770 Scale Noise (Pitch tracking)
    float tone_mix = 0.0f;      // Mix between Noise and Tonal OSCs
    float tone_ratio = 1.48f;   // Metallic ratio (e.g. for Cowbell/Cymbal)

    // Delay FX
    bool delay_enabled = false;
    float delay_ms = 250.0f;
    float delay_feedback = 0.4f;
    float delay_mix = 0.3f;

    // EQ FX
    bool eq_enabled = false;
    float eq_freq = 1000.0f;
    float eq_gain_db = 0.0f;
    float eq_q = 1.0f;

    float gain = 1.0f;

    // JSON Serialization helpers
    void to_json(json& j) const {
        j = json{
            {"name", name},
            {"engine_type", engine_type},
            {"osc1_type", (int)osc1_type},
            {"osc2_type", (int)osc2_type},
            {"osc_mix", osc_mix},
            {"detune", detune},
            {"octave_offset", octave_offset},
            {"gain", gain},
            {"noise_color", noise_color},
            {"noise_scale", noise_scale},
            {"tone_mix", tone_mix},
            {"tone_ratio", tone_ratio},
            {"envelope", {
                {"attack", envelope.attack},
                {"decay", envelope.decay},
                {"sustain", envelope.sustain},
                {"release", envelope.release}
            }},
            {"filter", {
                {"type", (int)filter.type},
                {"cutoff", filter.cutoff},
                {"resonance", filter.resonance},
                {"env_mod", filter.env_mod}
            }},
            {"delay", {
                {"enabled", delay_enabled},
                {"ms", delay_ms},
                {"feedback", delay_feedback},
                {"mix", delay_mix}
            }},
            {"eq", {
                {"enabled", eq_enabled},
                {"freq", eq_freq},
                {"gain_db", eq_gain_db},
                {"q", eq_q}
            }}
        };
    }

    void from_json(const json& j) {
        name = j.at("name").get<std::string>();
        engine_type = j.at("engine_type").get<EngineType>();
        osc1_type = (Upn::OscType)j.at("osc1_type").get<int>();
        osc2_type = (Upn::OscType)j.at("osc2_type").get<int>();
        osc_mix = j.at("osc_mix").get<float>();
        detune = j.at("detune").get<float>();
        octave_offset = j.at("octave_offset").get<int>();
        gain = j.at("gain").get<float>();

        if (j.contains("noise_color")) noise_color = j.at("noise_color").get<float>();
        if (j.contains("noise_scale")) noise_scale = j.at("noise_scale").get<float>();
        if (j.contains("tone_mix")) tone_mix = j.at("tone_mix").get<float>();
        if (j.contains("tone_ratio")) tone_ratio = j.at("tone_ratio").get<float>();

        auto env = j.at("envelope");
        envelope.attack = env.at("attack").get<float>();
        envelope.decay = env.at("decay").get<float>();
        envelope.sustain = env.at("sustain").get<float>();
        envelope.release = env.at("release").get<float>();

        auto flt = j.at("filter");
        filter.type = (Upn::FilterType)flt.at("type").get<int>();
        filter.cutoff = flt.at("cutoff").get<float>();
        filter.resonance = flt.at("resonance").get<float>();
        filter.env_mod = flt.at("env_mod").get<float>();

        auto dly = j.at("delay");
        delay_enabled = dly.at("enabled").get<bool>();
        delay_ms = dly.at("ms").get<float>();
        delay_feedback = dly.at("feedback").get<float>();
        delay_mix = dly.at("mix").get<float>();

        auto eq_j = j.at("eq");
        eq_enabled = eq_j.at("enabled").get<bool>();
        eq_freq = eq_j.at("freq").get<float>();
        eq_gain_db = eq_j.at("gain_db").get<float>();
        eq_q = eq_j.at("q").get<float>();
    }
};

// Global json conversion for SynthPreset
inline void to_json(json& j, const SynthPreset& p) { p.to_json(j); }
inline void from_json(const json& j, SynthPreset& p) { p.from_json(j); }

// Note information for sequence generation
struct NoteInfo {
    float frequency;           // Note frequency in Hz
    float duration;            // Note duration in seconds
    float velocity;            // Note velocity (0.0 - 1.0)
    float start_time;          // Start time in seconds
};

class WaveGenerator {
public:
    WaveGenerator();
    ~WaveGenerator();

    // Preset management
    void LoadDefaultPresets();
    void AddPreset(const std::string& name, const SynthPreset& preset);
    void RemovePreset(const std::string& name);
    const SynthPreset* GetPreset(const std::string& name) const;
    SynthPreset* GetPresetMutable(const std::string& name);
    std::vector<std::string> GetPresetNames() const;

    // File persistence
    bool SavePresetToFile(const std::string& name, const std::string& directory = "presets");
    bool LoadPresetFromFile(const std::string& filename, const std::string& directory = "presets");
    void LoadAllPresets(const std::string& directory = "presets");

    // Wave generation
    std::vector<float> GenerateWave(const std::string& preset_name,
                                   float frequency,
                                   float duration,
                                   float sample_rate = 44100.0f,
                                   float velocity = 1.0f);

    std::vector<float> GenerateWave(const SynthPreset& preset,
                                   float frequency,
                                   float duration,
                                   float sample_rate = 44100.0f,
                                   float velocity = 1.0f);

    // Sequence generation
    std::vector<float> GenerateSequenceBuffer(const std::string& preset_name,
                                            const std::vector<NoteInfo>& notes,
                                            float sample_rate = 44100.0f);

    std::vector<float> GenerateFromSequence(const std::string& preset_name,
                                          const std::vector<NoteInfo>& notes,
                                          float sample_rate = 44100.0f);

    // Utility functions
    static float NoteToFrequency(const std::string& note);
    static std::vector<NoteInfo> CreateScale(const std::string& root_note,
                                           const std::string& scale_type,
                                           int octave,
                                           float note_duration = 0.5f);

    // Euclidean pattern generation
    static std::vector<bool> GenerateEuclidean(int steps, int pulses, int rotation = 0);

    // Quick sequence generators
    std::vector<float> GenerateArpeggioBuffer(const std::string& preset_name,
                                            const std::string& root_note, const std::string& chord_type,
                                            int octave, float tempo = 120.0f, float sample_rate = 44100.0f);

    std::vector<float> GenerateEuclideanBuffer(const std::string& preset_name,
                                             const std::string& root_note, const std::string& scale_type,
                                             int octave, int steps, int pulses, float tempo = 120.0f, float sample_rate = 44100.0f);

private:
    std::map<std::string, SynthPreset> presets_;
    std::vector<std::string> presetNames;
    std::mt19937 random_generator_;

    // Helper functions
    void CreateDefaultPresets();
    void NormalizeWaveform(std::vector<float>& waveform);
};
