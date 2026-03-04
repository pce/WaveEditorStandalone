#include "WaveGenerator.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <fstream>
#include <filesystem>

WaveGenerator::WaveGenerator() {
    random_generator_.seed(std::random_device{}());
    LoadDefaultPresets();
    LoadAllPresets("presets");
}

WaveGenerator::~WaveGenerator() {}

void WaveGenerator::LoadDefaultPresets() {
    presets_.clear();
    presetNames.clear();
    CreateDefaultPresets();
}

void WaveGenerator::CreateDefaultPresets() {
    // Pure Sine
    SynthPreset sine;
    sine.name = "Pure Sine";
    sine.engine_type = EngineType::BASS_LEAD;
    sine.osc1_type = Upn::OscType::SINE;
    sine.osc_mix = 0.0f;
    sine.envelope.attack = 0.01f;
    sine.envelope.decay = 0.5f;
    sine.envelope.sustain = 0.5f;
    sine.envelope.release = 0.2f;
    AddPreset(sine.name, sine);

    // Fat Bass
    SynthPreset bass;
    bass.name = "Fat Bass";
    bass.engine_type = EngineType::BASS_LEAD;
    bass.osc1_type = Upn::OscType::SAWTOOTH;
    bass.osc2_type = Upn::OscType::SQUARE;
    bass.osc_mix = 0.4f;
    bass.detune = 0.005f;
    bass.filter.cutoff = 800.0f;
    bass.filter.resonance = 2.0f;
    bass.octave_offset = -1; // Finer bass tuning
    bass.envelope.attack = 0.01f;
    bass.envelope.decay = 0.2f;
    bass.envelope.sustain = 0.4f;
    AddPreset(bass.name, bass);

    // 303 Acid
    SynthPreset tb303;
    tb303.name = "303 Acid";
    tb303.engine_type = EngineType::BASS_LEAD;
    tb303.osc1_type = Upn::OscType::SAWTOOTH;
    tb303.osc_mix = 0.0f;
    tb303.filter.cutoff = 400.0f;
    tb303.filter.resonance = 6.0f;
    tb303.filter.env_mod = 1.2f;
    tb303.octave_offset = -1; // Classic 303 range
    tb303.envelope.attack = 0.005f;
    tb303.envelope.decay = 0.2f;
    tb303.envelope.sustain = 0.1f;
    AddPreset(tb303.name, tb303);

    // SY-1 Drum (Higher octave, metallic ping)
    SynthPreset sy1;
    sy1.name = "SY-1 Drum";
    sy1.engine_type = EngineType::DRUM_PERC;
    sy1.osc1_type = Upn::OscType::SINE;
    sy1.osc_mix = 0.2f; // Slight noise mix
    sy1.filter.cutoff = 1550.0f;
    sy1.filter.resonance = 4.0f;
    sy1.filter.env_mod = 1.5f;
    sy1.envelope.decay = 0.12f;
    sy1.octave_offset = 1;
    sy1.noise_color = 0.5f; // Pink
    sy1.noise_scale = 0.4f; // Pitch tracking noise
    sy1.gain = 1.2f;
    AddPreset(sy1.name, sy1);

    // Noise Snare (Tone + Noise)
    SynthPreset snare;
    snare.name = "Noise Snare";
    snare.engine_type = EngineType::DRUM_PERC;
    snare.envelope.decay = 0.15f;
    snare.filter.cutoff = 1200.0f;
    snare.filter.resonance = 1.5f;
    snare.osc_mix = 0.7f; // High noise mix
    snare.noise_color = 0.7f; // Pink-White
    snare.tone_mix = 0.4f; // Add tonal body
    snare.tone_ratio = 1.6f;
    snare.gain = 1.3f;
    AddPreset(snare.name, snare);

    // Metallic Cowbell
    SynthPreset cowbell;
    cowbell.name = "Cowbell";
    cowbell.engine_type = EngineType::DRUM_PERC;
    cowbell.envelope.decay = 0.3f;
    cowbell.filter.cutoff = 2500.0f;
    cowbell.filter.resonance = 3.0f;
    cowbell.osc_mix = 0.2f; // Low noise
    cowbell.tone_mix = 0.9f; // Mostly tone
    cowbell.tone_ratio = 1.481f; // Classic metallic ratio
    cowbell.octave_offset = 1;
    cowbell.gain = 1.1f;
    AddPreset(cowbell.name, cowbell);

    // Hi-Hat / Cymbal
    SynthPreset hat;
    hat.name = "Hi-Hat";
    hat.engine_type = EngineType::DRUM_PERC;
    hat.envelope.decay = 0.05f;
    hat.filter.cutoff = 8000.0f;
    hat.filter.resonance = 1.2f;
    hat.osc_mix = 0.9f; // Pure noise
    hat.noise_color = 1.0f; // White noise
    hat.noise_scale = 0.8f; // High frequency tracking
    hat.gain = 1.0f;
    AddPreset(hat.name, hat);

    // 808 Kick (Low octave, deep sub)
    SynthPreset kick;
    kick.name = "808 Kick";
    kick.engine_type = EngineType::DRUM_PERC;
    kick.osc1_type = Upn::OscType::SINE;
    kick.octave_offset = -2;
    kick.envelope.decay = 0.8f;
    kick.envelope.sustain = 0.0f;
    kick.filter.cutoff = 60.0f;
    kick.filter.resonance = 8.0f; // High resonance for the "ping"
    kick.filter.env_mod = 1.0f;
    kick.gain = 1.5f;
    AddPreset(kick.name, kick);

    // Drone Synth (Thick texture)
    SynthPreset drone;
    drone.name = "Deep Drone";
    drone.engine_type = EngineType::DRONE_TEXTURE;
    drone.osc1_type = Upn::OscType::SAWTOOTH;
    drone.osc2_type = Upn::OscType::SINE;
    drone.osc_mix = 0.6f;
    drone.detune = 0.012f;
    drone.filter.cutoff = 300.0f;
    drone.filter.resonance = 1.5f;
    drone.filter.env_mod = 0.2f;
    drone.envelope.attack = 2.0f;
    drone.envelope.decay = 2.0f;
    drone.envelope.sustain = 1.0f;
    drone.envelope.release = 2.0f;
    AddPreset(drone.name, drone);

    // Chord Stab (Pluck Chord)
    SynthPreset stab;
    stab.name = "Chord Stab";
    stab.engine_type = EngineType::CHORD_STAB;
    stab.osc1_type = Upn::OscType::SAWTOOTH;
    stab.osc2_type = Upn::OscType::SQUARE;
    stab.osc_mix = 0.5f;
    stab.detune = 0.008f;
    stab.filter.cutoff = 1550.0f;
    stab.filter.resonance = 2.5f;
    stab.filter.env_mod = 0.73f;
    stab.envelope.attack = 0.002f;
    stab.envelope.decay = 0.15f;
    stab.envelope.sustain = 0.0f;
    stab.envelope.release = 0.1f;
    AddPreset(stab.name, stab);
}

