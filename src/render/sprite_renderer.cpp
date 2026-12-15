#include "render/sprite_renderer.h"

#include "core/fighter_def.h"
#include "core/fixed.h"
#include "core/move_table.h"
#include "core/simulation.h"
#include "render/menu_renderer.h"

#include <cstdio>
#include <cstdint>

namespace sf2::render {

namespace {

constexpr int kCellSize = 128;
constexpr int kSheetCols = 4;
constexpr int kAnchorXRight = 48;
constexpr int kAnchorXLeft = kCellSize - kAnchorXRight;  // 80
constexpr int kAnchorY = 120;

SDL_Rect to_screen_rect(const sf2::core::Rect& r, int cam_x) {
    return SDL_Rect{
        sf2::core::to_px(r.x) - cam_x,
        sf2::core::to_px(r.y),
        sf2::core::to_px(r.w),
        sf2::core::to_px(r.h)
    };
}

int select_fighter_frame(const sf2::core::FighterState& f, bool has_ext_sheet) {
    switch (f.action) {
        case sf2::core::FighterAction::Knockdown: {
            const int fy_px = sf2::core::to_px(f.y);
            if (fy_px < sf2::core::to_px(sf2::core::kGroundY) - 6) {
                return has_ext_sheet ? 28 : 11;  // Airborne knockback arc
            }
            if (f.action_frame > 34) {
                return has_ext_sheet ? 29 : 4;   // Getting up from floor
            }
            return 12;                           // Flat on the ground
        }
        case sf2::core::FighterAction::Dizzy:
            return ((f.action_frame / 10) % 2 == 0) ? 11 : 0;
        case sf2::core::FighterAction::Hitstun:
            return (f.action_frame < 3) ? 11 : ((f.action_frame / 6) % 2 == 0 ? 11 : 10);
        case sf2::core::FighterAction::Blockstun:
            return (f.crouching && has_ext_sheet) ? 27 : 10;
        case sf2::core::FighterAction::Jump:
            return (has_ext_sheet && f.vy > 0) ? 24 : 5;
        case sf2::core::FighterAction::Crouch:
            return 4;
        case sf2::core::FighterAction::Attack: {
            const sf2::core::MoveDef& m = sf2::core::get_move_def(f.current_move);
            uint8_t eff_start = m.startup_frames;
            if (m.motion == sf2::core::MotionType::None && !m.air_only) {
                if (f.move_strength == 0) {
                    eff_start = (m.startup_frames > 3) ? static_cast<uint8_t>(m.startup_frames - 2) : 3;
                } else if (f.move_strength == 2 && !f.close_normal) {
                    eff_start = static_cast<uint8_t>(m.startup_frames + 2);
                }
            }
            const bool startup = (f.action_frame < eff_start);
            const bool active = (f.action_frame >= eff_start) &&
                                (f.action_frame < static_cast<uint16_t>(eff_start + m.active_frames));
            switch (f.current_move) {
                case sf2::core::MoveId::Hadouken:
                case sf2::core::MoveId::SonicBoom:
                case sf2::core::MoveId::Kikoken:
                case sf2::core::MoveId::YogaFire:
                case sf2::core::MoveId::TigerShot:
                    if (startup) return has_ext_sheet ? 26 : 6;
                    return 9;
                case sf2::core::MoveId::Shoryuken:
                case sf2::core::MoveId::FlashKick:
                case sf2::core::MoveId::FlyingBarcelona:
                case sf2::core::MoveId::SpinningPiledriver:
                    if (startup) return 4;
                    return active ? 14 : 5;
                case sf2::core::MoveId::Tatsumaki:
                case sf2::core::MoveId::RollingAttack:
                case sf2::core::MoveId::PsychoCrusher:
                    return startup ? 5 : 15;
                case sf2::core::MoveId::SumoHeadbutt:
                case sf2::core::MoveId::DashStraight:
                    return startup ? 4 : (active ? 15 : 6);
                case sf2::core::MoveId::LightningLegs: {
                    static constexpr int kLegsFrames[3] = {13, 14, 15};
                    return kLegsFrames[(f.action_frame / 2) % 3];
                }
                case sf2::core::MoveId::StandKick:
                    if (!active) return 6;
                    if (has_ext_sheet && f.move_strength == 0) return 18;
                    if (has_ext_sheet && f.move_strength == 2) return 19;
                    return 13;
                case sf2::core::MoveId::JumpKick:
                    return active ? (has_ext_sheet && f.move_strength == 2 ? 25 : 13) : 5;
                case sf2::core::MoveId::CrouchKick:
                    if (!active) return 4;
                    return (has_ext_sheet && f.move_strength == 0) ? 22 : 8;
                case sf2::core::MoveId::CrouchPunch:
                    if (!active) return 4;
                    return (has_ext_sheet && f.move_strength == 2) ? 21 : (has_ext_sheet ? 20 : 7);
                case sf2::core::MoveId::JumpPunch:
                    return active ? (has_ext_sheet ? 23 : 7) : 5;
                case sf2::core::MoveId::Throw:
                    return startup ? 6 : (has_ext_sheet ? 26 : 9);
                default:
                    if (!active) return 6;
                    if (has_ext_sheet && f.move_strength == 0) return 16;
                    if (has_ext_sheet && f.move_strength == 2) return 17;
                    return 7;
            }
        }
        case sf2::core::FighterAction::WalkForward:
        case sf2::core::FighterAction::WalkBack:
            return ((f.action_frame / 8) % 2 == 0) ? 2 : 3;
        case sf2::core::FighterAction::Idle:
        default:
            return ((f.action_frame / 18) % 2 == 0) ? 0 : 1;
    }
}

void draw_fighter_shadow(
    SDL_Renderer* r,
    SDL_Texture* fx_atlas,
    const sf2::core::FighterState& f,
    int cam_x
) {
    if (!fx_atlas) return;
    const int fx = sf2::core::to_px(f.x) - cam_x;
    const int ground_y = sf2::core::to_px(sf2::core::kGroundY);
    SDL_Rect src{128, 96, 64, 32};
    SDL_Rect dst{fx - 32, ground_y - 14, 64, 24};
    SDL_SetTextureColorMod(fx_atlas, 255, 255, 255);
    SDL_SetTextureAlphaMod(fx_atlas, 185);
    SDL_RenderCopy(r, fx_atlas, &src, &dst);
    SDL_SetTextureAlphaMod(fx_atlas, 255);
}

void draw_fighter_sprite(
    SDL_Renderer* r,
    SDL_Texture* base_sheet,
    SDL_Texture* ext_sheet,
    const sf2::core::FighterState& f,
    int cam_x,
    bool hitstop_flash,
    int win_pose_frame
) {
    if (!base_sheet) {
        return;
    }
    int idx = (win_pose_frame >= 0 && ext_sheet != nullptr)
        ? (30 + (win_pose_frame % 2))
        : select_fighter_frame(f, ext_sheet != nullptr);

    SDL_Texture* sheet = base_sheet;
    if (idx >= 16) {
        if (ext_sheet) {
            sheet = ext_sheet;
            idx -= 16;
        } else {
            idx = 0;
        }
    }

    SDL_Rect src{
        (idx % kSheetCols) * kCellSize,
        (idx / kSheetCols) * kCellSize,
        kCellSize,
        kCellSize
    };

    const int fx = sf2::core::to_px(f.x) - cam_x;
    const int fy = sf2::core::to_px(f.y);
    bool flip_left = (f.facing < 0);

    int lunge_x = 0;
    int shake_y = 0;
    if (f.action == sf2::core::FighterAction::Hitstun) {
        if (f.action_frame < 10) {
            lunge_x = ((f.action_frame % 2u) == 0u ? -3 : 3) - f.facing * 3;
            shake_y = (f.action_frame < 4) ? -2 : 0;
        }
    } else if (f.action == sf2::core::FighterAction::Blockstun) {
        if (f.action_frame < 6) {
            lunge_x = ((f.action_frame % 2u) == 0u ? -2 : 2) - f.facing * 2;
        }
    } else if (f.action == sf2::core::FighterAction::Attack) {
        if (f.current_move == sf2::core::MoveId::Tatsumaki ||
            f.current_move == sf2::core::MoveId::RollingAttack ||
            f.current_move == sf2::core::MoveId::PsychoCrusher) {
            if (((f.action_frame / 4u) % 2u) == 1u) {
                flip_left = !flip_left;
            }
        }
    }

    SDL_Rect dst{
        fx + lunge_x - (flip_left ? kAnchorXLeft : kAnchorXRight),
        fy + shake_y - kAnchorY,
        kCellSize,
        kCellSize
    };

    if (hitstop_flash && f.action == sf2::core::FighterAction::Hitstun) {
        SDL_SetTextureColorMod(sheet, 255, 175, 175);
    } else if (hitstop_flash && f.action == sf2::core::FighterAction::Blockstun) {
        SDL_SetTextureColorMod(sheet, 195, 230, 255);
    } else {
        SDL_SetTextureColorMod(sheet, 255, 255, 255);
    }

    SDL_RenderCopyEx(
        r,
        sheet,
        &src,
        &dst,
        0.0,
        nullptr,
        flip_left ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE
    );
}

void draw_hitbox_overlay(SDL_Renderer* r, const sf2::core::FighterState& f, int cam_x) {
    const SDL_Rect hurt = to_screen_rect(sf2::core::sim_get_hurtbox(f), cam_x);
    const SDL_Rect push = to_screen_rect(sf2::core::sim_get_pushbox(f), cam_x);

    SDL_SetRenderDrawColor(r, 45, 145, 255, 95);
    SDL_RenderFillRect(r, &hurt);
    SDL_SetRenderDrawColor(r, 95, 185, 255, 255);
    SDL_RenderDrawRect(r, &hurt);

    SDL_SetRenderDrawColor(r, 245, 220, 55, 255);
    SDL_RenderDrawRect(r, &push);

    sf2::core::Rect hitbox;
    if (sf2::core::sim_get_active_hitbox(f, hitbox)) {
        const SDL_Rect hb = to_screen_rect(hitbox, cam_x);
        SDL_SetRenderDrawColor(r, 240, 45, 55, 120);
        SDL_RenderFillRect(r, &hb);
        SDL_SetRenderDrawColor(r, 255, 95, 95, 255);
        SDL_RenderDrawRect(r, &hb);
    }
}

void draw_hud(
    SDL_Renderer* r,
    SDL_Texture* hud_atlas,
    const char* p1_hud_name,
    const sf2::core::GameState& state,
    sf2::platform::DummyMode dummy_mode,
    bool show_hitboxes
) {
    // 1. Authentic SNES Top Score Row: "1P  000000     HI  050000     2P  PUSH START"
    const uint32_t hi_score = (state.score[0] > 50000u)
        ? state.score[0]
        : ((state.score[1] > 50000u) ? state.score[1] : 50000u);
    char top_p1[24] = {};
    char top_hi[24] = {};
    char top_p2[24] = {};
    std::snprintf(top_p1, sizeof(top_p1), "1P  %06u", static_cast<unsigned>(state.score[0]));
    std::snprintf(top_hi, sizeof(top_hi), "HI  %06u", static_cast<unsigned>(hi_score));
    if (dummy_mode == sf2::platform::DummyMode::ControlP2 || state.score[1] > 0) {
        std::snprintf(top_p2, sizeof(top_p2), "2P  %06u", static_cast<unsigned>(state.score[1]));
    } else {
        std::snprintf(top_p2, sizeof(top_p2), ((state.frame / 24u) % 2u == 0u) ? "2P  PUSH START" : "2P");
    }
    SDL_SetRenderDrawColor(r, 248, 178, 40, 255);
    draw_pixel_text(r, top_p1, 36, 4, 2);
    draw_pixel_text(r, top_hi, 196, 4, 2);
    draw_pixel_text(r, top_p2, 336, 4, 2);

    // 2. Authentic SNES Health Bars meeting directly at the center KO emblem!
    // Center KO badge sits at x = 229..251 (w=22, h=16); bars extend 176px outward on each side!
    constexpr int kKoW = 22;
    constexpr int kKoH = 16;
    constexpr int kKoX = (sf2::core::kViewportWidth - kKoW) / 2;  // 229
    constexpr int kBarW = 176;
    constexpr int kBarH = 11;
    constexpr int kBarY = 17;
    constexpr int kP1BarX = kKoX - kBarW;         // 53
    constexpr int kP2BarX = kKoX + kKoW;          // 251

    const int p1_max = (state.fighters[0].max_health > 0) ? state.fighters[0].max_health : sf2::core::kMaxHealth;
    const int p2_max = (state.fighters[1].max_health > 0) ? state.fighters[1].max_health : sf2::core::kMaxHealth;
    const int p1_hp_clamped = (state.fighters[0].health > 0) ? state.fighters[0].health : 0;
    const int p2_hp_clamped = (state.fighters[1].health > 0) ? state.fighters[1].health : 0;
    const int p1_fill = (p1_hp_clamped * kBarW) / p1_max;
    const int p2_fill = (p2_hp_clamped * kBarW) / p2_max;

    // White 1px outer border + pure red lost-HP background + pure SF2 yellow remaining-HP fill
    SDL_Rect p1_border{kP1BarX - 1, kBarY - 1, kBarW + 2, kBarH + 2};
    SDL_Rect p2_border{kP2BarX - 1, kBarY - 1, kBarW + 2, kBarH + 2};
    SDL_SetRenderDrawColor(r, 248, 248, 248, 255);
    SDL_RenderFillRect(r, &p1_border);
    SDL_RenderFillRect(r, &p2_border);

    SDL_Rect p1_red{kP1BarX, kBarY, kBarW, kBarH};
    SDL_Rect p2_red{kP2BarX, kBarY, kBarW, kBarH};
    SDL_SetRenderDrawColor(r, 236, 16, 16, 255);
    SDL_RenderFillRect(r, &p1_red);
    SDL_RenderFillRect(r, &p2_red);

    if (p1_fill > 0) {
        // P1 drains from outer-left inward toward KO, matching real SF2!
        SDL_Rect p1_yel{kP1BarX + (kBarW - p1_fill), kBarY, p1_fill, kBarH};
        SDL_SetRenderDrawColor(r, 248, 204, 0, 255);
        SDL_RenderFillRect(r, &p1_yel);
    }
    if (p2_fill > 0) {
        // P2 drains from outer-right inward toward KO, matching real SF2!
        SDL_Rect p2_yel{kP2BarX, kBarY, p2_fill, kBarH};
        SDL_SetRenderDrawColor(r, 248, 204, 0, 255);
        SDL_RenderFillRect(r, &p2_yel);
    }

    // Center real SNES KO emblem (blinks red when either fighter is in pinch < 25% HP!)
    const bool pinch = (p1_hp_clamped * 4 < p1_max) || (p2_hp_clamped * 4 < p2_max);
    const bool red_ko = pinch && (((state.frame / 6u) % 2u) == 1u);
    if (hud_atlas) {
        SDL_SetTextureColorMod(hud_atlas, 255, 255, 255);
        SDL_Rect ko_src{red_ko ? 16 : 0, 0, 16, 14};
        SDL_Rect ko_dst{kKoX, kBarY - 3, kKoW, kKoH};
        SDL_RenderCopy(r, hud_atlas, &ko_src, &ko_dst);

        // Real SNES V victory peace-hand icons flanking the outer edges of the health bars!
        SDL_Rect v_src{32, 0, 12, 14};
        for (int pip = 0; pip < state.rounds_won[0] && pip < 2; ++pip) {
            SDL_Rect v_dst{kP1BarX - 18 - pip * 16, kBarY - 2, 14, 16};
            SDL_RenderCopy(r, hud_atlas, &v_src, &v_dst);
        }
        for (int pip = 0; pip < state.rounds_won[1] && pip < 2; ++pip) {
            SDL_Rect v_dst{kP2BarX + kBarW + 4 + pip * 16, kBarY - 2, 14, 16};
            SDL_RenderCopy(r, hud_atlas, &v_src, &v_dst);
        }

        // Real SNES 8x16 Golden-Orange Timer Digits directly underneath KO!
        const int seconds = static_cast<int>((state.round_timer_frames + 59) / 60);
        const int clamped_sec = (seconds > 99) ? 99 : seconds;
        const int d10 = clamped_sec / 10;
        const int d1  = clamped_sec % 10;
        SDL_Rect t10_src{d10 * 8, 16, 8, 16};
        SDL_Rect t1_src{d1 * 8,   16, 8, 16};
        SDL_Rect t10_dst{sf2::core::kViewportWidth / 2 - 12, kBarY + kBarH + 3, 12, 20};
        SDL_Rect t1_dst{sf2::core::kViewportWidth / 2,       kBarY + kBarH + 3, 12, 20};
        SDL_RenderCopy(r, hud_atlas, &t10_src, &t10_dst);
        SDL_RenderCopy(r, hud_atlas, &t1_src,  &t1_dst);
    } else {
        const int seconds = static_cast<int>((state.round_timer_frames + 59) / 60);
        char tbuf[8] = {};
        std::snprintf(tbuf, sizeof(tbuf), "%02d", (seconds > 99) ? 99 : seconds);
        SDL_SetRenderDrawColor(r, 255, 210, 48, 255);
        draw_tall_arcade_text(r, tbuf, sf2::core::kViewportWidth / 2 - 12, kBarY + kBarH + 3, 3);
    }

    // Fighter Names under outer edges of health bars (P2 tinted cyan-white in mirror match like SNES!)
    const char* p1_name = (p1_hud_name && p1_hud_name[0] != '\0')
        ? p1_hud_name
        : sf2::core::get_fighter_profile(state.fighters[0].character).name;
    const char* p2_name = sf2::core::get_fighter_profile(state.fighters[1].character).name;
    SDL_SetRenderDrawColor(r, 248, 184, 36, 255);
    draw_pixel_text(r, p1_name, kP1BarX, kBarY + kBarH + 4, 2);

    if (state.fighters[0].character == state.fighters[1].character) {
        SDL_SetRenderDrawColor(r, 185, 240, 255, 255);
    } else {
        SDL_SetRenderDrawColor(r, 248, 184, 36, 255);
    }
    const int p2_nw = measure_pixel_text(p2_name, 2);
    draw_pixel_text(r, p2_name, kP2BarX + kBarW - p2_nw, kBarY + kBarH + 4, 2);

    // Center Round / Fight / Double K.O. / Time Over / Victory banners using Tall Capcom 8x16 Arcade Font!
    const char* banner_text = nullptr;
    char round_buf[24] = {};
    if (state.round_phase == sf2::core::RoundPhase::Intro) {
        if (state.phase_timer > 30) {
            if (state.round_number >= 3) {
                banner_text = "FINAL ROUND";
            } else {
                std::snprintf(round_buf, sizeof(round_buf), "ROUND %u", static_cast<unsigned>(state.round_number));
                banner_text = round_buf;
            }
        } else {
            banner_text = "FIGHT!";
        }
    } else if (state.round_phase == sf2::core::RoundPhase::KoSlowMo) {
        if (state.fighters[0].health <= 0 && state.fighters[1].health <= 0) {
            banner_text = "DOUBLE K.O.";
        }
    } else if (state.round_phase == sf2::core::RoundPhase::RoundEnd) {
        if (state.round_timer_frames == 0 && state.fighters[0].health > 0 && state.fighters[1].health > 0) {
            banner_text = "TIME OVER";
        } else if (state.round_over == 3) {
            banner_text = "DRAW GAME";
        } else if (state.perfect_round) {
            banner_text = "PERFECT";
        } else {
            const char* wname = (state.round_over == 1) ? p1_name : p2_name;
            std::snprintf(round_buf, sizeof(round_buf), "%s WINS", wname);
            banner_text = round_buf;
        }
    } else if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
        if (state.perfect_round) {
            banner_text = "PERFECT!";
        } else {
            const char* wname = (state.rounds_won[0] >= 2) ? p1_name : p2_name;
            std::snprintf(round_buf, sizeof(round_buf), "%s WINS", wname);
            banner_text = round_buf;
        }
    }

