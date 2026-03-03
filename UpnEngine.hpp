#pragma once

#include <vector>
#include <string>
#include <cmath>
#include <memory>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

namespace Upn {

enum class OscWaveform {
    SINE,
    SAW,
    SQUARE,
    TRIANGLE,
    NOISE,
    WAVETABLE
};

struct ADSR {
    float attack = 0.01f;
    float decay = 0.1f;
    float sustain = 0.7f;
    float release = 0.2f;

    float Process(float time, float duration, bool released, float& releaseTime) {
        if (!released) {
            if (time < attack) return time / attack;
            if (time < attack + decay) {
                return 1.0f - ((time - attack) / decay) * (1.0f - sustain);
            }
            if (time < duration) return sustain;
            releaseTime = 0.0f;
            return sustain; // Hold sustain until released
        } else {
            releaseTime += (1.0f / 44100.0f); // Simplistic delta
            if (releaseTime >= release) return 0.0f;
            return sustain * (1.0f - (releaseTime / release));
        }
    }
};

struct Filter {
    float cutoff = 1000.0f;
    float resonance = 0.7f;
    float v1 = 0, v2 = 0;

    float Process(float input, float sampleRate) {
        float f = 2.0f * std::sin(M_PI * cutoff / sampleRate);
        float q = 1.0f / resonance;
        v1 += f * (input - v1 - q * v2);
        v2 += f * v1;
        return v2; // Lowpass
    }
};

// Base Voice Class for different engines
class Voice {
public:
    virtual ~Voice() = default;
    virtual float NextSample(float sampleRate) = 0;
    virtual void NoteOn(float freq, float vel) = 0;
    virtual void NoteOff() = 0;
    virtual bool IsActive() const = 0;
};


/**
 * Mono/Bass Synth Voice using two oscillators and an ADSR envelope.
 */
class BassSynth : public Voice {
public:
    OscWaveform osc1_type = OscWaveform::SAW;
    OscWaveform osc2_type = OscWaveform::SQUARE;
    float mix = 0.5f;
    float detune = 0.05f;
    ADSR envelope;
    Filter filter;

    float phase1 = 0, phase2 = 0;
    float frequency = 440.0f;
    float velocity = 0.0f;
    float time = 0.0f;
    float releaseTime = 0.0f;
    bool active = false;
    bool released = false;

    void NoteOn(float freq, float vel) override {
        frequency = freq;
        velocity = vel;
        time = 0;
        active = true;
        released = false;
    }

    void NoteOff() override {
        released = true;
        releaseTime = 0;
    }

    bool IsActive() const override { return active; }

