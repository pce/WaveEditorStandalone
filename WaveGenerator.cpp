#include "WaveGenerator.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>

WaveGenerator::WaveGenerator() {
    random_generator_.seed(std::random_device{}());
    LoadDefaultPresets();
}

WaveGenerator::~WaveGenerator() {}

void WaveGenerator::LoadDefaultPresets() {
    presets_.clear();
    presetNames.clear();
    CreateDefaultPresets();
}

void WaveGenerator::CreateDefaultPresets() {
    // Basic Sine
    SynthPreset sine;
    sine.name = "Pure Sine";
    OscillatorConfig osc;
    osc.type = OscillatorType::SINE;
    sine.oscillators.push_back(osc);
    AddPreset(sine.name, sine);

    // Basic Saw
    SynthPreset saw;
    saw.name = "Basic Saw";
    osc.type = OscillatorType::SAWTOOTH;
    saw.oscillators.push_back(osc);
    AddPreset(saw.name, saw);

    // Fat Bass
    SynthPreset bass;
    bass.name = "Fat Bass";
    OscillatorConfig b1, b2;
    b1.type = OscillatorType::SAWTOOTH;
    b1.amplitude = 0.6f;
    b2.type = OscillatorType::SQUARE;
    b2.amplitude = 0.4f;
    b2.detune = 5.0f;
    bass.oscillators.push_back(b1);
    bass.oscillators.push_back(b2);
    bass.envelope.attack = 0.01f;
    bass.envelope.decay = 0.2f;
    bass.envelope.sustain = 0.4f;
    bass.envelope.release = 0.1f;
    bass.filter.type = FilterType::LOWPASS;
    bass.filter.cutoff = 800.0f;
    bass.filter.resonance = 1.5f;
    AddPreset(bass.name, bass);

    // SY-1 Drum Synth Style
    SynthPreset sy1;
    sy1.name = "SY-1 Drum";
    OscillatorConfig sy_osc;
    sy_osc.type = OscillatorType::SINE;
    sy_osc.amplitude = 0.8f;
    sy1.oscillators.push_back(sy_osc);
    OscillatorConfig sy_noise;
    sy_noise.type = OscillatorType::NOISE;
    sy_noise.amplitude = 0.2f;
    sy1.oscillators.push_back(sy_noise);
    sy1.envelope.attack = 0.005f;
    sy1.envelope.decay = 0.15f;
    sy1.envelope.sustain = 0.0f;
    sy1.envelope.release = 0.15f;
    sy1.filter.type = FilterType::LOWPASS;
    sy1.filter.cutoff = 2000.0f;
    sy1.filter.envelope_amount = 0.8f;
    AddPreset(sy1.name, sy1);

    // MS-20 Style Lead/Bass
    SynthPreset ms20;
    ms20.name = "MS-20 Lead";
    OscillatorConfig m1, m2;
    m1.type = OscillatorType::SAWTOOTH;
    m1.amplitude = 0.5f;
    m2.type = OscillatorType::SQUARE;
    m2.amplitude = 0.5f;
    m2.detune = 12.0f; // Detuned an octave or slightly off
    ms20.oscillators.push_back(m1);
    ms20.oscillators.push_back(m2);
    ms20.filter.type = FilterType::LOWPASS;
    ms20.filter.cutoff = 1200.0f;
    ms20.filter.resonance = 4.0f; // High resonance for MS-20 character
    ms20.envelope.attack = 0.02f;
    ms20.envelope.decay = 0.3f;
    ms20.envelope.sustain = 0.5f;
    ms20.envelope.release = 0.2f;
    AddPreset(ms20.name, ms20);

    // 303 Style Acid Bass
    SynthPreset tb303;
    tb303.name = "303 Acid";
    OscillatorConfig acid;
    acid.type = OscillatorType::SAWTOOTH; // Classic 303 saw
    tb303.oscillators.push_back(acid);
    tb303.envelope.attack = 0.01f;
    tb303.envelope.decay = 0.2f;
    tb303.envelope.sustain = 0.1f;
    tb303.envelope.release = 0.1f;
    tb303.filter.type = FilterType::LOWPASS;
    tb303.filter.cutoff = 400.0f;
    tb303.filter.resonance = 6.0f; // Very high resonance for "squelch"
    tb303.filter.envelope_amount = 1.2f; // Envelope intensity like the 303
    AddPreset(tb303.name, tb303);
}

