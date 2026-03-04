#pragma once

#include <vector>
#include <string>
#include <cmath>
#include <memory>
#include <algorithm>
#include <random>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Upn {

enum class OscType {
    SINE,
    SAWTOOTH,
    SQUARE,
    TRIANGLE,
    NOISE
};

enum class NoiseType {
    NOISE_WHITE,
    NOISE_PINK,
    NOISE_BROWNIAN
};

enum class FilterType {
    LOWPASS,
    HIGHPASS,
    BANDPASS,
    NOTCH
};

struct ADSR {
    float attack = 0.01f;
    float decay = 0.1f;
    float sustain = 0.7f;
    float release = 0.2f;

    float Process(float time, float duration, bool released, float& releaseTime, float sampleRate) {
        if (!released) {
            if (time < attack) return time / attack;
            if (time < attack + decay) {
                return 1.0f - ((time - attack) / decay) * (1.0f - sustain);
            }
            if (time < duration) return sustain;
            releaseTime = 0.0f;
            return sustain;
        } else {
            releaseTime += (1.0f / sampleRate);
            if (releaseTime >= release) return 0.0f;
            return sustain * (1.0f - (releaseTime / release));
        }
    }
};

struct Filter {
    FilterType type = FilterType::LOWPASS;
    float cutoff = 1000.0f;
    float resonance = 0.7f;
    float env_mod = 0.0f;
    float v1 = 0, v2 = 0;

    float Process(float input, float sampleRate, float env_val = 0.0f) {
        float target_cutoff = cutoff + (env_mod * env_val * 8000.0f);
        target_cutoff = std::clamp(target_cutoff, 20.0f, sampleRate * 0.45f);

        float f = 2.0f * std::sin(M_PI * target_cutoff / sampleRate);
        float q = 1.0f / resonance;

        v1 += f * (input - v1 - q * v2);
        v2 += f * v1;

        switch(type) {
            case FilterType::LOWPASS:  return v2;
            case FilterType::HIGHPASS: return input - v1 - q * v2;
            case FilterType::BANDPASS: return v1;
            case FilterType::NOTCH:    return input - v1;
            default: return v2;
        }
    }
};

/**
 * BBD-style Delay Effect (Mono)
 */
struct Delay {
    float dry_mix = 1.0f;
    float wet_mix = 0.5f;
    float feedback = 0.4f;
    int delay_len_samples = 0;
    std::vector<float> buffer;
    int index = 0;

    void SetTime(float ms, float sampleRate) {
        delay_len_samples = (int)(ms * (sampleRate / 1000.0f));
        if (delay_len_samples < 1) delay_len_samples = 1;
        buffer.assign(delay_len_samples, 0.0f);
        index = 0;
    }

    void Reset() {
        std::fill(buffer.begin(), buffer.end(), 0.0f);
        index = 0;
    }

    float Process(float input) {
        if (delay_len_samples <= 0) return input;

        float delayed = buffer[index];
        float output = (input * dry_mix) + (delayed * wet_mix);

        // Update delay line (BBD style feedback)
        buffer[index] = input + (delayed * feedback);

        if (++index >= delay_len_samples) index = 0;
        return output;
    }
};

/**
 * Simple Parametric EQ Band (Biquad Filter)
 */
struct EQBand {
    float frequency = 1000.0f;
    float gain_db = 0.0f;
    float Q = 1.0f;

    float b0, b1, b2, a1, a2;
    float x1 = 0, x2 = 0, y1 = 0, y2 = 0;

    void UpdateCoefficients(float sampleRate) {
        float A = std::pow(10.0f, gain_db / 40.0f);
        float omega = 2.0f * (float)M_PI * frequency / sampleRate;
        float sn = std::sin(omega);
        float cs = std::cos(omega);
        float alpha = sn / (2.0f * Q);

        // Peaking EQ coefficients
        float b0_raw = 1.0f + alpha * A;
        b0 = (1.0f + alpha * A) / (1.0f + alpha / A);
        b1 = (-2.0f * cs) / (1.0f + alpha / A);
        b2 = (1.0f - alpha * A) / (1.0f + alpha / A);
        a1 = (-2.0f * cs) / (1.0f + alpha / A);
        a2 = (1.0f - alpha / A) / (1.0f + alpha / A);

        // Normalized
        b0 /= b0_raw; b1 /= b0_raw; b2 /= b0_raw;
        a1 /= b0_raw; a2 /= b0_raw;
    }

