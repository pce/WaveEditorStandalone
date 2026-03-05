#pragma once

#include <vector>
#include <string>
#include <deque>
#include <memory>
#include <map>
#include <SDL.h>

/**
 * Snapshot represents a single state of the Waveform buffer.
 */
struct WaveSnapshot {
    std::vector<float> buffer;
    std::string description;
};

/**
 * HistoryManager handles the Undo/Redo stack for the WaveEditor.
 */
class HistoryManager {
public:
    HistoryManager(size_t max_states = 32) : max_states_(max_states), current_index_(-1) {}

    void PushState(const std::vector<float>& buffer, const std::string& description) {
        // If we are pushing a new state after undoing, clear the redo branch
        if (current_index_ < (int)states_.size() - 1) {
            states_.erase(states_.begin() + current_index_ + 1, states_.end());
        }

        states_.push_back({buffer, description});

        if (states_.size() > max_states_) {
            states_.pop_front();
        } else {
            current_index_++;
        }
    }

    bool CanUndo() const { return current_index_ > 0; }
    bool CanRedo() const { return current_index_ < (int)states_.size() - 1; }

    const WaveSnapshot* Undo() {
        if (CanUndo()) {
            current_index_--;
            return &states_[current_index_];
        }
        return nullptr;
    }

    const WaveSnapshot* Redo() {
        if (CanRedo()) {
            current_index_++;
            return &states_[current_index_];
        }
        return nullptr;
    }

    void Clear() {
        states_.clear();
        current_index_ = -1;
    }

private:
    size_t max_states_;
    std::deque<WaveSnapshot> states_;
    int current_index_;
};

/**
 * InputConfig defines VIM-like shortcuts and key mappings.
 */
struct InputConfig {
    std::map<SDL_Keycode, std::string> key_map;

    InputConfig() {
        // Default VIM-style mappings
        key_map[SDLK_x] = "cut";
        key_map[SDLK_y] = "yank"; // copy
        key_map[SDLK_p] = "paste";
        key_map[SDLK_u] = "undo";
        key_map[SDLK_r] = "redo";
        key_map[SDLK_v] = "visual"; // selection mode toggle
        key_map[SDLK_n] = "new";
        key_map[SDLK_q] = "quit";
        key_map[SDLK_SPACE] = "play_pause";
    }

    void LoadFromFile(const std::string& path) {
        // TODO: Implement simple parser for settings/shortcuts.json
    }
};
