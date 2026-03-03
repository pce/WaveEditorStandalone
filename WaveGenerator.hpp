#pragma once

#include <vector>
#include <string>
#include <map>
#include <memory>
#include <cmath>
#include <random>
#include "UpnEngine.hpp"

// Engine types for synthesis
enum class EngineType {
    SAMPLE,
    BASS_SYNTH,
    DRUM_SYNTH,
    WAVETABLE,
    DRONE
};

// Oscillator types
enum class OscillatorType {
    SINE,
    SAWTOOTH,
    SQUARE,
    TRIANGLE,
    NOISE
};

// Filter types
enum class FilterType {
    LOWPASS,
    HIGHPASS,
    BANDPASS,
    NOTCH
};

// Envelope configuration
struct EnvelopeConfig {
    float attack = 0.01f;      // Attack time in seconds
    float decay = 0.1f;        // Decay time in seconds
    float sustain = 0.7f;      // Sustain level (0.0 - 1.0)
    float release = 0.2f;      // Release time in seconds
};

// Oscillator configuration
struct OscillatorConfig {
    OscillatorType type = OscillatorType::SINE;
    float frequency = 440.0f;  // Base frequency in Hz
    float amplitude = 1.0f;    // Amplitude multiplier
    float phase = 0.0f;        // Phase offset
    float detune = 0.0f;       // Detune in cents
};

// Filter configuration
struct FilterConfig {
    FilterType type = FilterType::LOWPASS;
    float cutoff = 1000.0f;    // Cutoff frequency in Hz
    float resonance = 1.0f;    // Resonance/Q factor
    float envelope_amount = 0.0f; // How much envelope affects cutoff
};

// LFO (Low Frequency Oscillator) configuration
struct LFOConfig {
    OscillatorType type = OscillatorType::SINE;
    float frequency = 1.0f;    // LFO frequency in Hz
    float amplitude = 0.0f;    // LFO amplitude
    bool enabled = false;
};

// Synth preset configuration
struct SynthPreset {
    std::string name;
    std::vector<OscillatorConfig> oscillators;
    EnvelopeConfig envelope;
    FilterConfig filter;
    LFOConfig lfo;
    float gain = 1.0f;
    float pan = 0.0f;
    float reverb = 0.0f;
    float delay = 0.0f;
    float pitch_bend = 0.0f;   // Pitch bend amount in semitones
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
    std::vector<std::string> GetPresetNames() const;

    // Wave generation (Returns raw buffer instead of filling Track)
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

    // Sequence generation (Returns raw buffer instead of filling Track)
    std::vector<float> GenerateSequenceBuffer(const std::string& preset_name,
                                            const std::vector<NoteInfo>& notes,
                                            float sample_rate = 44100.0f);

    // Utility functions
    static float NoteToFrequency(const std::string& note); // e.g., "C4" -> 261.63 Hz
    static std::vector<NoteInfo> CreateScale(const std::string& root_note,
                                           const std::string& scale_type,
                                           int octave,
                                           float note_duration = 0.5f);

    // Euclidean pattern generation
    static std::vector<bool> GenerateEuclidean(int steps, int pulses, int rotation = 0);

    // Quick sequence generators (Returns raw buffer)
    std::vector<float> GenerateArpeggioBuffer(const std::string& preset_name,
                                            const std::string& root_note, const std::string& chord_type,
                                            int octave, float tempo = 120.0f, float sample_rate = 44100.0f);

    std::vector<float> GenerateEuclideanBuffer(const std::string& preset_name,
                                             const std::string& root_note, const std::string& scale_type,
                                             int octave, int steps, int pulses, float tempo = 120.0f, float sample_rate = 44100.0f);

    std::vector<float> GenerateFromSequence(const std::string& preset_name,
                                          const std::vector<NoteInfo>& notes,
                                          float sample_rate = 44100.0f);

private:
    std::map<std::string, SynthPreset> presets_;
    std::vector<std::string> presetNames;
    std::mt19937 random_generator_;

    // Internal synthesis functions
    float GenerateOscillator(const OscillatorConfig& config, float time, float phase_offset = 0.0f);
    float ApplyEnvelope(float sample, const EnvelopeConfig& envelope, float time, float duration, float velocity);
    float ApplyFilter(float sample, const FilterConfig& filter, float envelope_value, float& filter_state, float sample_rate);
    float ApplyLFO(const LFOConfig& lfo, float time);

    // Waveform generation functions
    float GenerateSine(float frequency, float time, float phase = 0.0f);
    float GenerateSawtooth(float frequency, float time, float phase = 0.0f);
    float GenerateSquare(float frequency, float time, float phase = 0.0f);
    float GenerateTriangle(float frequency, float time, float phase = 0.0f);
    float GenerateNoise();

    // Envelope calculation
    float CalculateEnvelope(const EnvelopeConfig& envelope, float time, float duration, float velocity);

    // Filter implementations
    float LowpassFilter(float sample, float cutoff, float resonance, float sample_rate, float& state);
    float HighpassFilter(float sample, float cutoff, float resonance, float sample_rate, float& state);
    float BandpassFilter(float sample, float cutoff, float resonance, float sample_rate, float& state);

    // Helper functions
    void CreateDefaultPresets();
    void NormalizeWaveform(std::vector<float>& waveform);
    void ApplyEffects(std::vector<float>& waveform, const SynthPreset& preset, float sample_rate);
};