    float Process(float x) {
        float y = b0*x + b1*x1 + b2*x2 - a1*y1 - a2*y2;
        x2 = x1; x1 = x;
        y2 = y1; y1 = y;
        return y;
    }
};

class Voice {
public:
    virtual ~Voice() = default;
    virtual float NextSample(float sampleRate) = 0;
    virtual void NoteOn(float freq, float vel) = 0;
    virtual void NoteOff() = 0;
    virtual bool IsActive() const = 0;
};

inline float GenerateOsc(OscType type, float phase, std::mt19937& rng) {
    switch(type) {
        case OscType::SINE:     return std::sin(2.0f * (float)M_PI * phase);
        case OscType::SAWTOOTH: return 2.0f * phase - 1.0f;
        case OscType::SQUARE:   return phase < 0.5f ? 1.0f : -1.0f;
        case OscType::TRIANGLE: return 4.0f * std::abs(phase - 0.5f) - 1.0f;
        case OscType::NOISE:    {
            std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
            return dist(rng);
        }
        default: return 0.0f;
    }
}

/**
 * Multi-flavor Noise Generator
 */
struct NoiseGenerator {
    float b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0; // Pink
    float last_out = 0; // Brownian
    std::mt19937 rng;

    float Next(NoiseType type) {
        std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
        float white = dist(rng);

        if (type == NoiseType::NOISE_WHITE) return white;

        if (type == NoiseType::NOISE_PINK) {
            // Voss-McCartney algorithm
            b0 = 0.99886f * b0 + white * 0.0555179f;
            b1 = 0.99332f * b1 + white * 0.0750759f;
            b2 = 0.96900f * b2 + white * 0.1538520f;
            b3 = 0.86650f * b3 + white * 0.3104856f;
            b4 = 0.55000f * b4 + white * 0.5329522f;
            b5 = -0.7616f * b5 - white * 0.0168980f;
            float p = b0 + b1 + b2 + b3 + b4 + b5 + b6 + white * 0.5362f;
            b6 = white * 0.115926f;
            return p * 0.11f;
        }

        if (type == NoiseType::NOISE_BROWNIAN) {
            float out = (last_out + (0.02f * white)) / 1.02f;
            last_out = out;
            return out * 3.5f;
        }
        return white;
    }
};

/**
 * Bass/Lead Synth (303 / MS-20 style)
 */
class BassSynth : public Voice {
public:
    OscType osc1_type = OscType::SAWTOOTH;
    OscType osc2_type = OscType::SQUARE;
    float mix = 0.5f;
    float detune = 0.005f;
    ADSR envelope;
    Filter filter;

    float phase1 = 0, phase2 = 0;
    float frequency = 440.0f;
    float velocity = 0.0f;
    float time = 0.0f;
    float releaseTime = 0.0f;
    bool active = false;
    bool released = false;
    std::mt19937 rng;

    void NoteOn(float freq, float vel) override {
        frequency = freq;
        velocity = vel;
        time = 0;
        active = true;
        released = false;
        // Reset filter state on trigger
        filter.v1 = filter.v2 = 0;
    }

    void NoteOff() override { released = true; releaseTime = 0; }
    bool IsActive() const override { return active; }

    void ApplySysEx(const std::vector<uint8_t>& sysex) {
        if (sysex.size() < 13 || sysex[0] != 0xF0 || sysex.back() != 0xF7) return;
        osc1_type = (OscType)sysex[3];
        osc2_type = (OscType)sysex[4];
        mix = sysex[5] / 127.0f;
        detune = sysex[6] / 1270.0f;
        envelope.attack = sysex[7] / 127.0f;
        envelope.decay = sysex[8] / 127.0f;
        envelope.sustain = sysex[9] / 127.0f;
        envelope.release = sysex[10] / 127.0f;
        filter.cutoff = sysex[11] * 80.0f;
        filter.resonance = sysex[12] / 12.0f;
    }

