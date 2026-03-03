#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <cmath>
#include <random>
#include "UpnEngine.hpp"

/**
 * SynthPreset: High-level configuration for a sound.
 * Now wraps UpnEngine types to ensure single source of truth for synthesis logic.
 */
struct SynthPreset {
    std::string name;
    Upn::OscType osc1_type = Upn::OscType::SAWTOOTH;
    Upn::OscType osc2_type = Upn::OscType::SQUARE;
    float osc_mix = 0.5f;
    float detune = 0.005f;

    Upn::ADSR envelope;
    Upn::Filter filter;
    int octave_offset = 0;

    float gain = 1.0f;
};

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