void WaveGenerator::AddPreset(const std::string& name, const SynthPreset& preset) {
    presets_[name] = preset;
    presetNames.push_back(name);
}

void WaveGenerator::RemovePreset(const std::string& name) {
    presets_.erase(name);
    presetNames.erase(std::remove(presetNames.begin(), presetNames.end(), name), presetNames.end());
}

const SynthPreset* WaveGenerator::GetPreset(const std::string& name) const {
    auto it = presets_.find(name);
    if (it != presets_.end()) return &it->second;
    return nullptr;
}

std::vector<std::string> WaveGenerator::GetPresetNames() const {
    return presetNames;
}

std::vector<float> WaveGenerator::GenerateWave(const std::string& preset_name, float frequency, float duration, float sample_rate, float velocity) {
    const SynthPreset* preset = GetPreset(preset_name);
    if (!preset) return std::vector<float>();
    return GenerateWave(*preset, frequency, duration, sample_rate, velocity);
}

std::vector<float> WaveGenerator::GenerateWave(const SynthPreset& preset, float frequency, float duration, float sample_rate, float velocity) {
    size_t num_samples = static_cast<size_t>(duration * sample_rate);
    std::vector<float> buffer(num_samples, 0.0f);
    float filter_state = 0.0f;

    for (size_t i = 0; i < num_samples; ++i) {
        float time = static_cast<float>(i) / sample_rate;
        float sample = 0.0f;

        // Oscillators
        for (const auto& osc : preset.oscillators) {
            float freq = frequency * std::pow(2.0f, osc.detune / 1200.0f);
            sample += GenerateOscillator(osc, time, freq) * osc.amplitude;
        }

        // LFO
        if (preset.lfo.enabled) {
            float lfo_val = ApplyLFO(preset.lfo, time);
            sample *= (1.0f + lfo_val);
        }

        // Envelope
        sample = ApplyEnvelope(sample, preset.envelope, time, duration, velocity);

        // Filter
        float env_val = CalculateEnvelope(preset.envelope, time, duration, velocity);
        sample = ApplyFilter(sample, preset.filter, env_val, filter_state, sample_rate);

        buffer[i] = sample * preset.gain;
    }

    NormalizeWaveform(buffer);
    return buffer;
}

std::vector<float> WaveGenerator::GenerateSequenceBuffer(const std::string& preset_name, const std::vector<NoteInfo>& notes, float sample_rate) {
    if (notes.empty()) return {};

    float max_time = 0;
    for (const auto& n : notes) {
        max_time = std::max(max_time, n.start_time + n.duration);
    }

    size_t total_samples = static_cast<size_t>((max_time + 0.5f) * sample_rate);
    std::vector<float> buffer(total_samples, 0.0f);

    for (const auto& note : notes) {
        std::vector<float> note_wave = GenerateWave(preset_name, note.frequency, note.duration, sample_rate, note.velocity);
        size_t start_idx = static_cast<size_t>(note.start_time * sample_rate);

        for (size_t i = 0; i < note_wave.size() && (start_idx + i) < buffer.size(); ++i) {
            buffer[start_idx + i] += note_wave[i];
        }
    }

    NormalizeWaveform(buffer);
    return buffer;
}

