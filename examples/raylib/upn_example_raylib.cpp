#include "raylib.h"
#include "include/upn_player.hpp"
#include <vector>
#include <iostream>

// Global pointer for the Raylib audio callback
static Upn::Player* g_player = nullptr;

/**
 * Raylib Audio Callback
 * This function is called by the audio driver when it needs more samples.
 * We delegate the DSP processing to the Upn::Player.
 */
void RaylibAudioCallback(void* buffer, unsigned int frames) {
    if (g_player) {
        g_player->Process((float*)buffer, (int)frames);
    }
}

int main(int argc, char* argv[]) {
    // 1. Initialize Raylib
    const int screenWidth = 800;
    const int screenHeight = 600;

    // Set config flags for high quality and vsync
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
    InitWindow(screenWidth, screenHeight, "UPN Player - Raylib Engine Integration");
    InitAudioDevice();

    // 2. Initialize UPN Player
    Upn::Player player(44100.0f);
    g_player = &player;

    // 3. Load Project or Bootstrap Default
    // If a project file is passed as an argument, load it, otherwise bootstrap
    bool loaded = false;
    if (argc > 1) {
        std::string filePath = argv[1];
        std::string ext = filePath.substr(filePath.find_last_of(".") + 1);
        if (ext == "mid" || ext == "midi") {
            if (player.LoadMIDI(filePath)) {
                loaded = true;
                std::cout << "Loaded MIDI Sequence: " << filePath << std::endl;
            }
        } else if (player.LoadProject(filePath)) {
            loaded = true;
            std::cout << "Loaded project: " << filePath << std::endl;
        }
    }

    if (!loaded) {
        // Bootstrap a default "Variation A" pattern (Kick & Bass)
        player.BootstrapDefaultTracks();
        player.SetTempo(124.0f);
        std::cout << "Bootstrapped default procedural tracks." << std::endl;
    }

    // 4. Set Raylib Audio Stream
    // UPN Engine processes 32-bit float stereo by default
    SetAudioStreamBufferSizeDefault(1024);
    AudioStream stream = LoadAudioStream(44100, 32, 2);
    SetAudioStreamCallback(stream, RaylibAudioCallback);

    PlayAudioStream(stream);
    player.Start();

    SetTargetFPS(60);

    // Variation management (for demo purposes)
    int currentVariation = 0; // 0: A, 1: B (Random)

    while (!WindowShouldClose()) {
        // --- INPUT LOGIC ---
        if (IsKeyPressed(KEY_SPACE)) {
            static bool playing = true;
            playing = !playing;
            if (playing) player.Start(); else player.Stop();
        }

        // Procedural Variation Toggle (Example of runtime manipulation)
        if (IsKeyPressed(KEY_V)) {
            currentVariation = (currentVariation + 1) % 2;
            auto& tracks = player.GetTracks();
            if (tracks.size() >= 2) {
                if (currentVariation == 1) {
                    // Switch Bass to a more syncopated rhythm
                    for(int i=0; i<16; i++) tracks[1].steps[i].active = (i % 3 == 0);
                } else {
                    // Back to standard Variation A
                    for(int i=0; i<16; i++) tracks[1].steps[i].active = (i % 4 == 2);
                }
            }
        }

        // --- RENDER LOGIC ---
        BeginDrawing();
        ClearBackground(GetColor(0x181818FF)); // Dark Modern Background

        // Draw Header
        DrawRectangle(0, 0, screenWidth, 60, GetColor(0x252525FF));
        DrawText("UPN PROCEDURAL AUDIO ENGINE", 20, 18, 22, LIGHTGRAY);

        if (loaded) {
            DrawText(TextFormat("SOURCE: %s", argv[1]), 20, 70, 18, SKYBLUE);
        } else {
            DrawText("MODE: PROCEDURAL BOOTSTRAP", 20, 70, 18, GOLD);
        }

        DrawText("Controls: [SPACE] Play/Pause | [V] Toggle Variation A/B", 20, screenHeight - 40, 16, GRAY);

        // --- VISUALIZE TRACKS ---
        auto& tracks = player.GetTracks();
        for (size_t t = 0; t < tracks.size(); t++) {
            int yPos = 120 + (t * 100);

            // Track Info
            DrawText(tracks[t].name.c_str(), 30, yPos, 20, tracks[t].is_muted ? DARKGRAY : RAYWHITE);

            // Visual Level Meter (Simplified)
            float level = tracks[t].synth->IsActive() ? 0.8f : 0.0f;
            DrawRectangle(30, yPos + 25, 100 * level, 10, GREEN);

            // Step Visualization
            for (int s = 0; s < 16; s++) {
                Rectangle stepRect = { (float)150 + (s * 35), (float)yPos, 30, 40 };
                Color baseCol = tracks[t].steps[s].active ? BLUE : DARKGRAY;

                // Highlight current playhead
                if (tracks[t].current_step == s) {
                    DrawRectangleRec(stepRect, MAROON);
                } else {
                    DrawRectangleLinesEx(stepRect, 1, baseCol);
                    if (tracks[t].steps[s].active) {
                        DrawRectangle(stepRect.x + 4, stepRect.y + 4, 22, 32, baseCol);
                    }
                }
            }
        }

        // Playhead progress circle
        float time = GetTime();
        DrawCircle(screenWidth - 100, 100, 40 + sin(time * 4.0f) * 5.0f, Fade(SKYBLUE, 0.5f));
        DrawText("SYNC", screenWidth - 122, 92, 16, WHITE);

        EndDrawing();
    }

    // Cleanup
    UnloadAudioStream(stream);
    CloseAudioDevice();
    CloseWindow();

    return 0;
}