    float NextSample(float sampleRate) override {
        if (!active) return 0.0f;

        auto gen = [&](OscWaveform type, float p) -> float {
            switch(type) {
                case OscWaveform::SINE: return (float)std::sin(2.0f * M_PI * p);
                case OscWaveform::SAW: return 2.0f * p - 1.0f;
                case OscWaveform::SQUARE: return p < 0.5f ? 1.0f : -1.0f;
                case OscWaveform::TRIANGLE: return 4.0f * std::abs(p - 0.5f) - 1.0f;
                case OscWaveform::NOISE: return ((float)rand() / RAND_MAX) * 2.0f - 1.0f;
                default: return 0.0f;
            }
        };

        float s1 = gen(osc1_type, phase1);
        float s2 = gen(osc2_type, phase2);

        float out = (s1 * (1.0f - mix) + s2 * mix) * velocity;
        float env = envelope.Process(time, 100.0f, released, releaseTime); // Long duration for manual gate

        out = filter.Process(out, sampleRate) * env;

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
 * Drum Synth Voice using a pitch sweep and noise mix.
 */
class DrumSynth : public Voice {
public:
    float sweep = 0.5f; // Pitch sweep amount
    float decay = 0.2f;
    float noiseMix = 0.2f;

    float phase = 0;
    float currentFreq = 0;
    float baseFreq = 100.0f;
    float time = 0;
    bool active = false;

    void NoteOn(float freq, float vel) override {
        baseFreq = freq;
        currentFreq = freq * (1.0f + sweep * 10.0f);
        time = 0;
        active = true;
    }

    void NoteOff() override {} // Percussive usually ignores note off

    bool IsActive() const override { return active; }

    float NextSample(float sampleRate) override {
        if (!active) return 0.0f;

        float env = std::exp(-time / decay);
        float pitchEnv = std::exp(-time / (decay * 0.5f));
        float freq = baseFreq + (currentFreq - baseFreq) * pitchEnv;

        float osc = std::sin(2.0f * M_PI * phase);
        float noise = ((float)rand() / RAND_MAX) * 2.0f - 1.0f;

        float out = (osc * (1.0f - noiseMix) + noise * noiseMix) * env;

        phase += freq / sampleRate;
        if (phase >= 1.0f) phase -= 1.0f;

        time += 1.0f / sampleRate;
        if (env < 0.001f) active = false;

        return out;
    }
};

/**
 * Wavetable Synth Voice using a single or multi-cycle sweep through a waveform table.
 */
class WavetableSynth : public Voice {
public:
    std::vector<float> table; // The waveform data
    ADSR envelope;
    ADSR tableEnvelope;       // Envelope for table sweep
    float sweep = 0.0f;       // Base sweep through the table
    float lfoFreq = 1.0f;     // LFO frequency for sweep
    float lfoAmount = 0.0f;   // LFO amount for sweep

    float phase = 0;
    float lfoPhase = 0;
    float frequency = 440.0f;
    float velocity = 0.0f;
    float time = 0;
    float releaseTime = 0;
    bool active = false;
    bool released = false;

    void NoteOn(float freq, float vel) override {
        frequency = freq;
        velocity = vel;
        time = 0;
        active = true;
        released = false;
    }

    void NoteOff() override {
        released = true;
        releaseTime = 0;
    }

    bool IsActive() const override { return active; }

    float NextSample(float sampleRate) override {
        if (!active || table.empty()) return 0.0f;

        // Calculate index in table based on phase and sweep
        float tableSize = (float)table.size();

        float tableEnv = tableEnvelope.Process(time, 100.0f, released, releaseTime);
        float lfo = std::sin(2.0f * M_PI * lfoPhase) * lfoAmount;

        float index = (phase + (time * sweep) + (tableEnv * 0.5f) + lfo) * (tableSize - 1);

        // Wrap index
        while(index >= tableSize) index -= tableSize;
        while(index < 0) index += tableSize;

        int i0 = (int)index;
        int i1 = (i0 + 1) % table.size();
        float frac = index - i0;
        float s = table[i0] * (1.0f - frac) + table[i1] * frac;

        float env = envelope.Process(time, 100.0f, released, releaseTime);
        float out = s * velocity * env;

        phase += frequency / sampleRate;
        if (phase >= 1.0f) phase -= 1.0f;

        lfoPhase += lfoFreq / sampleRate;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

        time += 1.0f / sampleRate;
        if (released && releaseTime >= envelope.release) active = false;

        return out;
    }
};


/**
 * Drone Synth Voice using multiple oscillators for thick textures.
 */
class DroneSynth : public Voice {
public:
    struct Osc {
        float freq_mult;
        float amp;
        float phase;
        float lfo_phase;
        float lfo_freq;
    };

    std::vector<Osc> oscillators;
    float base_freq = 60.0f;
    float noise_mix = 0.05f;
    bool active = false;

    DroneSynth() {
        // Initialize with some default harmonic/inharmonic oscillators
        oscillators.push_back({1.0f, 0.5f, 0.0f, 0.0f, 0.1f});
        oscillators.push_back({1.01f, 0.3f, 0.2f, 0.4f, 0.07f});
        oscillators.push_back({0.5f, 0.4f, 0.5f, 0.8f, 0.05f});
        oscillators.push_back({1.5f, 0.2f, 0.7f, 0.1f, 0.13f});
    }

    void NoteOn(float freq, float vel) override {
        base_freq = freq;
        active = true;
    }

    void NoteOff() override {
        active = false;
    }

    bool IsActive() const override { return active; }

    float NextSample(float sampleRate) override {
        if (!active) return 0.0f;

        float out = 0;
        for (auto& o : oscillators) {
            // Slight frequency modulation by LFO
            float lfo = std::sin(2.0f * M_PI * o.lfo_phase) * 0.01f;
            float freq = base_freq * o.freq_mult * (1.0f + lfo);

            out += std::sin(2.0f * M_PI * o.phase) * o.amp;

            o.phase += freq / sampleRate;
            if (o.phase >= 1.0f) o.phase -= 1.0f;

            o.lfo_phase += o.lfo_freq / sampleRate;
            if (o.lfo_phase >= 1.0f) o.lfo_phase -= 1.0f;
        }

        float noise = (((float)rand() / RAND_MAX) * 2.0f - 1.0f) * noise_mix;
        return (out / (float)oscillators.size()) + noise;
    }
};

} // namespace Upn
