#include "platform/video_sdl.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace {

constexpr uint64_t kTargetFps = 60;
constexpr int kGroundY = 232;
constexpr int kMaxFrameSkip = 4;

struct HelloWorldState {
    uint32_t frame = 0;
    int p1_x = 120;
    int p2_x = 320;
    int p1_dir = 1;
};

void step_hello(HelloWorldState& st) {
    ++st.frame;
    st.p1_x += st.p1_dir * 2;
    if (st.p1_x >= 220) {
        st.p1_dir = -1;
    } else if (st.p1_x <= 80) {
        st.p1_dir = 1;
    }
}

void render_hello(SDL_Renderer* r, const HelloWorldState& st) {
    // Background
    SDL_SetRenderDrawColor(r, 18, 22, 36, 255);
    SDL_RenderClear(r);

    // Stage floor
    SDL_SetRenderDrawColor(r, 42, 48, 68, 255);
    SDL_Rect floor_rect{0, kGroundY, sf2::platform::kLogicalWidth, sf2::platform::kLogicalHeight - kGroundY};
    SDL_RenderFillRect(r, &floor_rect);

    SDL_SetRenderDrawColor(r, 110, 125, 160, 255);
    SDL_RenderDrawLine(r, 0, kGroundY, sf2::platform::kLogicalWidth, kGroundY);

    // Top HUD bars placeholder (P1 & P2 health bars)
    SDL_SetRenderDrawColor(r, 220, 185, 35, 255);
    SDL_Rect p1_bar{24, 18, 180, 14};
    SDL_Rect p2_bar{sf2::platform::kLogicalWidth - 24 - 180, 18, 180, 14};
    SDL_RenderFillRect(r, &p1_bar);
    SDL_RenderFillRect(r, &p2_bar);

    // Timer box placeholder
    SDL_SetRenderDrawColor(r, 235, 235, 245, 255);
    SDL_Rect timer_box{sf2::platform::kLogicalWidth / 2 - 18, 14, 36, 22};
    SDL_RenderDrawRect(r, &timer_box);

    // P1 placeholder box (hurtbox blue + pushbox yellow outline)
    SDL_Rect p1_hurt{st.p1_x, kGroundY - 88, 40, 88};
    SDL_SetRenderDrawColor(r, 50, 140, 245, 190);
    SDL_RenderFillRect(r, &p1_hurt);
    SDL_SetRenderDrawColor(r, 245, 220, 60, 255);
    SDL_RenderDrawRect(r, &p1_hurt);

    // P2 placeholder box
    SDL_Rect p2_hurt{st.p2_x, kGroundY - 88, 40, 88};
    SDL_SetRenderDrawColor(r, 225, 75, 85, 190);
    SDL_RenderFillRect(r, &p2_hurt);
    SDL_SetRenderDrawColor(r, 245, 220, 60, 255);
    SDL_RenderDrawRect(r, &p2_hurt);

    // 60 Hz heartbeat bar at bottom-left
    int pulse_w = static_cast<int>((st.frame % 60) * 2);
    SDL_SetRenderDrawColor(r, 80, 220, 130, 255);
    SDL_Rect pulse{16, sf2::platform::kLogicalHeight - 14, pulse_w, 6};
    SDL_RenderFillRect(r, &pulse);

    SDL_RenderPresent(r);
}

}  // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    sf2::platform::VideoContext video;
    if (!sf2::platform::video_init(video, "SF2 Turbo PSP - Hello World")) {
        return 1;
    }

    SDL_Joystick* joy = nullptr;
    if (SDL_NumJoysticks() > 0) {
        joy = SDL_JoystickOpen(0);
    }

    HelloWorldState state;
    bool running = true;

    const uint64_t perf_freq = SDL_GetPerformanceFrequency();
    const uint64_t step_ticks = perf_freq / kTargetFps;
    uint64_t last_ticks = SDL_GetPerformanceCounter();
    uint64_t accumulator = 0;

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) {
                running = false;
            }
        }

        const uint64_t now = SDL_GetPerformanceCounter();
        accumulator += (now - last_ticks);
        last_ticks = now;

        int steps = 0;
        while (accumulator >= step_ticks && steps < kMaxFrameSkip) {
            step_hello(state);
            accumulator -= step_ticks;
            ++steps;
        }
        if (steps == kMaxFrameSkip) {
            accumulator = 0;
        }

        render_hello(video.renderer, state);
    }

    if (joy) {
        SDL_JoystickClose(joy);
    }
    sf2::platform::video_shutdown(video);
    return 0;
}