    std::vector<uint8_t> GenerateSysEx() const {
        std::vector<uint8_t> sysex;
        sysex.push_back(0xF0);
        sysex.push_back(0x7D);
        sysex.push_back(0x01);
        sysex.push_back((uint8_t)osc1_type);
        sysex.push_back((uint8_t)osc2_type);
        sysex.push_back((uint8_t)(mix * 127.0f));
        sysex.push_back((uint8_t)(detune * 1270.0f));
        sysex.push_back((uint8_t)(envelope.attack * 127.0f));
        sysex.push_back((uint8_t)(envelope.decay * 127.0f));
        sysex.push_back((uint8_t)(envelope.sustain * 127.0f));
        sysex.push_back((uint8_t)(envelope.release * 127.0f));
        sysex.push_back((uint8_t)(std::clamp(filter.cutoff / 80.0f, 0.0f, 127.0f)));
        sysex.push_back((uint8_t)(filter.resonance * 12.0f));
        sysex.push_back(0xF7);
        return sysex;
    }

    float NextSample(float sampleRate) override {
        if (!active) return 0.0f;
        float env = envelope.Process(time, 100.0f, released, releaseTime, sampleRate);
        float s1 = GenerateOsc(osc1_type, phase1, rng);
        float s2 = GenerateOsc(osc2_type, phase2, rng);
        float out = (s1 * (1.0f - mix) + s2 * mix) * velocity;
        out = filter.Process(out, sampleRate, env) * env;
        phase1 += frequency / sampleRate;
        if (phase1 >= 1.0f) phase1 -= 1.0f;
        phase2 += (frequency * (1.0f + detune)) / sampleRate;
        if (phase2 >= 1.0f) phase2 -= 1.0f;
        time += 1.0f / sampleRate;
        if (released && releaseTime >= envelope.release) active = false;
        return out;
    }
};

/**
 * Enhanced Drum Synth (SY-1 / Percussion)
 * Features noise blending, scaled noise tracking, and dual-osc tone for Cowbells/Snares.
 */
class DrumSynth : public Voice {
public:
    float sweep = 0.5f;
    float decay = 0.2f;
    float noiseMix = 0.1f;
    float noiseColor = 0.5f; // 0.0 Brownian, 0.5 Pink, 1.0 White
    float noiseScale = 0.0f; // Scale Noise: Pitch tracking intensity for noise

    // Tone generation (for Cowbells/Snares)
    float toneMix = 0.0f;
    float toneRatio = 1.48f; // Frequency ratio for second OSC (metallic)

    Filter filter;
    NoiseGenerator noiseGen;

    float phase1 = 0, phase2 = 0;
    float baseFreq = 100.0f;
    float time = 0;
    bool active = false;

    void NoteOn(float freq, float vel) override {
        baseFreq = freq;
        time = 0;
        active = true;
        filter.v1 = filter.v2 = 0;
    }

    void NoteOff() override {}
    bool IsActive() const override { return active; }

    float NextSample(float sampleRate) override {
        if (!active) return 0.0f;

        float env = std::exp(-time / std::max(0.001f, decay));
        float pitchEnv = std::exp(-time / std::max(0.001f, decay * 0.15f));

        // 1. Noise Source with Color Blending
        float n_brown = noiseGen.Next(NoiseType::NOISE_BROWNIAN);
        float n_pink = noiseGen.Next(NoiseType::NOISE_PINK);
        float n_white = noiseGen.Next(NoiseType::NOISE_WHITE);

        float noiseSource;
        if (noiseColor < 0.5f) {
            float t = noiseColor * 2.0f;
            noiseSource = n_brown * (1.0f - t) + n_pink * t;
        } else {
            float t = (noiseColor - 0.5f) * 2.0f;
            noiseSource = n_pink * (1.0f - t) + n_white * t;
        }

        // 2. Scale Noise (Korg 770 style pitch tracking for noise)
        // We use the base frequency to modulate the noise pulse/edge if needed,
        // but here we simulate it via resonant filter tracking.
        float noiseTrackCutoff = filter.cutoff + (baseFreq * noiseScale);

        // 3. Tone Source (Dual OSC for metallic/snare body)
        float freq = baseFreq * (1.0f + sweep * 20.0f * pitchEnv);
        float osc1 = std::sin(2.0f * (float)M_PI * phase1);
        float osc2 = std::sin(2.0f * (float)M_PI * phase2);
        float toneSource = (osc1 * 0.6f + osc2 * 0.4f);

        // Mix components
        float raw = (toneSource * (1.0f - noiseMix)) + (noiseSource * noiseMix);

        // Apply Filter (tracked by noiseScale)
        float currentCutoff = filter.cutoff;
        filter.cutoff = std::clamp(noiseTrackCutoff, 20.0f, 18000.0f);
        float out = filter.Process(raw, sampleRate, env) * env;
        filter.cutoff = currentCutoff; // Restore

        // Update Phases
        phase1 += freq / sampleRate;
        if (phase1 >= 1.0f) phase1 -= 1.0f;
        phase2 += (freq * toneRatio) / sampleRate;
        if (phase2 >= 1.0f) phase2 -= 1.0f;

        time += 1.0f / sampleRate;
        if (env < 0.001f) active = false;
        return out;
    }
};

