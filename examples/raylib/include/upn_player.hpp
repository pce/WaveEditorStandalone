#ifndef UPN_PLAYER_HPP
#define UPN_PLAYER_HPP

#include "../../../include/UpnEngine.hpp"
#include <vector>
#include <string>
#include <memory>
#include <fstream>
#include <sstream>
#include <map>

namespace Upn {

struct Step {
    bool active = false;
    float frequency = 440.0f;
    float velocity = 0.8f;
    float duration = 0.1f;
};

struct Track {
    std::string name;
    std::vector<Step> steps;
    std::unique_ptr<Voice> synth;
    float gain = 1.0f;
    int current_step = 0;
    float step_timer = 0.0f;
    bool is_muted = false;

    Track(const std::string& n, std::unique_ptr<Voice> v)
        : name(n), synth(std::move(v)) {
        steps.resize(16);
    }
};

class Player {
public:
    Player(float sampleRate = 44100.0f)
        : sample_rate_(sampleRate), tempo_(120.0f), is_playing_(false) {}

    void SetTempo(float bpm) { tempo_ = bpm; }
    void Start() { is_playing_ = true; }
    void Stop() { is_playing_ = false; }

    void AddTrack(int type, const std::string& name) {
        std::unique_ptr<Voice> voice;
        if (type == 0) voice = std::make_unique<BassSynth>();
        else if (type == 1) voice = std::make_unique<DrumSynth>();
        else voice = std::make_unique<DroneSynth>();

        tracks_.emplace_back(name, std::move(voice));
    }

    std::vector<Track>& GetTracks() { return tracks_; }

    // Load UPNPROJ settings and bootstrap tracks
    bool LoadProject(const std::string& path) {
        std::ifstream file(path);
        if (!file.is_open()) return false;

        tracks_.clear();
        std::string line, section;

        while (std::getline(file, line)) {
            if (line.empty() || line[0] == '#') continue;
            if (line.find("---") != std::string::npos) {
                section = line;
                continue;
            }

            size_t sep = line.find('=');
            if (sep == std::string::npos) continue;

            std::string key = line.substr(0, sep);
            std::string val = line.substr(sep + 1);

            if (section == "---SETTINGS---") {
                if (key == "master_tempo") tempo_ = std::stof(val);
                if (key == "sample_rate") sample_rate_ = std::stof(val);
            }
            else if (section == "---TRACKS---") {
                if (key == "grid_tempo") tempo_ = std::stof(val);
            }
        }

        // Bootstrap basic Variation A (Kick + Bass) if empty
        if (tracks_.empty()) {
            BootstrapDefaultTracks();
        }

        return true;
    }

    void BootstrapDefaultTracks() {
        // Track 0: Kick
        AddTrack(1, "Kick Track");
        auto& kick = tracks_[0];
        for(int i=0; i<16; i+=4) kick.steps[i] = {true, 60.0f, 0.9f, 0.1f};

        // Track 1: Bass
        AddTrack(0, "Bass Track");
        auto& bass = tracks_[1];
        bass.steps[2] = {true, 110.0f, 0.7f, 0.1f};
        bass.steps[6] = {true, 110.0f, 0.7f, 0.1f};
        bass.steps[10] = {true, 110.0f, 0.7f, 0.1f};
        bass.steps[14] = {true, 110.0f, 0.7f, 0.1f};
    }

    void Process(float* buffer, int frames) {
        if (!is_playing_) {
            for (int i = 0; i < frames * 2; ++i) buffer[i] = 0;
            return;
        }

        float seconds_per_step = 60.0f / (tempo_ * 4.0f); // 16th notes

        for (int i = 0; i < frames; ++i) {
            float mixed_sample = 0;

            for (auto& track : tracks_) {
                // Handle Step Sequencing
                track.step_timer += (1.0f / sample_rate_);
                if (track.step_timer >= seconds_per_step) {
                    track.step_timer -= seconds_per_step;
                    track.current_step = (track.current_step + 1) % track.steps.size();

                    const auto& step = track.steps[track.current_step];
                    if (step.active && !track.is_muted) {
                        track.synth->NoteOn(step.frequency, step.velocity);
                    }
                }

                mixed_sample += track.synth->NextSample(sample_rate_) * track.gain;
            }

            // Output Stereo (Raylib standard)
            buffer[i * 2] = mixed_sample;     // Left
            buffer[i * 2 + 1] = mixed_sample; // Right
        }
    }

private:
    float sample_rate_;
    float tempo_;
    bool is_playing_;
    std::vector<Track> tracks_;
};

} // namespace Upn

#endif // UPN_PLAYER_HPP
