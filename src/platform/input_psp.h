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
    Idle = 0,
    AutoBlock,
    ControlP2,
    Count
};

struct InputState {
    SDL_Joystick* joystick = nullptr;
    ControlScheme scheme = ControlScheme::Classic6Button;
    DummyMode dummy_mode = DummyMode::Idle;

    bool prev_select = false;
    bool prev_start = false;
    bool prev_debug_combo = false;
};

struct PollResult {
    sf2::core::InputFrame p1_input = {};
    sf2::core::InputFrame p2_input = {};
    bool request_quit = false;
    bool request_reset = false;
    bool toggle_hitboxes = false;
};

void input_init(InputState& input);
void input_shutdown(InputState& input);
PollResult input_poll(InputState& input, const sf2::core::GameState& state);

}  // namespace sf2::platform
