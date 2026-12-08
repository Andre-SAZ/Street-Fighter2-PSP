#include "core/fighter_def.h"
#include "core/game_state.h"
#include "core/simulation.h"
#include "platform/audio_sdl.h"
#include "platform/input_psp.h"
#include "platform/video_sdl.h"
#include "render/asset_manager.h"
#include "render/debug_renderer.h"
#include "render/menu_renderer.h"
#include "render/sprite_renderer.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace {

constexpr int kMaxFrameSkip = 4;

enum class Scene : uint8_t {
    Title = 0,
    CharSelect,
    Match
};

sf2::core::CharacterId wrap_char(sf2::core::CharacterId cur, int delta) {
    constexpr int count = static_cast<int>(sf2::core::CharacterId::Count);
    int idx = (static_cast<int>(cur) + delta) % count;
    if (idx < 0) idx += count;
    return static_cast<sf2::core::CharacterId>(idx);
}

}  // namespace

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    sf2::platform::VideoContext video;
    if (!sf2::platform::video_init(video, "SF2 Turbo PSP")) {
        return 1;
    }

    sf2::platform::AudioContext audio;
    sf2::platform::audio_init(audio);

    sf2::render::MatchAssets assets;
    bool has_sprites = false;

    sf2::platform::InputState input;
    sf2::platform::input_init(input);

    sf2::core::GameState state;
    sf2::core::sim_init(state);

    Scene scene = Scene::Title;
    int title_cursor = 0;
    bool turbo_speed = false;
    bool vs_cpu = true;
    sf2::core::CharacterId p1_char = sf2::core::CharacterId::Ryu;
    sf2::core::CharacterId p2_char = sf2::core::CharacterId::Ken;
    bool picking_p2 = false;
    bool show_hitboxes = false;
    uint32_t ui_frame = 0;

    auto start_match = [&]() {
        const sf2::core::FighterProfile& p1_prof = sf2::core::get_fighter_profile(p1_char);
        const sf2::core::FighterProfile& p2_prof = sf2::core::get_fighter_profile(p2_char);
        has_sprites = sf2::render::assets_load_match(
            assets,
            video.renderer,
            "assets/stages/dojo.png",
            p1_prof.sheet_path,
            p2_prof.sheet_path
        );
        input.dummy_mode = vs_cpu ? sf2::platform::DummyMode::Cpu : sf2::platform::DummyMode::Idle;
        sf2::core::sim_init_match(state, p1_char, p2_char, false);
        scene = Scene::Match;
    };

    const uint64_t perf_freq = SDL_GetPerformanceFrequency();
    uint64_t last_ticks = SDL_GetPerformanceCounter();
    uint64_t accumulator = 0;

    bool running = true;
    while (running) {
        const sf2::platform::PollResult poll = sf2::platform::input_poll(input, state);
        if (poll.request_quit) {
            running = false;
            continue;
        }

        const uint64_t now = SDL_GetPerformanceCounter();
        accumulator += (now - last_ticks);
        last_ticks = now;

        const uint64_t target_hz = (scene == Scene::Match && turbo_speed) ? 72u : 60u;
        const uint64_t step_ticks = perf_freq / target_hz;

        if (scene == Scene::Title) {
            if (poll.menu_up)   title_cursor = (title_cursor + 2) % 3;
            if (poll.menu_down) title_cursor = (title_cursor + 1) % 3;
            if (poll.menu_left || poll.menu_right) {
                if (title_cursor == 2) turbo_speed = !turbo_speed;
            }
            if (poll.menu_confirm) {
                if (title_cursor == 0) {
                    vs_cpu = true;
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                } else if (title_cursor == 1) {
                    vs_cpu = false;
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                } else {
                    turbo_speed = !turbo_speed;
                }
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_title_screen(video.renderer, ui_frame, title_cursor, turbo_speed);
            continue;
        }

        if (scene == Scene::CharSelect) {
            if (poll.menu_left) {
                if (!picking_p2) p1_char = wrap_char(p1_char, -1);
                else             p2_char = wrap_char(p2_char, -1);
            }
            if (poll.menu_right) {
                if (!picking_p2) p1_char = wrap_char(p1_char, 1);
                else             p2_char = wrap_char(p2_char, 1);
            }
            if (poll.menu_back) {
                if (picking_p2) picking_p2 = false;
                else            scene = Scene::Title;
            }
            if (poll.menu_confirm) {
                if (!picking_p2) {
                    picking_p2 = true;
                } else {
                    start_match();
                    accumulator = 0;
                    continue;
                }
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_char_select_screen(
                video.renderer, ui_frame, p1_char, p2_char, picking_p2, vs_cpu
            );
            continue;
        }

        // Scene::Match
        if (poll.toggle_hitboxes) {
            show_hitboxes = !show_hitboxes;
        }

        if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
            if (poll.request_reset) {
                // START returns to Character Select (unloads previous match textures on next load)
                picking_p2 = false;
                scene = Scene::CharSelect;
                accumulator = 0;
                continue;
            }
            if (poll.menu_confirm) {
                // X starts an instant rematch
                sf2::core::sim_init_match(state, p1_char, p2_char, false);
                accumulator = 0;
                continue;
            }
        } else if (poll.request_reset) {
            sf2::core::sim_init_match(state, p1_char, p2_char, false);
        }

        int steps = 0;
        while (accumulator >= step_ticks && steps < kMaxFrameSkip) {
            sf2::core::sim_step(state, poll.p1_input, poll.p2_input);
            sf2::platform::audio_play_events(audio, state.audio_events);
            accumulator -= step_ticks;
            ++steps;
        }
        if (steps == kMaxFrameSkip) {
            accumulator = 0;
        }

        if (has_sprites) {
            sf2::render::render_match_frame(
                video.renderer, assets, state, input.dummy_mode, show_hitboxes
            );
        } else {
            sf2::render::render_debug_frame(video.renderer, state, input.dummy_mode);
        }
    }

    sf2::platform::input_shutdown(input);
    sf2::render::assets_unload_match(assets);
    sf2::platform::audio_shutdown(audio);
    sf2::platform::video_shutdown(video);
    return 0;
}
