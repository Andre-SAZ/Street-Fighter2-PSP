#include "core/fighter_def.h"
#include "core/fixed.h"
#include "core/game_state.h"
#include "core/simulation.h"
#include "platform/audio_sdl.h"
#include "platform/input_psp.h"
#include "platform/video_sdl.h"
#include "render/asset_manager.h"
#include "render/debug_renderer.h"
#include "render/menu_renderer.h"
#include "render/sprite_renderer.h"
#include "scene/scene_manager.h"
#include "world/world_state.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace {

constexpr int kMaxFrameSkip = 4;

enum class MenuSubScene : uint8_t {
    Intro = 0,
    Title,
    Options,
    CharSelect,
    VsSetup,
    MapTravel,
    VsScreen,
    BonusStage,
    WinQuote,
    Continue,
    Ending
};

int move_grid_cursor(int cur, int dcol, int drow) {
    int col = (cur % 6 + dcol + 6) % 6;
    int row = (cur / 6 + drow + 2) % 2;
    return row * 6 + col;
}

uint64_t get_sim_hz(bool turbo_mode, int turbo_stars) {
    if (!turbo_mode) return 60u;
    return static_cast<uint64_t>(60 + turbo_stars * 4);
}

// Authentic 12-stage SF2 Turbo Arcade ladder ending with the 4 Shadaloo Bosses:
// 8 World Warriors (excluding player) -> Balrog -> Vega -> Sagat -> M. Bison!
void build_arcade_ladder(int p1_grid_idx, int out_ladder[12], int& out_len) {
    constexpr int kWorldWarriors[8] = {0, 1, 2, 3, 6, 7, 8, 9};
    constexpr int kFourBosses[4] = {4, 5, 10, 11};
    out_len = 0;
    for (int g : kWorldWarriors) {
        if (g != p1_grid_idx) out_ladder[out_len++] = g;
    }
    for (int g : kFourBosses) {
        if (g != p1_grid_idx) out_ladder[out_len++] = g;
    }
}

bool rect_overlaps(const sf2::core::Rect& a, const sf2::core::Rect& b) {
    return (a.x < b.x + b.w) && (a.x + a.w > b.x) &&
           (a.y < b.y + b.h) && (a.y + a.h > b.y);
}

