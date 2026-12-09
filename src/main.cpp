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
#include "world_tour/world_tour.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace {

constexpr int kMaxFrameSkip = 4;

enum class Scene : uint8_t {
    Intro = 0,
    Title,
    Options,
    CharSelect,
    MapTravel,
    VsScreen,
    Match,
    WinQuote,
    Continue,
    Ending,
    WorldTour
};

int move_grid_cursor(int cur, int dcol, int drow) {
    int col = (cur % 6 + dcol + 6) % 6;
    int row = (cur / 6 + drow + 2) % 2;
    return row * 6 + col;
}

uint64_t get_sim_hz(bool turbo_mode, int turbo_stars) {
    if (!turbo_mode) return 60u;
    return static_cast<uint64_t>(60 + turbo_stars * 6);
}

// Builds authentic 12-stage SF2 Turbo Arcade ladder ending with the 4 Bosses:
// 8 World Warriors (excluding player) -> Balrog -> Vega -> Sagat -> M. Bison!
void build_arcade_ladder(int p1_grid_idx, int out_ladder[12], int& out_len) {
    constexpr int kWorldWarriors[8] = {0, 1, 2, 3, 6, 7, 8, 9};  // Ryu, Honda, Blanka, Guile, Ken, ChunLi, Zangief, Dhalsim
    constexpr int kFourBosses[4] = {4, 5, 10, 11};               // Balrog, Vega, Sagat, M. Bison
    out_len = 0;
    for (int g : kWorldWarriors) {
        if (g != p1_grid_idx) out_ladder[out_len++] = g;
    }
    for (int g : kFourBosses) {
        if (g != p1_grid_idx) out_ladder[out_len++] = g;
    }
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

    sf2::render::MenuAssets menu_assets;
    sf2::render::assets_load_menu(menu_assets, video.renderer);

    sf2::render::IntroPlayer intro_player;
    const bool has_snes_intro = sf2::render::intro_open(
        intro_player, video.renderer, "assets/ui/intro_snes.rle"
    );
    if (has_snes_intro) {
        sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Intro);
    }

    sf2::render::MatchAssets assets;
    bool has_sprites = false;

    sf2::platform::InputState input;
    sf2::platform::input_init(input);

    sf2::core::GameState state;
    sf2::core::sim_init(state);

    sf2::world_tour::WorldTourState wt;
    sf2::world_tour::wt_init(wt);

    Scene scene = Scene::Intro;
    uint32_t intro_frame = 0;
    int title_cursor = 0;      // 0=TURBO, 1=NORMAL, 2=VS BATTLE, 3=WORLD TOUR, 4=OPTION
    int options_cursor = 0;
    int turbo_stars = 3;       // 1..4 (SNES SF2 Turbo default: 3 stars!)
    bool turbo_mode = false;
    bool vs_cpu = true;
    bool arcade_mode = true;
    bool world_tour_spar = false;
    int arcade_stage = 1;
    int arcade_ladder[12] = {};
    int arcade_ladder_len = 11;
    uint32_t arcade_total_score = 0;

    int p1_grid = 0;
    int p2_grid = 6;
    sf2::core::CharacterId travel_from = sf2::core::CharacterId::Ryu;
    bool picking_p2 = false;
    bool show_hitboxes = false;

    uint32_t ui_frame = 0;
    uint32_t map_timer = 0;
    uint32_t vs_timer = 0;
    uint32_t continue_timer = 0;

    auto load_match_assets = [&](sf2::core::CharacterId p1_id, sf2::core::CharacterId p2_id) {
        const auto& p1_prof = sf2::core::get_fighter_profile(p1_id);
        const auto& p2_prof = sf2::core::get_fighter_profile(p2_id);
        // Use classic Dojo for World Tour sparring & Training; use opponent's country stage in Arcade!
        const char* stage = (world_tour_spar || !arcade_mode)
            ? "assets/stages/dojo.png"
            : p2_prof.stage_path;
        has_sprites = sf2::render::assets_load_match(
            assets, video.renderer, stage,
            p1_prof.sheet_path, p2_prof.sheet_path
        );
    };

    auto enter_vs_screen = [&]() {
        const auto p1_id = sf2::core::kSelectGridOrder[p1_grid];
        const auto p2_id = sf2::core::kSelectGridOrder[p2_grid];
        load_match_assets(p1_id, p2_id);
        vs_timer = 100;
        scene = Scene::VsScreen;
    };

    auto enter_map_travel = [&]() {
        map_timer = 95;
        scene = Scene::MapTravel;
    };

    auto start_match = [&]() {
        const auto p1_id = sf2::core::kSelectGridOrder[p1_grid];
        const auto p2_id = sf2::core::kSelectGridOrder[p2_grid];
        input.dummy_mode = vs_cpu ? sf2::platform::DummyMode::Cpu : sf2::platform::DummyMode::Idle;
        sf2::core::sim_init_match(state, p1_id, p2_id, false);
        state.score[0] = arcade_total_score;
        if (world_tour_spar) {
            sf2::world_tour::wt_apply_avatar_moveset(wt, state);
        }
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

        // 0. REAL SNES SF2 TURBO INTRO (streaming RLE + real SPC700 audio, fallback to procedural intro)
        if (scene == Scene::Intro) {
            bool finished = false;
            if (has_snes_intro) {
                if (poll.menu_confirm || poll.menu_back) {
                    sf2::platform::audio_play_menu_confirm(audio);
                    finished = true;
                } else {
                    if (!sf2::render::intro_step_and_render(intro_player, video.renderer)) {
                        finished = true;
                    }
                }
            } else {
                if (intro_frame == 42u) {
                    sf2::platform::audio_play_menu_confirm(audio);
                } else if (intro_frame == 110u) {
                    sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
                } else if (intro_frame == 180u) {
                    sf2::platform::audio_play_events(audio, sf2::core::kSfxHit);
                } else if (intro_frame == 395u) {
                    sf2::platform::audio_play_events(audio, sf2::core::kSfxSpecial);
                }
                if (poll.menu_confirm || poll.menu_back || intro_frame >= 480u) {
                    if (poll.menu_confirm || poll.menu_back) {
                        sf2::platform::audio_play_menu_confirm(audio);
                    }
                    finished = true;
                } else {
                    sf2::render::render_intro_screen(video.renderer, menu_assets, intro_frame);
                    ++intro_frame;
                }
            }

            accumulator = 0;
            if (finished) {
                sf2::render::intro_close(intro_player);
                sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
                scene = Scene::Title;
            }
            continue;
        }

        // 1. TITLE SCREEN
        if (scene == Scene::Title) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
            if (poll.menu_up)   { title_cursor = (title_cursor + 4) % 5; sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_down) { title_cursor = (title_cursor + 1) % 5; sf2::platform::audio_play_menu_blip(audio); }
            if (title_cursor == 0) {
                if (poll.menu_left && turbo_stars > 1)  { --turbo_stars; sf2::platform::audio_play_menu_blip(audio); }
                if (poll.menu_right && turbo_stars < 4) { ++turbo_stars; sf2::platform::audio_play_menu_blip(audio); }
            }
            if (poll.menu_confirm) {
                sf2::platform::audio_play_menu_confirm(audio);
                world_tour_spar = false;
                if (title_cursor == 0 || title_cursor == 1) {
                    turbo_mode = (title_cursor == 0);
                    vs_cpu = true;
                    arcade_mode = true;
                    arcade_stage = 1;
                    arcade_total_score = 0;
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                } else if (title_cursor == 2) {
                    turbo_mode = false;
                    vs_cpu = false;
                    arcade_mode = false;
                    arcade_stage = 0;
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                } else if (title_cursor == 3) {
                    scene = Scene::WorldTour;
                } else {
                    options_cursor = 0;
                    scene = Scene::Options;
                }
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_title_screen(video.renderer, menu_assets, ui_frame, title_cursor, turbo_stars);
            continue;
        }

        // 2. OPTION MODE
        if (scene == Scene::Options) {
            if (poll.menu_up)   options_cursor = (options_cursor + 4) % 5;
            if (poll.menu_down) options_cursor = (options_cursor + 1) % 5;
            if (poll.menu_left || poll.menu_right) {
                if (options_cursor == 0) {
                    if (poll.menu_left && turbo_stars > 1)  --turbo_stars;
                    if (poll.menu_right && turbo_stars < 4) ++turbo_stars;
                } else if (options_cursor == 1) {
                    if (poll.menu_left && input.cpu_difficulty > 1)  --input.cpu_difficulty;
                    if (poll.menu_right && input.cpu_difficulty < 7) ++input.cpu_difficulty;
                } else if (options_cursor == 2) {
                    input.scheme = (input.scheme == sf2::platform::ControlScheme::Classic6Button)
                        ? sf2::platform::ControlScheme::Simple4Button
                        : sf2::platform::ControlScheme::Classic6Button;
                } else if (options_cursor == 3) {
                    show_hitboxes = !show_hitboxes;
                }
            }
            if (poll.menu_back || (poll.menu_confirm && options_cursor == 4)) {
                scene = Scene::Title;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_options_screen(
                video.renderer, options_cursor, turbo_stars,
                input.cpu_difficulty, input.scheme, show_hitboxes
            );
            continue;
        }

        // 3. WORLD TOUR 2D HUB
        if (scene == Scene::WorldTour) {
            if (poll.menu_back) {
                scene = Scene::Title;
                accumulator = 0;
                continue;
            }
            const int spar_master = sf2::world_tour::wt_update(wt, poll);
            if (spar_master >= 0) {
                const auto& m = sf2::world_tour::wt_get_master(spar_master);
                p1_grid = 0;  // Avatar uses Ryu visual body + custom equipped MoveId slots!
                for (int i = 0; i < 12; ++i) {
                    if (sf2::core::kSelectGridOrder[i] == m.fighter) {
                        p2_grid = i;
                        break;
                    }
                }
                vs_cpu = true;
                arcade_mode = false;
                world_tour_spar = true;
                turbo_mode = false;
                enter_vs_screen();
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::world_tour::wt_render(video.renderer, wt, ui_frame);
            continue;
        }

        // 4. PLAYER SELECT (Classic 2x6 World Map)
        if (scene == Scene::CharSelect) {
            int& cur = picking_p2 ? p2_grid : p1_grid;
            if (poll.menu_left)  { cur = move_grid_cursor(cur, -1, 0); sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_right) { cur = move_grid_cursor(cur,  1, 0); sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_up)    { cur = move_grid_cursor(cur,  0, -1); sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_down)  { cur = move_grid_cursor(cur,  0,  1); sf2::platform::audio_play_menu_blip(audio); }

            if (poll.menu_back) {
                sf2::platform::audio_play_menu_blip(audio);
                if (picking_p2) picking_p2 = false;
                else            scene = Scene::Title;
            }
            if (poll.menu_confirm) {
                sf2::platform::audio_play_menu_confirm(audio);
                if (!picking_p2) {
                    if (arcade_mode) {
                        build_arcade_ladder(p1_grid, arcade_ladder, arcade_ladder_len);
                        arcade_stage = 1;
                        p2_grid = arcade_ladder[0];
                        travel_from = sf2::core::kSelectGridOrder[p1_grid];
                        enter_map_travel();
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

            accumulator = 0;
            ++ui_frame;
            sf2::render::render_char_select_screen(
                video.renderer, menu_assets, ui_frame, p1_grid, p2_grid, picking_p2, vs_cpu
            );
            continue;
        }

        // 5. WORLD MAP PLANE FLIGHT (Arcade between stages)
        if (scene == Scene::MapTravel) {
            if (map_timer > 0) --map_timer;
            if (map_timer == 0 || poll.menu_confirm) {
                enter_vs_screen();
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            const int pct = static_cast<int>(((95u - map_timer) * 100u) / 95u);
            sf2::render::render_map_travel_screen(
                video.renderer, menu_assets, ui_frame, travel_from,
                sf2::core::kSelectGridOrder[p2_grid], arcade_stage, pct
            );
            continue;
        }

        // 6. CLASSIC VS SCREEN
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
                video.renderer, menu_assets, ui_frame,
                p1_grid, p2_grid, arcade_stage, vs_cpu
            );
            continue;
        }

        // 7. POST-FIGHT WIN QUOTE SCREEN
        if (scene == Scene::WinQuote) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
            if (poll.menu_confirm) {
                if (world_tour_spar) {
                    if (state.rounds_won[0] >= 2) ++wt.victories;
                    world_tour_spar = false;
                    scene = Scene::WorldTour;
                } else if (arcade_mode) {
                    if (state.rounds_won[0] >= 2) {
                        arcade_total_score = state.score[0];
                        if (arcade_stage >= arcade_ladder_len) {
                            scene = Scene::Ending;
                        } else {
                            travel_from = sf2::core::kSelectGridOrder[p2_grid];
                            ++arcade_stage;
                            p2_grid = arcade_ladder[arcade_stage - 1];
                            enter_map_travel();
                        }
                    } else {
                        continue_timer = 9u * 60u + 59u;
                        scene = Scene::Continue;
                    }
                } else {
                    picking_p2 = false;
                    scene = Scene::CharSelect;
                }
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            const bool p1_won = (state.rounds_won[0] >= 2);
            const auto win_id = sf2::core::kSelectGridOrder[p1_won ? p1_grid : p2_grid];
            const auto lose_id = sf2::core::kSelectGridOrder[p1_won ? p2_grid : p1_grid];
            sf2::render::render_win_quote_screen(
                video.renderer, win_id, lose_id,
                state.score[p1_won ? 0 : 1], state.perfect_round,
                assets.fighters[p1_won ? 0 : 1]
            );
            continue;
        }

        // 8. CONTINUE? SCREEN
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
            sf2::render::render_continue_screen(
                video.renderer, ui_frame, static_cast<int>(continue_timer / 60u),
                sf2::core::kSelectGridOrder[p1_grid]
            );
            continue;
        }

        // 9. ARCADE ENDING & CREDITS
        if (scene == Scene::Ending) {
            if (poll.menu_confirm || poll.request_reset) {
                scene = Scene::Title;
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_ending_screen(
                video.renderer, ui_frame,
                sf2::core::kSelectGridOrder[p1_grid],
                arcade_total_score,
                assets.fighters[0]
            );
            continue;
        }

        // 10. ACTIVE MATCH (switch automatically to FightPinch when either fighter <= 25% HP!)
        const bool p1_pinch = (state.fighters[0].health > 0) && (state.fighters[0].health * 4 <= state.fighters[0].max_health);
        const bool p2_pinch = (state.fighters[1].health > 0) && (state.fighters[1].health * 4 <= state.fighters[1].max_health);
        if (state.round_phase == sf2::core::RoundPhase::Fight && (p1_pinch || p2_pinch)) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::FightPinch);
        } else {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Fight);
        }

        if (poll.toggle_hitboxes) {
            show_hitboxes = !show_hitboxes;
        }

        if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
            if (poll.menu_confirm || poll.request_reset) {
                scene = Scene::WinQuote;
                accumulator = 0;
                continue;
            }
        } else if (poll.request_reset) {
            if (world_tour_spar) {
                world_tour_spar = false;
                scene = Scene::WorldTour;
                accumulator = 0;
                continue;
            }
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
    sf2::render::intro_close(intro_player);
    sf2::render::assets_unload_menu(menu_assets);
    sf2::platform::audio_shutdown(audio);
    sf2::platform::video_shutdown(video);
    return 0;
}
