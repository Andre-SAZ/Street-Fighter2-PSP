#include "core/game_state.h"
#include "core/simulation.h"
#include "platform/input_psp.h"
#include "platform/video_sdl.h"
#include "render/debug_renderer.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace {

constexpr uint64_t kTargetFps = 60;
constexpr int kMaxFrameSkip = 4;

}  // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    sf2::platform::VideoContext video;
    if (!sf2::platform::video_init(video, "SF2 Turbo PSP - Footsies MVP")) {
        return 1;
    }

    sf2::platform::InputState input;
    sf2::platform::input_init(input);

    sf2::core::GameState state;
    sf2::core::sim_init(state);

    const uint64_t perf_freq = SDL_GetPerformanceFrequency();
    const uint64_t step_ticks = perf_freq / kTargetFps;
    uint64_t last_ticks = SDL_GetPerformanceCounter();
    uint64_t accumulator = 0;

    bool running = true;
    while (running) {
        const sf2::platform::PollResult poll = sf2::platform::input_poll(input, state);
        if (poll.request_quit) {
            running = false;
            continue;
        }
        if (poll.request_reset) {
            sf2::core::sim_init(state);
        }

        const uint64_t now = SDL_GetPerformanceCounter();
        accumulator += (now - last_ticks);
        last_ticks = now;

        int steps = 0;
        while (accumulator >= step_ticks && steps < kMaxFrameSkip) {
            sf2::core::sim_step(state, poll.p1_input, poll.p2_input);
            accumulator -= step_ticks;
            ++steps;
        }
        if (steps == kMaxFrameSkip) {
            accumulator = 0;
        }

        sf2::render::render_debug_frame(video.renderer, state, input.dummy_mode);
    }

    sf2::platform::input_shutdown(input);
    sf2::platform::video_shutdown(video);
    return 0;
}