int16_t apply_handicap_hp(int16_t base_hp, int stars) {
    // 0..7 stars (default 4 = 100%): scales defense/vitality from 70% to 130%
    const int pct = 70 + stars * 10;
    return static_cast<int16_t>((static_cast<int>(base_hp) * pct) / 100);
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

    sf2::world::WorldState world_state;
    sf2::world::world_init(world_state, true);
    sf2::world::WorldAssets world_assets;

    sf2::scene::SceneId app_scene = sf2::scene::SceneId::MAIN_MENU;
    MenuSubScene scene = MenuSubScene::Intro;
    sf2::scene::FightRequest active_fight = {};
    uint32_t intro_frame = 0;

    // Authentic 2-level SNES Title Screen state
    int title_cursor = 0;      // 0=TURBO, 1=NORMAL, 2=OPTION, 3=WORLD TOUR
    bool title_in_submenu = false;
    int title_sub_cursor = 0;  // 0=GAME START, 1=V.S. BATTLE

    // Option Mode state
    int options_cursor = 0;
    int turbo_stars = 3;       // 1..10 (SNES default: 3 stars; up to 10 stars!)
    bool time_limit_on = true;
    int bgm_test_idx = 1;
    int se_test_idx = 0;

    bool turbo_mode = true;
    bool vs_cpu = true;
    bool arcade_mode = true;
    bool world_tour_spar = false;
    int arcade_stage = 1;
    int arcade_ladder[12] = {};
    int arcade_ladder_len = 11;
    uint32_t arcade_total_score = 0;

    int p1_grid = 0;
    int p2_grid = 6;
    bool p1_alt_pal = false;
    bool p2_alt_pal = false;
    int vs_setup_cursor = 2;   // 0=1P Handicap, 1=2P Handicap, 2=Stage Select
    int p1_handicap = 4;
    int p2_handicap = 4;
    int vs_stage_grid = 0;

    sf2::core::CharacterId travel_from = sf2::core::CharacterId::Ryu;
    bool picking_p2 = false;
    bool show_hitboxes = false;

    int pending_bonus_kind = 0;  // 0=none, 1=Car (after stg 3), 2=Barrels (stg 6), 3=Drums (stg 9)
    sf2::render::BonusStageView bonus_view = {};
    uint32_t bonus_rng = 0x5F2759DFu;

    uint32_t ui_frame = 0;
    uint32_t map_timer = 0;
    uint32_t vs_timer = 0;
    uint32_t ending_frame = 0;
    uint32_t continue_timer = 0;

    uint8_t saved_option_cpu_diff = input.cpu_difficulty;

    auto return_from_fight_to_world = [&]() {
        // Strict 32 MB RAM budget: free 512x512 fighter & stage textures before reloading map!
        sf2::render::assets_unload_match(assets);
        has_sprites = false;
        sf2::world::world_load_assets(world_assets, video.renderer);
        const auto& dinfo = sf2::world::district_get_info(world_state.data.map_id);
        sf2::platform::audio_set_stage_bgm(audio, dinfo.bgm_char);
        input.cpu_difficulty = saved_option_cpu_diff;
        world_tour_spar = false;
        app_scene = sf2::scene::SceneId::WORLD_EXPLORE;
    };

    auto load_match_assets = [&](
        sf2::core::CharacterId p1_id,
        sf2::core::CharacterId p2_id,
        const char* custom_stage = nullptr,
        sf2::render::FighterPaletteTint p1_tint = {}
    ) {
        const auto& p1_prof = sf2::core::get_fighter_profile(p1_id);
        const auto& p2_prof = sf2::core::get_fighter_profile(p2_id);

        bool use_p1_alt = p1_alt_pal;
        bool use_p2_alt = p2_alt_pal;
        if (!p1_tint.enabled && p1_id == p2_id && use_p1_alt == use_p2_alt) {
            use_p2_alt = !use_p1_alt;
        }

        const char* stage = custom_stage
            ? custom_stage
            : (world_tour_spar
                ? p2_prof.stage_path
                : (arcade_mode
                    ? p2_prof.stage_path
                    : sf2::core::get_fighter_profile(sf2::core::kSelectGridOrder[vs_stage_grid % 12]).stage_path));

        has_sprites = sf2::render::assets_load_match(
            assets, video.renderer, stage,
            use_p1_alt ? p1_prof.sheet_p2_path : p1_prof.sheet_path,
            use_p2_alt ? p2_prof.sheet_p2_path : p2_prof.sheet_path,
            p1_tint
        );
        if (!assets.stage && stage != p2_prof.stage_path) {
            has_sprites = sf2::render::assets_load_match(
                assets, video.renderer, p2_prof.stage_path,
                use_p1_alt ? p1_prof.sheet_p2_path : p1_prof.sheet_path,
                use_p2_alt ? p2_prof.sheet_p2_path : p2_prof.sheet_path,
                p1_tint
            );
        }
    };

    auto enter_vs_screen = [&]() {
        const auto p1_id = sf2::core::kSelectGridOrder[p1_grid];
        const auto p2_id = sf2::core::kSelectGridOrder[p2_grid];
        load_match_assets(p1_id, p2_id);
        sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Vs);
        vs_timer = 130;
        app_scene = sf2::scene::SceneId::MAIN_MENU;
        scene = MenuSubScene::VsScreen;
    };

    auto enter_map_travel = [&]() {
        sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
        map_timer = 95;
        app_scene = sf2::scene::SceneId::MAIN_MENU;
        scene = MenuSubScene::MapTravel;
    };

    auto start_match = [&]() {
        const auto p1_id = world_tour_spar ? active_fight.p1_char : sf2::core::kSelectGridOrder[p1_grid];
        const auto p2_id = world_tour_spar ? active_fight.p2_char : sf2::core::kSelectGridOrder[p2_grid];
        input.dummy_mode = vs_cpu ? sf2::platform::DummyMode::Cpu : sf2::platform::DummyMode::ControlP2;
        sf2::core::sim_init_match(state, p1_id, p2_id, false);
        state.score[0] = arcade_total_score;
        if (!arcade_mode && !world_tour_spar) {
            state.fighters[0].max_health = apply_handicap_hp(state.fighters[0].max_health, p1_handicap);
            state.fighters[0].health = state.fighters[0].max_health;
            state.fighters[1].max_health = apply_handicap_hp(state.fighters[1].max_health, p2_handicap);
            state.fighters[1].health = state.fighters[1].max_health;
        }
        if (world_tour_spar && active_fight.use_custom_avatar) {
            sf2::world::avatar_apply_to_match(world_state.data.avatar, state, 0);
            assets.p1_hud_name = world_state.data.avatar.name[0] ? world_state.data.avatar.name : "AVATAR";
        }
        app_scene = sf2::scene::SceneId::FIGHT_1V1;
    };

    auto start_world_tour_fight = [&](const sf2::scene::FightRequest& req) {
        active_fight = req;
        saved_option_cpu_diff = input.cpu_difficulty;
        input.cpu_difficulty = req.cpu_difficulty;
        world_tour_spar = true;
        vs_cpu = true;
        arcade_mode = false;
        turbo_mode = false;
        p1_alt_pal = false;
        p2_alt_pal = false;

        for (int i = 0; i < 12; ++i) {
            if (sf2::core::kSelectGridOrder[i] == req.p1_char) p1_grid = i;
            if (sf2::core::kSelectGridOrder[i] == req.p2_char) p2_grid = i;
        }

        // Strict 32 MB RAM budget: unload overworld textures BEFORE loading 1v1 match textures!
        sf2::world::world_unload_assets(world_assets);

        sf2::render::FighterPaletteTint tint{};
        if (req.use_custom_avatar && req.avatar_palette_id > 0) {
            const auto& pal = sf2::world::avatar_get_palette(req.avatar_palette_id);
            tint.enabled = true;
            tint.cloth_r = pal.cloth_r;
            tint.cloth_g = pal.cloth_g;
            tint.cloth_b = pal.cloth_b;
        }
        load_match_assets(req.p1_char, req.p2_char, req.stage_path, tint);
        start_match();
    };

    auto start_bonus_stage = [&](int kind) {
        const auto p1_id = sf2::core::kSelectGridOrder[p1_grid];
        const char* bstage = (kind == 1)
            ? "assets/stages/bonus_car.png"
            : ((kind == 2) ? "assets/stages/zangief.png" : "assets/stages/ken.png");
        load_match_assets(p1_id, p1_id, bstage);
        if (!assets.stage) {
            load_match_assets(p1_id, p1_id, "assets/stages/ken.png");
        }
        sf2::core::sim_init_match(state, p1_id, p1_id, true);
        state.score[0] = arcade_total_score;
        state.fighters[0].x = sf2::core::to_fixed(220);
        state.fighters[0].facing = 1;
        // Park dummy P2 far outside stage bounds so P1 moves & attacks freely
        state.fighters[1].x = sf2::core::to_fixed(1200);
        state.fighters[1].health = 9999;
        state.fighters[1].max_health = 9999;

        bonus_view = sf2::render::BonusStageView{};
        bonus_view.kind = kind;
        bonus_view.timer_frames = 40 * 60;
        bonus_view.car_x = 410;
        bonus_view.max_targets = (kind == 1) ? 16 : ((kind == 2) ? 20 : 16);
        bonus_view.targets_left = bonus_view.max_targets;
        sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Bonus);
        app_scene = sf2::scene::SceneId::MAIN_MENU;
        scene = MenuSubScene::BonusStage;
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

        // WORLD TOUR 2D SCENES (WORLD_CREATE, WORLD_EXPLORE, WORLD_DIALOG, WORLD_CUSTOMIZE, WORLD_TRAVEL)
        if (app_scene == sf2::scene::SceneId::WORLD_CREATE ||
            app_scene == sf2::scene::SceneId::WORLD_EXPLORE ||
            app_scene == sf2::scene::SceneId::WORLD_DIALOG ||
            app_scene == sf2::scene::SceneId::WORLD_CUSTOMIZE ||
            app_scene == sf2::scene::SceneId::WORLD_TRAVEL) {
            if (app_scene == sf2::scene::SceneId::WORLD_EXPLORE ||
                app_scene == sf2::scene::SceneId::WORLD_DIALOG) {
                const auto& dinfo = sf2::world::district_get_info(world_state.data.map_id);
                sf2::platform::audio_set_stage_bgm(audio, dinfo.bgm_char);
            } else {
                sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
            }
            if (!world_assets.loaded) {
                sf2::world::world_load_assets(world_assets, video.renderer);
            }

            sf2::scene::FightRequest req{};
            bool play_blip = false;
            bool play_confirm = false;
            const sf2::scene::SceneId next = sf2::world::world_update(
                world_state, app_scene, poll, req, play_blip, play_confirm
            );
            if (play_blip)    sf2::platform::audio_play_menu_blip(audio);
            if (play_confirm) sf2::platform::audio_play_menu_confirm(audio);

            accumulator = 0;
            if (next == sf2::scene::SceneId::MAIN_MENU) {
                sf2::world::world_unload_assets(world_assets);
                title_in_submenu = false;
                app_scene = sf2::scene::SceneId::MAIN_MENU;
                scene = MenuSubScene::Title;
                continue;
            }
            if (next == sf2::scene::SceneId::FIGHT_1V1) {
                start_world_tour_fight(req);
                continue;
            }

            app_scene = next;
            ++ui_frame;
            sf2::world::world_render(video.renderer, world_assets, menu_assets, world_state, app_scene, ui_frame);
            continue;
        }

        // 0. REAL SNES SF2 TURBO INTRO
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::Intro) {
            bool finished = false;
            if (has_snes_intro) {
                if (poll.menu_confirm || poll.menu_back) {
                    sf2::platform::audio_play_menu_confirm(audio);
                    finished = true;
                } else if (!sf2::render::intro_step_and_render(intro_player, video.renderer)) {
                    finished = true;
                }
            } else {
                if (poll.menu_confirm || poll.menu_back || intro_frame >= 300u) {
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
                title_in_submenu = false;
                scene = MenuSubScene::Title;
            }
            continue;
        }

        // 1. AUTHENTIC 2-LEVEL SNES TITLE SCREEN (TURBO / NORMAL / OPTION -> GAME START / V.S. BATTLE)
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::Title) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
            if (!title_in_submenu) {
                if (poll.menu_up)   { title_cursor = (title_cursor + 3) % 4; sf2::platform::audio_play_menu_blip(audio); }
                if (poll.menu_down) { title_cursor = (title_cursor + 1) % 4; sf2::platform::audio_play_menu_blip(audio); }
                if (title_cursor == 0) {
                    if (poll.menu_left && turbo_stars > 1)   { --turbo_stars; sf2::platform::audio_play_menu_blip(audio); }
                    if (poll.menu_right && turbo_stars < 10) { ++turbo_stars; sf2::platform::audio_play_menu_blip(audio); }
                }
                if (poll.menu_confirm) {
                    sf2::platform::audio_play_menu_confirm(audio);
                    world_tour_spar = false;
                    if (title_cursor == 0 || title_cursor == 1) {
                        turbo_mode = (title_cursor == 0);
                        title_sub_cursor = 0;
                        title_in_submenu = true;
                    } else if (title_cursor == 2) {
                        options_cursor = 0;
                        scene = MenuSubScene::Options;
                    } else {
                        sf2::render::assets_unload_match(assets);
                        has_sprites = false;
                        sf2::world::world_load_assets(world_assets, video.renderer);
                        if (world_state.data.avatar_created == 0) {
                            world_state.create_cursor = 0;
                            world_state.create_editing_name = false;
                            app_scene = sf2::scene::SceneId::WORLD_CREATE;
                        } else {
                            app_scene = sf2::scene::SceneId::WORLD_EXPLORE;
                        }
                    }
                }
            } else {
                if (poll.menu_up || poll.menu_down) {
                    title_sub_cursor = 1 - title_sub_cursor;
                    sf2::platform::audio_play_menu_blip(audio);
                }
                if (poll.menu_back) {
                    sf2::platform::audio_play_menu_blip(audio);
                    title_in_submenu = false;
                } else if (poll.menu_confirm) {
                    sf2::platform::audio_play_menu_confirm(audio);
                    if (title_sub_cursor == 0) {
                        // GAME START (1P Arcade Mode!)
                        vs_cpu = true;
                        arcade_mode = true;
                        arcade_stage = 1;
                        arcade_total_score = 0;
                        pending_bonus_kind = 0;
                        picking_p2 = false;
                        active_fight = sf2::scene::FightRequest{};
                        active_fight.origin = sf2::scene::FightOrigin::Arcade;
                        scene = MenuSubScene::CharSelect;
                    } else {
                        // V.S. BATTLE (2P / Versus with Handicap & Stage Select!)
                        vs_cpu = false;
                        arcade_mode = false;
                        arcade_stage = 0;
                        pending_bonus_kind = 0;
                        picking_p2 = false;
                        active_fight = sf2::scene::FightRequest{};
                        active_fight.origin = sf2::scene::FightOrigin::Versus;
                        scene = MenuSubScene::CharSelect;
                    }
                }
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_title_screen(
                video.renderer, menu_assets, ui_frame,
                title_cursor, turbo_stars, title_in_submenu, turbo_mode, title_sub_cursor
            );
            continue;
        }

        // 2. AUTHENTIC SNES OPTION MODE (with live BGM TEST & S.E. TEST!)
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::Options) {
            if (poll.menu_up)   { options_cursor = (options_cursor + 7) % 8; sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_down) { options_cursor = (options_cursor + 1) % 8; sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_left || poll.menu_right) {
                const int dir = poll.menu_right ? 1 : -1;
                if (options_cursor == 0) {
                    int next = static_cast<int>(input.cpu_difficulty) + dir;
                    if (next >= 1 && next <= 8) { input.cpu_difficulty = static_cast<uint8_t>(next); sf2::platform::audio_play_menu_blip(audio); }
                } else if (options_cursor == 1) {
                    int next = turbo_stars + dir;
                    if (next >= 1 && next <= 10) { turbo_stars = next; sf2::platform::audio_play_menu_blip(audio); }
                } else if (options_cursor == 2) {
                    time_limit_on = !time_limit_on;
                    sf2::platform::audio_play_menu_blip(audio);
                } else if (options_cursor == 3) {
                    input.scheme = (input.scheme == sf2::platform::ControlScheme::Classic6Button)
                        ? sf2::platform::ControlScheme::Simple4Button
                        : sf2::platform::ControlScheme::Classic6Button;
                    sf2::platform::audio_play_menu_blip(audio);
                } else if (options_cursor == 4) {
                    show_hitboxes = !show_hitboxes;
                    sf2::platform::audio_play_menu_blip(audio);
                } else if (options_cursor == 5) {
                    bgm_test_idx = (bgm_test_idx + dir + 21) % 21;
                    sf2::platform::audio_play_menu_blip(audio);
                } else if (options_cursor == 6) {
                    se_test_idx = (se_test_idx + dir + 25) % 25;
                    sf2::platform::audio_play_menu_blip(audio);
                }
            }
            if (poll.menu_confirm) {
                if (options_cursor == 5) {
                    sf2::platform::audio_play_bgm_test(audio, bgm_test_idx);
                } else if (options_cursor == 6) {
                    sf2::platform::audio_play_se_test(audio, se_test_idx);
                } else if (options_cursor == 7) {
                    sf2::platform::audio_play_menu_confirm(audio);
                    sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
                    scene = MenuSubScene::Title;
                }
            }
            if (poll.menu_back) {
                sf2::platform::audio_play_menu_blip(audio);
                sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
                scene = MenuSubScene::Title;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_options_screen(
                video.renderer, menu_assets, options_cursor, turbo_stars,
                input.cpu_difficulty, time_limit_on, input.scheme, show_hitboxes,
                bgm_test_idx, se_test_idx
            );
            continue;
        }

        // 4. PLAYER SELECT (2x6 World Map + Original vs Turbo P2 Palette choice!)
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::CharSelect) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
            int& cur = picking_p2 ? p2_grid : p1_grid;
            if (poll.menu_left)  { cur = move_grid_cursor(cur, -1, 0); sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_right) { cur = move_grid_cursor(cur,  1, 0); sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_up)    { cur = move_grid_cursor(cur,  0, -1); sf2::platform::audio_play_menu_blip(audio); }
            if (poll.menu_down)  { cur = move_grid_cursor(cur,  0,  1); sf2::platform::audio_play_menu_blip(audio); }

            if (poll.menu_back) {
                sf2::platform::audio_play_menu_blip(audio);
                if (picking_p2) picking_p2 = false;
                else            scene = MenuSubScene::Title;
            }
            if (poll.menu_confirm) {
                sf2::platform::audio_play_menu_confirm(audio);
                const bool chose_alt = input.prev_start;  // START = Turbo P2 Palette, X = Original P1 Palette!
                if (!picking_p2) {
                    p1_alt_pal = chose_alt;
                    if (arcade_mode) {
                        build_arcade_ladder(p1_grid, arcade_ladder, arcade_ladder_len);
                        arcade_stage = 1;
                        p2_grid = arcade_ladder[0];
                        p2_alt_pal = false;
                        travel_from = sf2::core::kSelectGridOrder[p1_grid];
                        enter_map_travel();
                        accumulator = 0;
                        continue;
                    }
                    picking_p2 = true;
                } else {
                    p2_alt_pal = chose_alt || (p1_grid == p2_grid && !p1_alt_pal);
                    vs_stage_grid = p2_grid;
                    vs_setup_cursor = 2;
                    scene = MenuSubScene::VsSetup;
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

        // 4B. V.S. BATTLE HANDICAP & STAGE SELECT SCREEN
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::VsSetup) {
            if (poll.request_reset) {
                // SELECT cycles Handicap -> Stage Select just like SNES!
                vs_setup_cursor = (vs_setup_cursor + 1) % 3;
                sf2::platform::audio_play_menu_blip(audio);
            }
            if (vs_setup_cursor < 2) {
                if (poll.menu_down) { vs_setup_cursor = 2; sf2::platform::audio_play_menu_blip(audio); }
                if (poll.menu_left || poll.menu_right) {
                    int& hc = (vs_setup_cursor == 0) ? p1_handicap : p2_handicap;
                    const int next = hc + (poll.menu_right ? 1 : -1);
                    if (next >= 0 && next <= 7) { hc = next; sf2::platform::audio_play_menu_blip(audio); }
                }
            } else {
                if (poll.menu_left)  { vs_stage_grid = move_grid_cursor(vs_stage_grid, -1, 0); sf2::platform::audio_play_menu_blip(audio); }
                if (poll.menu_right) { vs_stage_grid = move_grid_cursor(vs_stage_grid,  1, 0); sf2::platform::audio_play_menu_blip(audio); }
                if (poll.menu_up) {
                    if (vs_stage_grid >= 6) vs_stage_grid -= 6;
                    else vs_setup_cursor = 0;
                    sf2::platform::audio_play_menu_blip(audio);
                }
                if (poll.menu_down && vs_stage_grid < 6) {
                    vs_stage_grid += 6;
                    sf2::platform::audio_play_menu_blip(audio);
                }
            }
            if (poll.menu_back) {
                sf2::platform::audio_play_menu_blip(audio);
                picking_p2 = true;
                scene = MenuSubScene::CharSelect;
            } else if (poll.menu_confirm) {
                sf2::platform::audio_play_menu_confirm(audio);
                vs_cpu = true;  // In 1-console PSP VS Battle, CPU drives P2 unless user toggles P2 mode via SELECT!
                enter_vs_screen();
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_vs_setup_screen(
                video.renderer, menu_assets, ui_frame,
                p1_grid, p2_grid, vs_setup_cursor, p1_handicap, p2_handicap, vs_stage_grid
            );
            continue;
        }

        // 5. WORLD MAP PLANE FLIGHT
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::MapTravel) {
            if (map_timer > 0) --map_timer;
            if (map_timer == 0 || poll.menu_confirm) {
                if (pending_bonus_kind > 0) {
                    const int bk = pending_bonus_kind;
                    pending_bonus_kind = 0;
                    start_bonus_stage(bk);
                } else {
                    enter_vs_screen();
                }
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            const int pct = static_cast<int>(((95u - map_timer) * 100u) / 95u);
            sf2::render::render_map_travel_screen(
                video.renderer, menu_assets, ui_frame, travel_from,
                sf2::core::kSelectGridOrder[p2_grid], arcade_stage, pct, pending_bonus_kind
            );
            continue;
        }

        // 6. CLASSIC VS SCREEN (with real VS Fanfare!)
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::VsScreen) {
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

        // 6B. PLAYABLE ARCADE BONUS STAGES (Stage 3 Car, Stage 6 Barrels, Stage 9 Flaming Drums!)
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::BonusStage) {
            const uint64_t step_ticks = perf_freq / get_sim_hz(turbo_mode, turbo_stars);
            int steps = 0;
            while (accumulator >= step_ticks && steps < kMaxFrameSkip) {
                accumulator -= step_ticks;
                ++steps;

                if (bonus_view.completed || bonus_view.timer_frames <= 0) {
                    if (bonus_view.end_pause > 0) --bonus_view.end_pause;
                    continue;
                }

                --bonus_view.timer_frames;
                if (bonus_view.timer_frames == 0) {
                    bonus_view.end_pause = 110;
                    continue;
                }

                // Keep dummy P2 far off-screen so P1 moves & attacks freely!
                state.fighters[1].x = sf2::core::to_fixed(1400);
                sf2::core::sim_step(state, poll.p1_input, sf2::core::InputFrame{});
                sf2::platform::audio_play_events(audio, state.audio_events);

                // Face the car in Bonus 1, or face last horizontal walk direction in Barrels/Drums!
                auto& p1 = state.fighters[0];
                if (bonus_view.kind == 1) {
                    if (p1.action == sf2::core::FighterAction::Idle ||
                        p1.action == sf2::core::FighterAction::WalkForward ||
                        p1.action == sf2::core::FighterAction::WalkBack ||
                        p1.action == sf2::core::FighterAction::Crouch) {
                        p1.facing = (sf2::core::to_px(p1.x) <= bonus_view.car_x) ? 1 : -1;
                    }
                    // Prevent walking straight through intact/dented car body (must jump over it just like SF2!)
                    const int px = sf2::core::to_px(p1.x);
                    const int py = sf2::core::to_px(p1.y);
                    if (py > sf2::core::to_px(sf2::core::kGroundY) - 52) {
                        if (px > bonus_view.car_x - 68 && px < bonus_view.car_x) {
                            p1.x = sf2::core::to_fixed(bonus_view.car_x - 68);
                        } else if (px >= bonus_view.car_x && px < bonus_view.car_x + 68) {
                            p1.x = sf2::core::to_fixed(bonus_view.car_x + 68);
                        }
                    }
                } else {
                    if (poll.p1_input.has(sf2::core::kDirLeft) && p1.action != sf2::core::FighterAction::Attack) p1.facing = -1;
                    if (poll.p1_input.has(sf2::core::kDirRight) && p1.action != sf2::core::FighterAction::Attack) p1.facing = 1;
                }

                // Smooth camera centered on P1
                int cam_px = sf2::core::to_px(p1.x) - sf2::core::kViewportWidth / 2;
                if (cam_px < 0) cam_px = 0;
                if (cam_px > sf2::core::kStageWidth - sf2::core::kViewportWidth) {
                    cam_px = sf2::core::kStageWidth - sf2::core::kViewportWidth;
                }
                state.camera_x = sf2::core::to_fixed(cam_px);

                // Spawn & step falling/rolling Barrels or Flaming Drums in Bonus 2 & 3!
                if (bonus_view.kind >= 2 && (state.frame % 38u) == 0u) {
                    for (int b = 0; b < 4; ++b) {
                        if (!bonus_view.barrels[b].active) {
                            bonus_rng = bonus_rng * 1664525u + 1013904223u;
                            bonus_view.barrels[b].active = true;
                            bonus_view.barrels[b].x = static_cast<int16_t>(140 + (bonus_rng % 460u));
                            bonus_view.barrels[b].y = -10;
                            bonus_view.barrels[b].vx = ((bonus_rng & 0x100u) != 0u) ? 2 : -2;
                            bonus_view.barrels[b].vy = 2;
                            break;
                        }
                    }
                }
                const int gy = sf2::core::to_px(sf2::core::kGroundY);
                for (int b = 0; b < 4; ++b) {
                    auto& br = bonus_view.barrels[b];
                    if (!br.active) continue;
                    br.x = static_cast<int16_t>(br.x + br.vx);
                    br.y = static_cast<int16_t>(br.y + br.vy);
                    if (br.y < gy) {
                        br.vy = static_cast<int16_t>(br.vy + ((state.frame % 3u == 0u) ? 1 : 0));
                    } else {
                        br.y = static_cast<int16_t>(gy);
                        br.vy = -5;  // Bounce & roll along floor!
                    }
                    if (br.x < 40 || br.x > sf2::core::kStageWidth - 40) {
                        br.active = false;
                    }
                }

                // Gather active P1 melee hitbox + active projectiles to smash Car / Barrels!
                sf2::core::Rect atk_box{};
                const bool has_melee = !p1.move_hit_connected && sf2::core::sim_get_active_hitbox(p1, atk_box);

                auto register_bonus_hit = [&](int hx, int hy) {
                    state.spark_x = sf2::core::to_fixed(hx);
                    state.spark_y = sf2::core::to_fixed(hy);
                    state.spark_type = 1;
                    state.spark_timer = 10;
                    state.hitstop_frames = 5;
                    state.score[0] += 1000u;
                    if (bonus_view.targets_left > 0) --bonus_view.targets_left;
                    if (bonus_view.kind == 1) {
                        if (bonus_view.targets_left <= 4) bonus_view.car_damage_stage = 2;
                        else if (bonus_view.targets_left <= 10) bonus_view.car_damage_stage = 1;
                    }
                    sf2::platform::audio_play_events(
                        audio,
                        (bonus_view.targets_left == 0)
                            ? (sf2::core::kSfxKnockdown | sf2::core::kVoxPerfect)
                            : sf2::core::kSfxHit
                    );
                    if (bonus_view.targets_left == 0) {
                        bonus_view.completed = true;
                        bonus_view.end_pause = 135;
                        state.score[0] += 30000u;
                    }
                };

                if (bonus_view.kind == 1) {
                    const sf2::core::Rect car_rect{
                        sf2::core::to_fixed(bonus_view.car_x - 66),
                        sf2::core::kGroundY - sf2::core::to_fixed(68),
                        sf2::core::to_fixed(132),
                        sf2::core::to_fixed(68)
                    };
                    if (has_melee && rect_overlaps(atk_box, car_rect)) {
                        p1.move_hit_connected = true;
                        register_bonus_hit(bonus_view.car_x, gy - 42);
                    }
                    for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
                        if (state.projectiles[i].active &&
                            rect_overlaps(sf2::core::sim_get_projectile_box(state.projectiles[i]), car_rect)) {
                            state.projectiles[i].active = false;
                            register_bonus_hit(bonus_view.car_x, gy - 42);
                        }
                    }
                } else {
                    for (int b = 0; b < 4; ++b) {
                        auto& br = bonus_view.barrels[b];
                        if (!br.active) continue;
                        const sf2::core::Rect br_rect{
                            sf2::core::to_fixed(br.x - 20),
                            sf2::core::to_fixed(br.y - 42),
                            sf2::core::to_fixed(40),
                            sf2::core::to_fixed(42)
                        };
                        if (has_melee && rect_overlaps(atk_box, br_rect)) {
                            p1.move_hit_connected = true;
                            br.active = false;
                            register_bonus_hit(br.x, br.y - 22);
                        }
                        for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
                            if (state.projectiles[i].active &&
                                rect_overlaps(sf2::core::sim_get_projectile_box(state.projectiles[i]), br_rect)) {
                                state.projectiles[i].active = false;
                                br.active = false;
                                register_bonus_hit(br.x, br.y - 22);
                            }
                        }
                    }
                }
            }

            if ((bonus_view.completed || bonus_view.timer_frames <= 0) &&
                (bonus_view.end_pause <= 0 || poll.menu_confirm)) {
                arcade_total_score = state.score[0];
                ++arcade_stage;
                p2_grid = arcade_ladder[arcade_stage - 1];
                enter_map_travel();
                accumulator = 0;
                continue;
            }

            sf2::render::render_bonus_stage_frame(video.renderer, assets, state, bonus_view, show_hitboxes);
            continue;
        }

        // 7. POST-FIGHT WIN QUOTE SCREEN
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::WinQuote) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Victory);
            if (poll.menu_confirm) {
                if (world_tour_spar) {
                    return_from_fight_to_world();
                } else if (arcade_mode) {
                    if (state.rounds_won[0] >= 2) {
                        arcade_total_score = state.score[0];
                        if (arcade_stage >= arcade_ladder_len) {
                            ending_frame = 0;
                            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Ending);
                            scene = MenuSubScene::Ending;
                        } else if (arcade_stage == 3 || arcade_stage == 6 || arcade_stage == 9) {
                            // Classic SF2 Arcade Bonus Stage after Matches 3, 6, and 9!
                            travel_from = sf2::core::kSelectGridOrder[p2_grid];
                            pending_bonus_kind = arcade_stage / 3;
                            enter_map_travel();
                        } else {
                            travel_from = sf2::core::kSelectGridOrder[p2_grid];
                            ++arcade_stage;
                            p2_grid = arcade_ladder[arcade_stage - 1];
                            enter_map_travel();
                        }
                    } else {
                        continue_timer = 9u * 60u + 59u;
                        sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Continue);
                        scene = MenuSubScene::Continue;
                    }
                } else {
                    picking_p2 = false;
                    scene = MenuSubScene::CharSelect;
                }
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            const bool p1_won = (state.rounds_won[0] >= 2);
            sf2::render::render_win_quote_screen(
                video.renderer, menu_assets, ui_frame,
                p1_won ? p1_grid : p2_grid,
                p1_won ? p2_grid : p1_grid,
                state.score[p1_won ? 0 : 1], state.perfect_round
            );
            continue;
        }

        // 8. AUTHENTIC CONTINUE? SCREEN
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::Continue) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Continue);
            if (continue_timer > 0) --continue_timer;
            if (poll.menu_back && continue_timer > 60u) {
                // Fast countdown tap just like real arcade cabinets!
                continue_timer -= 55u;
                sf2::platform::audio_play_menu_blip(audio);
            }
            if (poll.menu_confirm) {
                sf2::platform::audio_play_menu_confirm(audio);
                enter_vs_screen();
                accumulator = 0;
                continue;
            }
            if (continue_timer == 0) {
                sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
                title_in_submenu = false;
                scene = MenuSubScene::Title;
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ui_frame;
            sf2::render::render_continue_screen(
                video.renderer, menu_assets, ui_frame,
                static_cast<int>(continue_timer / 60u), p1_grid
            );
            continue;
        }

        // 9. INDIVIDUAL CHARACTER ARCADE ENDING & STAFF ROLL
        if (app_scene == sf2::scene::SceneId::MAIN_MENU && scene == MenuSubScene::Ending) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Ending);
            if ((ending_frame > 90u && poll.menu_confirm) || poll.request_reset) {
                sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::Menu);
                title_in_submenu = false;
                scene = MenuSubScene::Title;
                accumulator = 0;
                continue;
            }
            accumulator = 0;
            ++ending_frame;
            sf2::render::render_ending_screen(
                video.renderer, menu_assets, ending_frame,
                sf2::core::kSelectGridOrder[p1_grid],
                arcade_total_score,
                assets.fighters[0],
                assets.fighters_ext[0]
            );
            continue;
        }

        // 10. ACTIVE 1V1 MATCH (SceneId::FIGHT_1V1)
        const bool p1_pinch = (state.fighters[0].health > 0) && (state.fighters[0].health * 4 <= state.fighters[0].max_health);
        const bool p2_pinch = (state.fighters[1].health > 0) && (state.fighters[1].health * 4 <= state.fighters[1].max_health);
        const auto stg_bgm_char = (arcade_mode || world_tour_spar)
            ? state.fighters[1].character
            : sf2::core::kSelectGridOrder[vs_stage_grid % 12];
        if (state.round_phase == sf2::core::RoundPhase::Fight && (p1_pinch || p2_pinch)) {
            sf2::platform::audio_set_bgm(audio, sf2::platform::BgmTrack::FightPinch);
        } else {
            sf2::platform::audio_set_stage_bgm(audio, stg_bgm_char);
        }

        if (poll.toggle_hitboxes) {
            show_hitboxes = !show_hitboxes;
        }

        if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
            if (poll.menu_confirm || poll.request_reset) {
                if (world_tour_spar) {
                    sf2::scene::FightResult res{};
                    res.completed = true;
                    res.p1_won = (state.rounds_won[0] >= 2);
                    res.perfect = state.perfect_round;
                    res.is_master_fight = active_fight.is_master_fight;
                    res.rounds_won_p1 = state.rounds_won[0];
                    res.rounds_won_p2 = state.rounds_won[1];
                    res.world_npc_idx = active_fight.world_npc_idx;
                    res.world_master = active_fight.world_master;
                    sf2::world::world_on_fight_complete(world_state, res);
                }
                app_scene = sf2::scene::SceneId::MAIN_MENU;
                scene = MenuSubScene::WinQuote;
                accumulator = 0;
                continue;
            }
        } else if (poll.request_reset) {
            if (world_tour_spar) {
                return_from_fight_to_world();
                accumulator = 0;
                continue;
            }
            start_match();
        }

        const uint64_t step_ticks = perf_freq / get_sim_hz(turbo_mode, turbo_stars);
        int steps = 0;
        while (accumulator >= step_ticks && steps < kMaxFrameSkip) {
            if (!time_limit_on) {
                state.round_timer_frames = sf2::core::kRoundTimerFrames;
            }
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
    sf2::world::world_unload_assets(world_assets);
    sf2::render::assets_unload_match(assets);
    sf2::render::intro_close(intro_player);
    sf2::render::assets_unload_menu(menu_assets);
    sf2::platform::audio_shutdown(audio);
    sf2::platform::video_shutdown(video);
    return 0;
}