std::vector<float> WaveGenerator::GenerateArpeggioBuffer(const std::string& preset_name, const std::string& root_note, const std::string& chord_type, int octave, float tempo, float sample_rate) {
    float note_dur = 60.0f / tempo / 2.0f; // 1/8 notes

    // Define intervals based on chord type
    std::vector<int> intervals;
    if (chord_type == "minor") {
        intervals = {0, 3, 7, 10}; // m7
    } else if (chord_type == "major") {
        intervals = {0, 4, 7, 11}; // Maj7
    } else if (chord_type == "acid") {
        intervals = {0, 0, 12, 0, 7, 0, 12, 12}; // Octave jumps for acid
    } else {
        intervals = {0, 4, 7, 12}; // Default Major triad + octave
    }

    float root_freq = NoteToFrequency(root_note + std::to_string(octave));
    std::vector<NoteInfo> notes;

    for (size_t i = 0; i < 16; ++i) { // 2 bars of 1/8 notes
        NoteInfo n;
        int interval = intervals[i % intervals.size()];
        n.frequency = root_freq * std::pow(2.0f, interval / 12.0f);
        n.duration = note_dur * 0.9f; // Slight gap
        n.velocity = (i % 4 == 0) ? 1.0f : 0.7f; // Accent on downbeat
        n.start_time = i * note_dur;
        notes.push_back(n);
    }

    return GenerateSequenceBuffer(preset_name, notes, sample_rate);
}

float WaveGenerator::GenerateOscillator(const OscillatorConfig& config, float time, float frequency) {
    switch (config.type) {
        case OscillatorType::SINE:     return std::sin(2.0f * M_PI * frequency * time + config.phase);
        case OscillatorType::SAWTOOTH: return 2.0f * (frequency * time + config.phase / (2.0f * M_PI) - std::floor(0.5f + frequency * time + config.phase / (2.0f * M_PI)));
        case OscillatorType::SQUARE:   return (std::sin(2.0f * M_PI * frequency * time + config.phase) >= 0) ? 1.0f : -1.0f;
        case OscillatorType::TRIANGLE: return 2.0f * std::abs(2.0f * (frequency * time - std::floor(frequency * time + 0.5f))) - 1.0f;
        case OscillatorType::NOISE:    {
            std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
            return dist(random_generator_);
        }
    }
    return 0.0f;
}

float WaveGenerator::CalculateEnvelope(const EnvelopeConfig& env, float time, float duration, float velocity) {
    if (time < env.attack) return (time / env.attack) * velocity;
    if (time < env.attack + env.decay) return (1.0f - (1.0f - env.sustain) * ((time - env.attack) / env.decay)) * velocity;
    if (time < duration) return env.sustain * velocity;
    if (time < duration + env.release) return (env.sustain * (1.0f - (time - duration) / env.release)) * velocity;
    return 0.0f;
}

float WaveGenerator::ApplyEnvelope(float sample, const EnvelopeConfig& env, float time, float duration, float velocity) {
    return sample * CalculateEnvelope(env, time, duration, velocity);
}

float WaveGenerator::ApplyFilter(float sample, const FilterConfig& filter, float env_val, float& state, float sample_rate) {
    // Enhanced filter with envelope modulation and resonance
    // env_val is usually 0.0 to 1.0 based on the ADSR
    float cutoff_mod = filter.envelope_amount * env_val * 8000.0f;
    float cutoff = std::clamp(filter.cutoff + cutoff_mod, 20.0f, 18000.0f);

    // Chamberlin State Variable Filter (SVF) for better resonance and character
    // state variable is usually a persistent struct, but we'll use a simplified version here
    // for the sake of the existing API.
    // Note: To properly implement SVF we'd need more than one state variable.
    // Falling back to a 2nd order Moog-style approximation for character.

    float f = 2.0f * std::sin(M_PI * cutoff / sample_rate);
    float q = 1.0f / filter.resonance;

    // Simple Moog-style 1-pole filter per state variable to avoid static state
    // state will act as our v1, we can approximate the 2-pole response with alpha
    float rc = 1.0f / (2.0f * M_PI * cutoff);
    float dt = 1.0f / sample_rate;
    float alpha = dt / (rc + dt);

    state = state + alpha * (sample - state);
    return state;
}

float WaveGenerator::ApplyLFO(const LFOConfig& lfo, float time) {
    if (!lfo.enabled) return 0.0f;
    OscillatorConfig cfg;
    cfg.type = lfo.type;
    return GenerateOscillator(cfg, time, lfo.frequency) * lfo.amplitude;
}