void WaveGenerator::AddPreset(const std::string& name, const SynthPreset& preset) {
    if (presets_.find(name) == presets_.end()) {
        presetNames.push_back(name);
    }
    presets_[name] = preset;
}

void WaveGenerator::RemovePreset(const std::string& name) {
    presets_.erase(name);
    presetNames.erase(std::remove(presetNames.begin(), presetNames.end(), name), presetNames.end());
}

bool WaveGenerator::SavePresetToFile(const std::string& name, const std::string& directory) {
    auto it = presets_.find(name);
    if (it == presets_.end()) return false;

    try {
        if (!std::filesystem::exists(directory)) {
            std::filesystem::create_directories(directory);
        }

        std::string filename = name;
        std::replace(filename.begin(), filename.end(), ' ', '_');
        std::string path = directory + "/" + filename + ".upnpreset";

        json j = it->second;
        std::ofstream file(path);
        if (file.is_open()) {
            file << j.dump(4);
            return true;
        }
    } catch (const std::exception& e) {
        std::cerr << "Error saving preset: " << e.what() << std::endl;
    }
    return false;
}

bool WaveGenerator::LoadPresetFromFile(const std::string& path, const std::string& directory) {
    try {
        std::ifstream file(path);
        if (!file.is_open()) return false;

        json j;
        file >> j;
        SynthPreset preset;
        preset.from_json(j);
        AddPreset(preset.name, preset);
        return true;
    } catch (const std::exception& e) {
        std::cerr << "Error loading preset " << path << ": " << e.what() << std::endl;
    }
    return false;
}

