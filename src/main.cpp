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
    Options,
    CharSelect,
    VsScreen,
    Match,
    Continue
};

int move_grid_cursor(int cur, int dcol, int drow) {
    int col = (cur % 6 + dcol + 6) % 6;
    int row = (cur / 6 + drow + 2) % 2;
    return row * 6 + col;
}

uint64_t get_sim_hz(bool turbo_mode, int turbo_stars) {
    if (!turbo_mode) return 60u;
    // Authentic SF2 Turbo star speeds: 1★=66Hz, 2★=72Hz, 3★=78Hz, 4★=84Hz
    return static_cast<uint64_t>(60 + turbo_stars * 6);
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
    int title_cursor = 0;      // 0=NORMAL, 1=TURBO, 2=VS BATTLE, 3=OPTION
    int options_cursor = 0;
    int turbo_stars = 2;       // 1..4 stars
    bool turbo_mode = false;
    bool vs_cpu = true;
    bool arcade_mode = true;
    int arcade_stage = 1;

    int p1_grid = 0;           // Ryu
    int p2_grid = 6;           // Ken
    int loaded_preview_p1 = -1;
    int loaded_preview_p2 = -1;
    bool picking_p2 = false;
    bool show_hitboxes = false;

    uint32_t ui_frame = 0;
    uint32_t vs_timer = 0;
    uint32_t continue_timer = 0;

    auto sync_char_select_previews = [&]() {
        if (loaded_preview_p1 != p1_grid) {
            const auto cid = sf2::core::kSelectGridOrder[p1_grid];
            sf2::render::assets_load_fighter_slot(
                assets, video.renderer, 0, sf2::core::get_fighter_profile(cid).sheet_path
            );
            loaded_preview_p1 = p1_grid;
        }
        if (loaded_preview_p2 != p2_grid) {
            const auto cid = sf2::core::kSelectGridOrder[p2_grid];
            sf2::render::assets_load_fighter_slot(
                assets, video.renderer, 1, sf2::core::get_fighter_profile(cid).sheet_path
            );
            loaded_preview_p2 = p2_grid;
        }
    };

    auto enter_vs_screen = [&]() {
        const auto p1_id = sf2::core::kSelectGridOrder[p1_grid];
        const auto p2_id = sf2::core::kSelectGridOrder[p2_grid];
        const auto& p1_prof = sf2::core::get_fighter_profile(p1_id);
        const auto& p2_prof = sf2::core::get_fighter_profile(p2_id);
        has_sprites = sf2::render::assets_load_match(
            assets, video.renderer, "assets/stages/dojo.png",
            p1_prof.sheet_path, p2_prof.sheet_path
        );
        loaded_preview_p1 = p1_grid;
        loaded_preview_p2 = p2_grid;
        vs_timer = 110;
        scene = Scene::VsScreen;
    };

    auto start_match = [&]() {
        const auto p1_id = sf2::core::kSelectGridOrder[p1_grid];
        const auto p2_id = sf2::core::kSelectGridOrder[p2_grid];
        input.dummy_mode = vs_cpu ? sf2::platform::DummyMode::Cpu : sf2::platform::DummyMode::Idle;
        sf2::core::sim_init_match(state, p1_id, p2_id, false);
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

        // 1. TITLE SCREEN
        if (scene == Scene::Title) {
            if (poll.menu_up)   title_cursor = (title_cursor + 3) % 4;
            if (poll.menu_down) title_cursor = (title_cursor + 1) % 4;
            if (title_cursor == 1) {
                if (poll.menu_left && turbo_stars > 1)  --turbo_stars;
                if (poll.menu_right && turbo_stars < 4) ++turbo_stars;
            }
            if (poll.menu_confirm) {
                if (title_cursor == 0 || title_cursor == 1) {
                    turbo_mode = (title_cursor == 1);
                    vs_cpu = true;
                    arcade_mode = true;
                    arcade_stage = 1;
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                } else if (title_cursor == 2) {
                    turbo_mode = false;
                    vs_cpu = false;
                    arcade_mode = false;
                    arcade_stage = 0;
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                } else {
                    options_cursor = 0;
                    scene = Scene::Options;
                }
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_title_screen(video.renderer, ui_frame, title_cursor, turbo_stars);
            continue;
        }

        // 2. OPTION MODE
        if (scene == Scene::Options) {
            if (poll.menu_up)   options_cursor = (options_cursor + 3) % 4;
            if (poll.menu_down) options_cursor = (options_cursor + 1) % 4;
            if (poll.menu_left || poll.menu_right) {
                if (options_cursor == 0) {
                    if (poll.menu_left && turbo_stars > 1)  --turbo_stars;
                    if (poll.menu_right && turbo_stars < 4) ++turbo_stars;
                } else if (options_cursor == 1) {
                    input.scheme = (input.scheme == sf2::platform::ControlScheme::Classic6Button)
                        ? sf2::platform::ControlScheme::Simple4Button
                        : sf2::platform::ControlScheme::Classic6Button;
                } else if (options_cursor == 2) {
                    show_hitboxes = !show_hitboxes;
                }
            }
            if (poll.menu_back || (poll.menu_confirm && options_cursor == 3)) {
                scene = Scene::Title;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_options_screen(
                video.renderer, options_cursor, turbo_stars, input.scheme, show_hitboxes
            );
            continue;
        }

        // 3. PLAYER SELECT (Classic 2x6 World Map)
        if (scene == Scene::CharSelect) {
            int& cur = picking_p2 ? p2_grid : p1_grid;
            if (poll.menu_left)  cur = move_grid_cursor(cur, -1, 0);
            if (poll.menu_right) cur = move_grid_cursor(cur,  1, 0);
            if (poll.menu_up)    cur = move_grid_cursor(cur,  0, -1);
            if (poll.menu_down)  cur = move_grid_cursor(cur,  0,  1);

            if (poll.menu_back) {
                if (picking_p2) picking_p2 = false;
                else            scene = Scene::Title;
            }
            if (poll.menu_confirm) {
                if (!picking_p2) {
                    if (arcade_mode) {
                        // Arcade: automatically pick first opponent != P1
                        p2_grid = (p1_grid + 1) % 12;
                        arcade_stage = 1;
                        enter_vs_screen();
                        accumulator = 0;
                        continue;
                    }
                    picking_p2 = true;
                } else {
                    enter_vs_screen();
                    accumulator = 0;
                    continue;
                }
            }

            sync_char_select_previews();
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_char_select_screen(
                video.renderer, ui_frame, p1_grid, p2_grid, picking_p2, vs_cpu,
                assets.fighters[0], assets.fighters[1]
            );
            continue;
        }

        // 4. CLASSIC VS SCREEN
        if (scene == Scene::VsScreen) {
            if (vs_timer > 0) --vs_timer;
            if (vs_timer == 0 || poll.menu_confirm) {
                start_match();
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_vs_screen(
                video.renderer, ui_frame,
                sf2::core::kSelectGridOrder[p1_grid],
                sf2::core::kSelectGridOrder[p2_grid],
                arcade_stage, vs_cpu,
                assets.fighters[0], assets.fighters[1]
            );
            continue;
        }

        // 5. CONTINUE? SCREEN (Arcade loss)
        if (scene == Scene::Continue) {
            if (continue_timer > 0) --continue_timer;
            if (poll.menu_confirm) {
                enter_vs_screen();
                accumulator = 0;
                continue;
            }
            if (continue_timer == 0 || poll.menu_back) {
                scene = Scene::Title;
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            const int sec = static_cast<int>(continue_timer / 60u);
            sf2::render::render_continue_screen(
                video.renderer, ui_frame, sec, sf2::core::kSelectGridOrder[p1_grid]
            );
            continue;
        }

        // 6. ACTIVE MATCH
        if (poll.toggle_hitboxes) {
            show_hitboxes = !show_hitboxes;
        }

        if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
            if (poll.request_reset) {
                picking_p2 = false;
                scene = Scene::CharSelect;
                accumulator = 0;
                continue;
            }
            if (poll.menu_confirm) {
                if (arcade_mode) {
                    if (state.rounds_won[0] >= 2) {
                        // Advance to next opponent in 12-fighter World Warrior ladder!
                        ++arcade_stage;
                        p2_grid = (p2_grid + 1) % 12;
                        if (p2_grid == p1_grid) p2_grid = (p2_grid + 1) % 12;
                        enter_vs_screen();
                    } else {
                        continue_timer = 9u * 60u + 59u;
                        scene = Scene::Continue;
                    }
                } else {
                    start_match();
                }
                accumulator = 0;
                continue;
            }
        } else if (poll.request_reset) {
            start_match();
        }

        const uint64_t step_ticks = perf_freq / get_sim_hz(turbo_mode, turbo_stars);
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
