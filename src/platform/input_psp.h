#pragma once

#include "core/game_state.h"
#include "core/input.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace sf2::platform {

enum class ControlScheme : uint8_t {
    Classic6Button = 0,
    Simple4Button
};

enum class DummyMode : uint8_t {
    Cpu = 0,
    Idle,
    AutoBlock,
    ControlP2,
    Count
};

struct InputState {
    SDL_Joystick* joystick = nullptr;
    ControlScheme scheme = ControlScheme::Classic6Button;
    DummyMode dummy_mode = DummyMode::Cpu;
    uint8_t cpu_difficulty = 3;

    bool prev_select = false;
    bool prev_start = false;
    bool prev_debug_combo = false;
    bool prev_up = false;
    bool prev_down = false;
    bool prev_left = false;
    bool prev_right = false;
    bool prev_confirm = false;
    bool prev_back = false;
};

struct PollResult {
    sf2::core::InputFrame p1_input = {};
    sf2::core::InputFrame p2_input = {};
    bool request_quit = false;
    bool request_reset = false;
    bool toggle_hitboxes = false;

    // Edge-triggered menu navigation
    bool menu_up = false;
    bool menu_down = false;
    bool menu_left = false;
    bool menu_right = false;
    bool menu_confirm = false;
    bool menu_back = false;
};

void input_init(InputState& input);
void input_shutdown(InputState& input);
PollResult input_poll(InputState& input, const sf2::core::GameState& state);

}  // namespace sf2::platform
