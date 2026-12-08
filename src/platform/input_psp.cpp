#include "platform/input_psp.h"

#include "ai/cpu_ai.h"
#include "core/move_table.h"

namespace sf2::platform {

namespace {

// Standard SDL2 PSP joystick button indices
constexpr int kPspBtnTriangle = 0;
constexpr int kPspBtnCircle   = 1;
constexpr int kPspBtnCross    = 2;
constexpr int kPspBtnSquare   = 3;
constexpr int kPspBtnLTrigger = 4;
constexpr int kPspBtnRTrigger = 5;
constexpr int kPspBtnDown     = 6;
constexpr int kPspBtnLeft     = 7;
constexpr int kPspBtnUp       = 8;
constexpr int kPspBtnRight    = 9;
constexpr int kPspBtnSelect   = 10;
constexpr int kPspBtnStart    = 11;

constexpr int16_t kAnalogDeadzone = 11000;

sf2::core::InputFrame make_autoblock_input(const sf2::core::GameState& state) {
    sf2::core::InputFrame out{};
    const sf2::core::FighterState& p1 = state.fighters[0];
    const sf2::core::FighterState& p2 = state.fighters[1];

    // Hold back relative to P2 facing
    if (p2.facing >= 0) {
        out.buttons |= sf2::core::kDirLeft;
    } else {
        out.buttons |= sf2::core::kDirRight;
    }

    // Crouch-block if P1 is doing a low attack
    if (p1.action == sf2::core::FighterAction::Attack) {
        const sf2::core::MoveDef& move = sf2::core::get_move_def(p1.current_move);
        if (move.hit_height == sf2::core::HitHeight::Low) {
            out.buttons |= sf2::core::kDirDown;
        }
    }

    return out;
}

}  // namespace

void input_init(InputState& input) {
    if (SDL_NumJoysticks() > 0) {
        input.joystick = SDL_JoystickOpen(0);
    }
    input.prev_select = false;
    input.prev_start = false;
    input.prev_debug_combo = false;
    input.prev_up = false;
    input.prev_down = false;
    input.prev_left = false;
    input.prev_right = false;
    input.prev_confirm = false;
    input.prev_back = false;
}

void input_shutdown(InputState& input) {
    if (input.joystick) {
        SDL_JoystickClose(input.joystick);
        input.joystick = nullptr;
    }
}

PollResult input_poll(InputState& input, const sf2::core::GameState& state) {
    PollResult result{};

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) {
            result.request_quit = true;
        }
    }

    SDL_JoystickUpdate();

    sf2::core::InputFrame pad{};
    bool select_now = false;
    bool start_now = false;
    bool debug_combo_now = false;

    if (input.joystick) {
        auto btn = [&](int idx) -> bool {
            return SDL_JoystickGetButton(input.joystick, idx) != 0;
        };

        // D-Pad
        if (btn(kPspBtnUp))    pad.buttons |= sf2::core::kDirUp;
        if (btn(kPspBtnDown))  pad.buttons |= sf2::core::kDirDown;
        if (btn(kPspBtnLeft))  pad.buttons |= sf2::core::kDirLeft;
        if (btn(kPspBtnRight)) pad.buttons |= sf2::core::kDirRight;

        // Analog nub fallback
        const int16_t ax = SDL_JoystickGetAxis(input.joystick, 0);
        const int16_t ay = SDL_JoystickGetAxis(input.joystick, 1);
        if (ax < -kAnalogDeadzone) pad.buttons |= sf2::core::kDirLeft;
        if (ax >  kAnalogDeadzone) pad.buttons |= sf2::core::kDirRight;
        if (ay < -kAnalogDeadzone) pad.buttons |= sf2::core::kDirUp;
        if (ay >  kAnalogDeadzone) pad.buttons |= sf2::core::kDirDown;

        // Attack buttons (remappable 6-button classic vs 4-button simplified)
        if (input.scheme == ControlScheme::Classic6Button) {
            if (btn(kPspBtnSquare))   pad.buttons |= sf2::core::kBtnLP;
            if (btn(kPspBtnTriangle)) pad.buttons |= sf2::core::kBtnMP;
            if (btn(kPspBtnRTrigger)) pad.buttons |= sf2::core::kBtnHP;
            if (btn(kPspBtnCross))    pad.buttons |= sf2::core::kBtnLK;
            if (btn(kPspBtnCircle))   pad.buttons |= sf2::core::kBtnMK;
            if (btn(kPspBtnLTrigger)) pad.buttons |= sf2::core::kBtnHK;
        } else {
            if (btn(kPspBtnSquare))   pad.buttons |= sf2::core::kBtnLP;
            if (btn(kPspBtnTriangle)) pad.buttons |= sf2::core::kBtnHP;
            if (btn(kPspBtnCross))    pad.buttons |= sf2::core::kBtnLK;
            if (btn(kPspBtnCircle))   pad.buttons |= sf2::core::kBtnHK;
        }

        select_now = btn(kPspBtnSelect);
        start_now = btn(kPspBtnStart);
        debug_combo_now = btn(kPspBtnLTrigger) && btn(kPspBtnRTrigger);
    }

    // Keyboard fallback (useful on desktop/PPSSPP keyboard)
    const Uint8* keys = SDL_GetKeyboardState(nullptr);
    if (keys) {
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP])    pad.buttons |= sf2::core::kDirUp;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN])  pad.buttons |= sf2::core::kDirDown;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT])  pad.buttons |= sf2::core::kDirLeft;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) pad.buttons |= sf2::core::kDirRight;
        if (keys[SDL_SCANCODE_U] || keys[SDL_SCANCODE_Z])     pad.buttons |= sf2::core::kBtnLP;
        if (keys[SDL_SCANCODE_I] || keys[SDL_SCANCODE_X])     pad.buttons |= sf2::core::kBtnMP;
        if (keys[SDL_SCANCODE_O])                             pad.buttons |= sf2::core::kBtnHP;
        if (keys[SDL_SCANCODE_J] || keys[SDL_SCANCODE_C])     pad.buttons |= sf2::core::kBtnLK;
        if (keys[SDL_SCANCODE_K] || keys[SDL_SCANCODE_V])     pad.buttons |= sf2::core::kBtnMK;
        if (keys[SDL_SCANCODE_L])                             pad.buttons |= sf2::core::kBtnHK;
        if (keys[SDL_SCANCODE_TAB])                           select_now = true;
        if (keys[SDL_SCANCODE_RETURN])                        start_now = true;
        if (keys[SDL_SCANCODE_F1])                            debug_combo_now = true;
        if (keys[SDL_SCANCODE_ESCAPE])                        result.request_quit = true;
    }

    // START + SELECT exits cleanly
    if (start_now && select_now) {
        result.request_quit = true;
    } else {
        // SELECT cycles P2 dummy/control mode
        if (select_now && !input.prev_select) {
            const uint8_t next = static_cast<uint8_t>(
                (static_cast<uint8_t>(input.dummy_mode) + 1) %
                static_cast<uint8_t>(DummyMode::Count)
            );
            input.dummy_mode = static_cast<DummyMode>(next);
        }
        // START resets the round
        if (start_now && !input.prev_start) {
            result.request_reset = true;
        }
    }

    if (debug_combo_now && !input.prev_debug_combo) {
        result.toggle_hitboxes = true;
    }

    // Menu edge triggers (D-Pad / arrows, Cross/Start = confirm, Circle = back)
    const bool up_now = pad.has(sf2::core::kDirUp);
    const bool down_now = pad.has(sf2::core::kDirDown);
    const bool left_now = pad.has(sf2::core::kDirLeft);
    const bool right_now = pad.has(sf2::core::kDirRight);
    const bool confirm_now = pad.has(sf2::core::kBtnLK) || start_now;
    const bool back_now = pad.has(sf2::core::kBtnMK);

    result.menu_up = up_now && !input.prev_up;
    result.menu_down = down_now && !input.prev_down;
    result.menu_left = left_now && !input.prev_left;
    result.menu_right = right_now && !input.prev_right;
    result.menu_confirm = confirm_now && !input.prev_confirm;
    result.menu_back = back_now && !input.prev_back;

    input.prev_select = select_now;
    input.prev_start = start_now;
    input.prev_debug_combo = debug_combo_now;
    input.prev_up = up_now;
    input.prev_down = down_now;
    input.prev_left = left_now;
    input.prev_right = right_now;
    input.prev_confirm = confirm_now;
    input.prev_back = back_now;

    switch (input.dummy_mode) {
        case DummyMode::Cpu:
            result.p1_input = pad;
            result.p2_input = sf2::ai::cpu_ai_decide(state, 1, input.cpu_difficulty);
            break;
        case DummyMode::Idle:
            result.p1_input = pad;
            result.p2_input = sf2::core::InputFrame{};
            break;
        case DummyMode::AutoBlock:
            result.p1_input = pad;
            result.p2_input = make_autoblock_input(state);
            break;
        case DummyMode::ControlP2:
            result.p1_input = sf2::core::InputFrame{};
            result.p2_input = pad;
            break;
        default:
            result.p1_input = pad;
            break;
    }

    return result;
}

}  // namespace sf2::platform