    if (banner_text) {
        const int bw = measure_pixel_text(banner_text, 4);
        const int bx = (sf2::core::kViewportWidth - bw) / 2;
        SDL_SetRenderDrawColor(r, 255, 208, 48, 255);
        draw_tall_arcade_text(r, banner_text, bx, 92, 4);

        if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
            const char* sub = "START: CONTINUE";
            const int sw = measure_pixel_text(sub, 2);
            SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
            draw_pixel_text(r, sub, (sf2::core::kViewportWidth - sw) / 2, 134, 2);
        }
    }

    // Subtle training hitbox indicator only when debug overlay is toggled on
    if (show_hitboxes) {
        for (int i = 0; i < 4; ++i) {
            const bool active = (static_cast<int>(dummy_mode) == i);
            SDL_SetRenderDrawColor(r, active ? 255 : 70, active ? 215 : 75, active ? 55 : 90, 220);
            SDL_Rect dot{sf2::core::kViewportWidth - 72 + i * 15, sf2::core::kViewportHeight - 12, 9, 6};
            SDL_RenderFillRect(r, &dot);
        }
    }
}

}  // namespace

void render_match_frame(
    SDL_Renderer* renderer,
    const MatchAssets& assets,
    const sf2::core::GameState& state,
    sf2::platform::DummyMode dummy_mode,
    bool show_hitboxes
) {
    const int cam_x = sf2::core::to_px(state.camera_x);

    // 1. Animated SNES Stage background (alternates stage / stage_b at ~4 Hz for live crowd/water/neon!)
    SDL_Texture* active_stage = assets.stage;
    if (assets.stage_b && ((state.frame / 16u) % 2u == 1u)) {
        active_stage = assets.stage_b;
    }

    if (active_stage) {
        const int cam_delta = cam_x - (sf2::core::kStageWidth - sf2::core::kViewportWidth) / 2;
        SDL_Rect sky_src{0, 0, 480, 228};
        SDL_Rect sky_dst{-cam_delta / 3 - 56, 0, sf2::core::kViewportWidth + 112, 228};
        SDL_RenderCopy(renderer, active_stage, &sky_src, &sky_dst);

        for (int s = 0; s < 4; ++s) {
            const int sy = 228 + s * 11;
            const int sh = (s == 3) ? (272 - sy) : 11;
            const int shift = -(cam_delta * (4 + s * 2)) / 10;
            SDL_Rect fsrc{0, sy, 480, sh};
            SDL_Rect fdst{shift - 96, sy, sf2::core::kViewportWidth + 192, sh};
            SDL_RenderCopy(renderer, active_stage, &fsrc, &fdst);
        }
    } else {
        SDL_SetRenderDrawColor(renderer, 18, 22, 34, 255);
        SDL_RenderClear(renderer);
    }

    // 2. Real Capcom Fighter Floor Shadows
    draw_fighter_shadow(renderer, assets.fx_atlas, state.fighters[0], cam_x);
    draw_fighter_shadow(renderer, assets.fx_atlas, state.fighters[1], cam_x);

    // 3. Fighters (with real in-arena Win Pose when round ends!)
    const bool hitstop_flash = (state.hitstop_frames > 0);
    const int first = (state.fighters[0].action == sf2::core::FighterAction::Attack) ? 1 : 0;
    const int second = 1 - first;

    auto win_pose_for = [&](int idx) -> int {
        if (state.round_phase == sf2::core::RoundPhase::RoundEnd ||
            state.round_phase == sf2::core::RoundPhase::MatchOver) {
            if ((idx == 0 && state.round_over == 1) || (idx == 1 && state.round_over == 2)) {
                return static_cast<int>((state.frame / 16u) % 2u);
            }
        }
        return -1;
    };

    draw_fighter_sprite(
        renderer, assets.fighters[first], assets.fighters_ext[first],
        state.fighters[first], cam_x, hitstop_flash, win_pose_for(first)
    );
    draw_fighter_sprite(
        renderer, assets.fighters[second], assets.fighters_ext[second],
        state.fighters[second], cam_x, hitstop_flash, win_pose_for(second)
    );

    // 4. Real SNES Knockdown Ground Dust & Spinning Yellow Dizzy Chicks from fx_atlas!
    if (assets.fx_atlas) {
        SDL_SetTextureColorMod(assets.fx_atlas, 255, 255, 255);
        for (int i = 0; i < 2; ++i) {
            const auto& f = state.fighters[i];
            const int fx = sf2::core::to_px(f.x) - cam_x;
            const int fy = sf2::core::to_px(f.y);

            // Ground dust puff when slammed onto the floor!
            if (f.action == sf2::core::FighterAction::Knockdown &&
                fy >= sf2::core::to_px(sf2::core::kGroundY) - 2 &&
                f.action_frame >= 1 && f.action_frame < 16) {
                const int df = (f.action_frame < 8) ? 0 : 1;
                SDL_Rect dsrc{df * 32, 192, 32, 32};
                SDL_Rect ddstL{fx - 34, fy - 24, 32, 32};
                SDL_Rect ddstR{fx + 4,  fy - 24, 32, 32};
                SDL_RenderCopy(renderer, assets.fx_atlas, &dsrc, &ddstL);
                SDL_RenderCopyEx(renderer, assets.fx_atlas, &dsrc, &ddstR, 0.0, nullptr, SDL_FLIP_HORIZONTAL);
            }

            // Orbiting real SNES Yellow Dizzy Chicks overhead when stunned!
            if (f.action == sf2::core::FighterAction::Dizzy) {
                const int head_y = fy - 106;
                for (int s = 0; s < 3; ++s) {
                    const int phase = static_cast<int>((state.frame * 5u + static_cast<uint32_t>(s) * 20u) % 60u);
                    const int ox = (phase < 30) ? (phase - 15) : (45 - phase);
                    const int oy = (phase < 30) ? -2 : 3;
                    const int cf = static_cast<int>(((state.frame / 6u) + static_cast<uint32_t>(s)) % 2u);
                    SDL_Rect csrc{192 + cf * 32, 96, 32, 32};
                    SDL_Rect cdst{fx + ox - 16, head_y + oy, 32, 32};
                    SDL_RenderCopy(renderer, assets.fx_atlas, &csrc, &cdst);
                }
            }
        }
    }

    // 5. All 5 Real Signature SNES Projectiles (Hadouken, Sonic Boom, Yoga Fire, Tiger Shot, Kikoken)
    for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
        const sf2::core::ProjectileState& p = state.projectiles[i];
        if (!p.active) {
            continue;
        }
        const SDL_Rect box = to_screen_rect(sf2::core::sim_get_projectile_box(p), cam_x);
        const int fidx = static_cast<int>((state.frame / 3u) % 2u);
        if (assets.fx_atlas) {
            SDL_SetTextureColorMod(assets.fx_atlas, 255, 255, 255);
            int cell_x = 0;
            int cell_y = 0;
            switch (p.move_id) {
                case sf2::core::MoveId::SonicBoom:
                    cell_x = 128 + fidx * 64;
                    cell_y = 0;
                    break;
                case sf2::core::MoveId::YogaFire:
                    cell_x = fidx * 64;
                    cell_y = 48;
                    break;
                case sf2::core::MoveId::TigerShot:
                    cell_x = 128 + fidx * 64;
                    cell_y = 48;
                    break;
                case sf2::core::MoveId::Kikoken:
                    cell_x = fidx * 64;
                    cell_y = 96;
                    break;
                default:  // Hadouken
                    cell_x = fidx * 64;
                    cell_y = 0;
                    break;
            }
            SDL_Rect src{cell_x, cell_y, 64, 48};
            SDL_Rect dst{box.x + box.w / 2 - 32, box.y + box.h / 2 - 24, 64, 48};
            SDL_RenderCopyEx(
                renderer,
                assets.fx_atlas,
                &src,
                &dst,
                0.0,
                nullptr,
                (p.vx < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE
            );
        } else if (assets.hadouken) {
            SDL_Rect src{fidx * 56, 0, 56, 40};
            SDL_Rect dst{box.x - 16, box.y - 11, 56, 40};
            SDL_RenderCopyEx(
                renderer,
                assets.hadouken,
                &src,
                &dst,
                0.0,
                nullptr,
                (p.vx < 0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE
            );
        }
        if (show_hitboxes) {
            SDL_SetRenderDrawColor(renderer, 255, 75, 75, 255);
            SDL_RenderDrawRect(renderer, &box);
        }
    }

    // 6. Real SNES Hitsparks (Light & Heavy) and Golden Starburst Blockspark from fx_atlas!
    if (state.spark_timer > 0 && state.spark_type != 0 && assets.fx_atlas) {
        const int sx = sf2::core::to_px(state.spark_x) - cam_x;
        const int sy = sf2::core::to_px(state.spark_y);
        const int age = 10 - static_cast<int>(state.spark_timer);  // 0..9
        SDL_Rect ssrc{0, 144, 32, 32};
        if (state.spark_type == 2) {
            // Blockspark: 3-stage golden starburst (cells 4, 5, 6 at x = 128, 160, 192)
            const int stage = (age < 3) ? 0 : ((age < 6) ? 1 : 2);
            ssrc.x = 128 + stage * 32;
        } else if (state.spark_type == 1) {
            // Heavy / Special Hitspark: large cyan-green starburst (cells 2, 3 at x = 64, 96)
            ssrc.x = (age < 4) ? 64 : 96;
        } else {
            // Light Hitspark: crisp small cyan-green spark (cells 0, 1 at x = 0, 32)
            ssrc.x = (age < 4) ? 0 : 32;
        }
        SDL_SetTextureColorMod(assets.fx_atlas, 255, 255, 255);
        SDL_Rect sdst{sx - 18, sy - 18, 36, 36};
        SDL_RenderCopy(renderer, assets.fx_atlas, &ssrc, &sdst);
    }

    // 7. Optional Debug Hitbox Overlay (toggled via L + R)
    if (show_hitboxes) {
        draw_hitbox_overlay(renderer, state.fighters[0], cam_x);
        draw_hitbox_overlay(renderer, state.fighters[1], cam_x);
    }

    // 8. Official SNES HUD + Combo badge + Debug Input History
    draw_hud(renderer, assets.hud_atlas, assets.p1_hud_name, state, dummy_mode, show_hitboxes);

    if (state.combo_count[0] >= 2) {
        char cb[16] = {};
        std::snprintf(cb, sizeof(cb), "%u HIT!", static_cast<unsigned>(state.combo_count[0]));
        SDL_SetRenderDrawColor(renderer, 255, 225, 48, 255);
        draw_pixel_text(renderer, cb, 36, 56, 2);
    }

    if (show_hitboxes) {
        const auto& buf = state.fighters[0].input_buffer;
        for (uint8_t age = 0; age < buf.count && age < 8; ++age) {
            const auto in = buf.get(age);
            const uint8_t dir = sf2::core::to_numpad_dir(in, state.fighters[0].facing);
            char row[16] = {};
            std::snprintf(
                row, sizeof(row), "%u %c%c",
                static_cast<unsigned>(dir),
                in.has(sf2::core::kAnyPunchMask) ? 'P' : '.',
                in.has(sf2::core::kAnyKickMask)  ? 'K' : '.'
            );
            SDL_SetRenderDrawColor(renderer, 140, 235, 165, 220);
            draw_pixel_text(renderer, row, 10, 88 + age * 10, 1);
        }
    }

    SDL_RenderPresent(renderer);
}

}  // namespace sf2::render