void WaveGenerator::LoadAllPresets(const std::string& directory) {
    try {
        if (!std::filesystem::exists(directory)) return;

        for (const auto& entry : std::filesystem::directory_iterator(directory)) {
            if (entry.path().extension() == ".upnpreset") {
                LoadPresetFromFile(entry.path().string(), directory);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Error scanning presets directory: " << e.what() << std::endl;
    }
}

const SynthPreset* WaveGenerator::GetPreset(const std::string& name) const {
    auto it = presets_.find(name);
    if (it != presets_.end()) return &it->second;
    return nullptr;
}

SynthPreset* WaveGenerator::GetPresetMutable(const std::string& name) {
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

    // Handle Chords/Stabs for specific presets
    if (preset.engine_type == EngineType::CHORD_STAB) {
        std::vector<int> chord_intervals = {0, 3, 7, 10}; // Minor 7th default
        size_t total_samples = static_cast<size_t>(duration * sample_rate);
        std::vector<float> buffer(total_samples, 0.0f);

        for (int interval : chord_intervals) {
            float chord_freq = frequency * std::pow(2.0f, interval / 12.0f);
            auto voice = std::make_unique<Upn::BassSynth>();
            voice->osc1_type = preset.osc1_type;
            voice->osc2_type = preset.osc2_type;
            voice->mix = preset.osc_mix;
            voice->detune = preset.detune;
            voice->envelope = preset.envelope;
            voice->filter = preset.filter;

            voice->NoteOn(chord_freq, velocity / chord_intervals.size());
            for (size_t i = 0; i < total_samples; ++i) {
                buffer[i] += voice->NextSample(sample_rate) * preset.gain;
            }
        }
        NormalizeWaveform(buffer);
        return buffer;
    }

    std::unique_ptr<Upn::Voice> voice;

    // Apply preset-specific octave offset
    float tuned_freq = frequency * std::pow(2.0f, (float)preset.octave_offset);

    // Route to appropriate UpnEngine Voice based on preset characteristics
    if (preset.engine_type == EngineType::DRONE_TEXTURE) {
        auto drone = std::make_unique<Upn::DroneSynth>();
        voice = std::move(drone);
    } else if (preset.engine_type == EngineType::DRUM_PERC) {
        auto drum = std::make_unique<Upn::DrumSynth>();
        drum->decay = preset.envelope.decay;
        drum->sweep = preset.filter.env_mod;
        drum->noiseMix = preset.osc_mix;
        drum->noiseColor = preset.noise_color;
        drum->noiseScale = preset.noise_scale;
        drum->toneMix = preset.tone_mix;
        drum->toneRatio = preset.tone_ratio;
        drum->filter = preset.filter;
        voice = std::move(drum);
        frequency = tuned_freq;
    } else {
        auto bass = std::make_unique<Upn::BassSynth>();
        bass->osc1_type = preset.osc1_type;
        bass->osc2_type = preset.osc2_type;
        bass->mix = preset.osc_mix;
        bass->detune = preset.detune;
        bass->envelope = preset.envelope;
        bass->filter = preset.filter;
        voice = std::move(bass);
    }

    if (voice) {
        voice->NoteOn(frequency, velocity);
        for (size_t i = 0; i < num_samples; ++i) {
            buffer[i] = voice->NextSample(sample_rate) * preset.gain;
        }
    }

    // --- Post-Processing Effects ---

    // 1. Parametric EQ
    if (preset.eq_enabled) {
        Upn::EQBand eq;
        eq.frequency = preset.eq_freq;
        eq.gain_db = preset.eq_gain_db;
        eq.Q = preset.eq_q;
        eq.UpdateCoefficients(sample_rate);
        for (float& s : buffer) s = eq.Process(s);
    }

    // 2. BBD Delay
    if (preset.delay_enabled) {
        Upn::Delay delay;
        delay.dry_mix = 1.0f;
        delay.wet_mix = preset.delay_mix;
        delay.feedback = preset.delay_feedback;
        delay.SetTime(preset.delay_ms, sample_rate);
        for (float& s : buffer) s = delay.Process(s);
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

    size_t total_samples = static_cast<size_t>((max_time + 0.1f) * sample_rate);
    std::vector<float> buffer(total_samples, 0.0f);

    for (const auto& note : notes) {
        std::vector<float> note_wave = GenerateWave(preset_name, note.frequency, note.duration, sample_rate, note.velocity);
        size_t start_idx = static_cast<size_t>(note.start_time * sample_rate);

        for (size_t i = 0; i < note_wave.size() && (start_idx + i) < buffer.size(); ++i) {
            buffer[start_idx + i] += note_wave[i];
        }
    }

    // Apply Track-level FX if preset is part of a track (Placeholder for professional mixer integration)
    const SynthPreset* preset = GetPreset(preset_name);
    if (preset) {
        // Apply Track EQ
        if (preset->eq_enabled) {
            Upn::EQBand eq;
            eq.frequency = preset->eq_freq;
            eq.gain_db = preset->eq_gain_db;
            eq.Q = preset->eq_q;
            eq.UpdateCoefficients(sample_rate);
            for (float& s : buffer) s = eq.Process(s);
        }

        // Apply Track Delay
        if (preset->delay_enabled) {
            Upn::Delay delay;
            delay.dry_mix = 1.0f;
            delay.wet_mix = preset->delay_mix;
            delay.feedback = preset->delay_feedback;
            delay.SetTime(preset->delay_ms, sample_rate);
            for (float& s : buffer) s = delay.Process(s);
        }
    }

    NormalizeWaveform(buffer);
    return buffer;
}

std::vector<float> WaveGenerator::GenerateFromSequence(const std::string& preset_name, const std::vector<NoteInfo>& notes, float sample_rate) {
    return GenerateSequenceBuffer(preset_name, notes, sample_rate);
}

std::vector<float> WaveGenerator::GenerateArpeggioBuffer(const std::string& preset_name, const std::string& root_note, const std::string& chord_type, int octave, float tempo, float sample_rate) {
    float note_dur = 60.0f / tempo / 2.0f; // 1/8 notes

    std::string clean_type = chord_type;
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
    else if (clean_type == "acid") intervals = {0, 0, 12, 0, 7, 0, 12, 12};
    else intervals = {0, 4, 7, 12};

    if (mode == "down") std::reverse(intervals.begin(), intervals.end());
    else if (mode == "updown") {
        auto rev = intervals; std::reverse(rev.begin(), rev.end());
        if (rev.size() > 2) intervals.insert(intervals.end(), rev.begin() + 1, rev.end() - 1);
    }

    float root_f = NoteToFrequency(root_note + std::to_string(octave));
    std::vector<NoteInfo> notes;
    for (size_t i = 0; i < 16; ++i) {
        NoteInfo n;
        int idx = (mode == "random") ? (std::rand() % intervals.size()) : (i % intervals.size());
        n.frequency = root_f * std::pow(2.0f, intervals[idx] / 12.0f);
        n.duration = note_dur * 0.9f;
        n.velocity = (i % 4 == 0) ? 1.0f : 0.7f;
        n.start_time = i * note_dur;
        notes.push_back(n);
    }

    return GenerateSequenceBuffer(preset_name, notes, sample_rate);
}

std::vector<float> WaveGenerator::GenerateEuclideanBuffer(const std::string& preset_name, const std::string& root_note, const std::string& scale_type, int octave, int steps, int pulses, float tempo, float sample_rate) {
    auto pattern = GenerateEuclidean(steps, pulses);
    auto scale_notes = CreateScale(root_note, scale_type, octave, 0.5f);
    float step_dur = 60.0f / tempo / 2.0f;

    std::vector<NoteInfo> notes;
    for (int i = 0; i < steps; ++i) {
        if (pattern[i]) {
            NoteInfo n;
            n.frequency = scale_notes[i % scale_notes.size()].frequency;
            n.duration = step_dur * 0.8f;
            n.velocity = (i % 4 == 0) ? 1.0f : 0.7f;
            n.start_time = i * step_dur;
            notes.push_back(n);
        }
    }
    return GenerateSequenceBuffer(preset_name, notes, sample_rate);
}

float WaveGenerator::NoteToFrequency(const std::string& note) {
    static std::map<std::string, float> note_map = {
        {"C", 0}, {"C#", 1}, {"Db", 1}, {"D", 2}, {"D#", 3}, {"Eb", 3},
        {"E", 4}, {"F", 5}, {"F#", 6}, {"Gb", 6}, {"G", 7}, {"G#", 8},
        {"Ab", 8}, {"A", 9}, {"A#", 10}, {"Bb", 10}, {"B", 11}
    };
    if (note.empty()) return 440.0f;
    size_t last_char = note.find_last_not_of("0123456789");
    std::string name = note.substr(0, last_char + 1);
    int octave = (last_char < note.size() - 1) ? std::stoi(note.substr(last_char + 1)) : 1;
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
        n.start_time = 0;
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
    if (rotation != 0) {
        std::vector<bool> rotated(steps);
        for (int i = 0; i < steps; ++i) rotated[(i + rotation) % steps] = pattern[i];
        return rotated;
    }
    return pattern;
}

void WaveGenerator::NormalizeWaveform(std::vector<float>& waveform) {
    float max_amp = 0.0f;
    for (float s : waveform) max_amp = std::max(max_amp, std::abs(s));
    if (max_amp > 0.01f) {
        for (float& s : waveform) s /= max_amp;
    }
}