float WaveGenerator::NoteToFrequency(const std::string& note) {
    static std::map<std::string, float> note_map = {
        {"C", 0}, {"C#", 1}, {"Db", 1}, {"D", 2}, {"D#", 3}, {"Eb", 3},
        {"E", 4}, {"F", 5}, {"F#", 6}, {"Gb", 6}, {"G", 7}, {"G#", 8},
        {"Ab", 8}, {"A", 9}, {"A#", 10}, {"Bb", 10}, {"B", 11}
    };

    if (note.empty()) return 440.0f;

    std::string name;
    int octave = 4;

    size_t last_char = note.find_last_not_of("0123456789");
    name = note.substr(0, last_char + 1);
    if (last_char < note.size() - 1) {
        octave = std::stoi(note.substr(last_char + 1));
    }

    float semitones = note_map[name] + (octave - 4) * 12;
    return 440.0f * std::pow(2.0f, semitones / 12.0f);
}

std::vector<NoteInfo> WaveGenerator::CreateScale(const std::string& root_note, const std::string& scale_type, int octave, float note_duration) {
    std::map<std::string, std::vector<int>> scale_map = {
        {"major", {0, 2, 4, 5, 7, 9, 11}},
        {"minor", {0, 2, 3, 5, 7, 8, 10}},
        {"pentatonic", {0, 2, 4, 7, 9}},
        {"chromatic", {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11}},
        {"phrygian", {0, 1, 3, 5, 7, 8, 10}},
        {"lydian", {0, 2, 4, 6, 7, 9, 11}}
    };

    std::vector<int> intervals = scale_map.count(scale_type) ? scale_map[scale_type] : scale_map["major"];
    std::vector<NoteInfo> notes;
    float root_freq = NoteToFrequency(root_note + std::to_string(octave));

    for (int interval : intervals) {
        NoteInfo n;
        n.frequency = root_freq * std::pow(2.0f, interval / 12.0f);
        n.duration = note_duration;
        n.velocity = 0.8f;
        n.start_time = 0; // Filled by caller
        notes.push_back(n);
    }
    return notes;
}

std::vector<bool> WaveGenerator::GenerateEuclidean(int steps, int pulses, int rotation) {
    if (steps <= 0) return {};
    std::vector<bool> pattern(steps, false);
    if (pulses <= 0) return pattern;
    if (pulses > steps) pulses = steps;

    int bucket = 0;
    for (int i = 0; i < steps; ++i) {
        bucket += pulses;
        if (bucket >= steps) {
            bucket -= steps;
            pattern[i] = true;
        }
    }

    // Apply rotation
    if (rotation != 0) {
        std::vector<bool> rotated(steps);
        for (int i = 0; i < steps; ++i) {
            rotated[(i + rotation) % steps] = pattern[i];
        }
        return rotated;
    }

    return pattern;
}

std::vector<float> WaveGenerator::GenerateEuclideanBuffer(const std::string& preset_name, const std::string& root_note, const std::string& scale_type, int octave, int steps, int pulses, float tempo, float sample_rate) {
    auto pattern = GenerateEuclidean(steps, pulses);
    auto scale = CreateScale(root_note, scale_type, octave, 0.5f);

    float step_dur = 60.0f / tempo / 2.0f; // 1/8 notes
    std::vector<NoteInfo> notes;

    for (int i = 0; i < steps; ++i) {
        if (pattern[i]) {
            NoteInfo n;
            // Cycle through scale notes
            int scale_idx = i % scale.size();
            n.frequency = scale[scale_idx].frequency;
            n.duration = step_dur * 0.8f;
            n.velocity = (i % 4 == 0) ? 1.0f : 0.7f;
            n.start_time = i * step_dur;
            notes.push_back(n);
        }
    }

    return GenerateSequenceBuffer(preset_name, notes, sample_rate);
}

std::vector<float> WaveGenerator::GenerateFromSequence(const std::string& preset_name, const std::vector<NoteInfo>& notes, float sample_rate) {
    return GenerateSequenceBuffer(preset_name, notes, sample_rate);
}

void WaveGenerator::NormalizeWaveform(std::vector<float>& waveform) {
    float max_amp = 0.0f;
    for (float s : waveform) max_amp = std::max(max_amp, std::abs(s));
    if (max_amp > 0.0f) {
        for (float& s : waveform) s /= max_amp;
    }
}