/**
 * Enhanced Drone Synth
 * Uses 8 oscillators with individual LFO-driven frequency and amplitude modulation
 * for rich, evolving, and wide cinematic textures.
 */
class DroneSynth : public Voice {
public:
    struct OscState {
        float freq_mult;
        float amp;
        float phase;
        float lfo_phase;
        float lfo_freq;
        float lfo_amp_phase;
        float lfo_amp_freq;
    };

    std::vector<OscState> oscillators;
    float base_freq = 60.0f;
    float noise_mix = 0.1f;
    bool active = false;
    std::mt19937 rng;
    Filter lpFilter;

    DroneSynth() {
        std::uniform_real_distribution<float> fDist(0.01f, 0.2f);
        std::uniform_real_distribution<float> pDist(0.0f, 1.0f);

        // Setup 8 detuned oscillators with varying LFO rates
        float ratios[] = { 1.0f, 1.002f, 0.5f, 0.501f, 1.5f, 1.498f, 2.0f, 0.75f };
        for (int i = 0; i < 8; ++i) {
            OscState o;
            o.freq_mult = ratios[i];
            o.amp = (i < 4) ? 0.4f : 0.2f;
            o.phase = pDist(rng);
            o.lfo_phase = pDist(rng);
            o.lfo_freq = fDist(rng);
            o.lfo_amp_phase = pDist(rng);
            o.lfo_amp_freq = fDist(rng) * 0.5f;
            oscillators.push_back(o);
        }
        lpFilter.cutoff = 400.0f;
        lpFilter.resonance = 1.2f;
    }

    void NoteOn(float freq, float vel) override {
        base_freq = freq;
        active = true;
        lpFilter.v1 = lpFilter.v2 = 0;
    }

    void NoteOff() override { active = false; }
    bool IsActive() const override { return active; }

    float NextSample(float sampleRate) override {
        if (!active) return 0.0f;

        float out = 0;
        for (auto& o : oscillators) {
            // Evolving frequency modulation (Slow drift)
            float freqMod = std::sin(2.0f * M_PI * o.lfo_phase) * 0.005f;
            float freq = base_freq * o.freq_mult * (1.0f + freqMod);

            // Evolving amplitude modulation (Shimmer)
            float ampMod = 0.8f + 0.2f * std::sin(2.0f * M_PI * o.lfo_amp_phase);

            out += GenerateOsc(OscType::SAWTOOTH, o.phase, rng) * o.amp * ampMod;

            o.phase += freq / sampleRate;
            if (o.phase >= 1.0f) o.phase -= 1.0f;

            o.lfo_phase += o.lfo_freq / sampleRate;
            if (o.lfo_phase >= 1.0f) o.lfo_phase -= 1.0f;

            o.lfo_amp_phase += o.lfo_amp_freq / sampleRate;
            if (o.lfo_amp_phase >= 1.0f) o.lfo_amp_phase -= 1.0f;
        }

        float noise = GenerateOsc(OscType::NOISE, 0, rng) * noise_mix;
        float mixed = (out / 4.0f) + noise; // Scaled for 8 oscillators

        return lpFilter.Process(mixed, sampleRate);
    }
};

} // namespace Upn
