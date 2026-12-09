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

constexpr uint16_t kDigitGlyphs[10] = {
    0b111'101'101'101'111,  // 0
    0b010'110'010'010'111,  // 1
    0b111'001'111'100'111,  // 2
    0b111'001'111'001'111,  // 3
    0b101'101'111'001'001,  // 4
    0b111'100'111'001'111,  // 5
    0b111'100'111'101'111,  // 6
    0b111'001'001'001'001,  // 7
    0b111'101'111'101'111,  // 8
    0b111'101'111'001'111,  // 9
};

SDL_Rect to_screen_rect(const sf2::core::Rect& r, int cam_x) {
    return SDL_Rect{
        sf2::core::to_px(r.x) - cam_x,
        sf2::core::to_px(r.y),
        sf2::core::to_px(r.w),
        sf2::core::to_px(r.h)
    };
}

void draw_digit(SDL_Renderer* r, int digit, int x, int y, int scale) {
    if (digit < 0 || digit > 9) {
        return;
    }
    const uint16_t bits = kDigitGlyphs[digit];
    for (int row = 0; row < 5; ++row) {
        for (int col = 0; col < 3; ++col) {
            const int bit_idx = (4 - row) * 3 + (2 - col);
            if ((bits & (1u << bit_idx)) != 0) {
                SDL_Rect px{x + col * scale, y + row * scale, scale, scale};
                SDL_RenderFillRect(r, &px);
            }
        }
    }
}

int select_fighter_frame(const sf2::core::FighterState& f) {
    switch (f.action) {
        case sf2::core::FighterAction::Knockdown: {
            // Flying back in the air -> flat on ground -> getting back up!
            const int fy_px = sf2::core::to_px(f.y);
            if (fy_px < sf2::core::to_px(sf2::core::kGroundY) - 6) {
                return 11;  // Airborne knockback pose
            }
            if (f.action_frame > 34) {
                return 4;   // Rising back up (crouch recovery)
            }
            return 12;      // Flat on the ground!
        }
        case sf2::core::FighterAction::Dizzy:
            return ((f.action_frame / 10) % 2 == 0) ? 11 : 0;
        case sf2::core::FighterAction::Hitstun:
            return (f.action_frame < 3) ? 11 : ((f.action_frame / 6) % 2 == 0 ? 11 : 10);
        case sf2::core::FighterAction::Blockstun:
            return 10;
        case sf2::core::FighterAction::Jump:
            return 5;
        case sf2::core::FighterAction::Crouch:
            return 4;
        case sf2::core::FighterAction::Attack: {
            const sf2::core::MoveDef& m = sf2::core::get_move_def(f.current_move);
            const bool startup = (f.action_frame < m.startup_frames);
            const bool active = (f.action_frame >= m.startup_frames) &&
                                (f.action_frame < static_cast<uint16_t>(m.startup_frames + m.active_frames));
            switch (f.current_move) {
                case sf2::core::MoveId::Hadouken:
                case sf2::core::MoveId::SonicBoom:
                case sf2::core::MoveId::Kikoken:
                case sf2::core::MoveId::YogaFire:
                case sf2::core::MoveId::TigerShot:
                    // Multi-stage projectile animation: charge/coil back -> thrust palms forward!
                    return startup ? 6 : 9;
                case sf2::core::MoveId::Shoryuken:
                case sf2::core::MoveId::FlashKick:
                case sf2::core::MoveId::FlyingBarcelona:
                case sf2::core::MoveId::SpinningPiledriver:
                    // Crouch coil -> rising uppercut -> aerial descent!
                    if (startup) return 4;
                    return active ? 14 : 5;
                case sf2::core::MoveId::Tatsumaki:
                case sf2::core::MoveId::RollingAttack:
                case sf2::core::MoveId::PsychoCrusher:
                    return startup ? 5 : 15;
                case sf2::core::MoveId::SumoHeadbutt:
                case sf2::core::MoveId::DashStraight:
                    return startup ? 4 : (active ? 15 : 6);
                case sf2::core::MoveId::LightningLegs:
                    return ((f.action_frame / 2) % 2 == 0) ? 13 : 8;
                case sf2::core::MoveId::StandKick:
                    return active ? 13 : 6;
                case sf2::core::MoveId::JumpKick:
                    return active ? 13 : 5;
                case sf2::core::MoveId::CrouchKick:
                    return active ? 8 : 4;
                case sf2::core::MoveId::CrouchPunch:
                    return active ? 7 : 4;
                case sf2::core::MoveId::JumpPunch:
                    return active ? 7 : 5;
                case sf2::core::MoveId::Throw:
                    return startup ? 6 : 9;
                default:
                    return active ? 7 : 6;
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

void draw_fighter_sprite(
    SDL_Renderer* r,
    SDL_Texture* sheet,
    const sf2::core::FighterState& f,
    int cam_x,
    bool hitstop_flash
) {
    if (!sheet) {
        return;
    }
    const int idx = select_fighter_frame(f);
    SDL_Rect src{
        (idx % kSheetCols) * kCellSize,
        (idx / kSheetCols) * kCellSize,
        kCellSize,
        kCellSize
    };

    const int fx = sf2::core::to_px(f.x) - cam_x;
    const int fy = sf2::core::to_px(f.y);
    bool flip_left = (f.facing < 0);

    // Spinning animation for Tatsumaki / RollingAttack / PsychoCrusher + damage shake + Chun-Li Lightning Legs blur!
    int lunge_x = 0;
    int shake_y = 0;
    bool show_ki_charge = false;
    bool show_lightning_legs_fx = false;
    if (f.action == sf2::core::FighterAction::Hitstun) {
        // Visceral hitstun recoil & shake!
        if (f.action_frame < 10) {
            lunge_x = ((f.action_frame % 2u) == 0u ? -4 : 4) - f.facing * 4;
            shake_y = (f.action_frame < 4) ? -2 : 0;
        } else {
            lunge_x = -f.facing * 2;
        }
    } else if (f.action == sf2::core::FighterAction::Blockstun) {
        // Guard pushback tremor
        if (f.action_frame < 6) {
            lunge_x = ((f.action_frame % 2u) == 0u ? -2 : 2) - f.facing * 3;
        }
    } else if (f.action == sf2::core::FighterAction::Dizzy) {
        // Staggering left-right sway while dizzy
        lunge_x = ((f.action_frame / 8u) % 2u == 0u) ? -3 : 3;
    } else if (f.action == sf2::core::FighterAction::Attack) {
        const sf2::core::MoveDef& m = sf2::core::get_move_def(f.current_move);
        if (f.current_move == sf2::core::MoveId::Tatsumaki ||
            f.current_move == sf2::core::MoveId::RollingAttack ||
            f.current_move == sf2::core::MoveId::PsychoCrusher) {
            if (((f.action_frame / 4u) % 2u) == 1u) {
                flip_left = !flip_left;
            }
        } else if (f.current_move == sf2::core::MoveId::LightningLegs) {
            if (f.action_frame >= m.startup_frames &&
                f.action_frame < static_cast<uint16_t>(m.startup_frames + m.active_frames)) {
                show_lightning_legs_fx = true;
            }
        } else if (f.current_move == sf2::core::MoveId::Hadouken ||
                   f.current_move == sf2::core::MoveId::SonicBoom ||
                   f.current_move == sf2::core::MoveId::Kikoken ||
                   f.current_move == sf2::core::MoveId::YogaFire ||
                   f.current_move == sf2::core::MoveId::TigerShot) {
            if (f.action_frame < m.startup_frames) {
                lunge_x = -f.facing * 5;  // Coil back while charging ki!
                show_ki_charge = true;
            } else {
                lunge_x = f.facing * 5;   // Thrust palms forward on release!
            }
        }
    }

    SDL_Rect dst{
        fx + lunge_x - (flip_left ? kAnchorXLeft : kAnchorXRight),
        fy + shake_y - kAnchorY,
        kCellSize,
        kCellSize
    };

    // Subtle flash tint during hitstop impact & hitstun
    if (hitstop_flash && f.action == sf2::core::FighterAction::Hitstun) {
        SDL_SetTextureColorMod(sheet, 255, 130, 130);
    } else if (hitstop_flash && f.action == sf2::core::FighterAction::Blockstun) {
        SDL_SetTextureColorMod(sheet, 160, 215, 255);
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

    // Classic SF2 Chun-Li Lightning Legs rapid multi-kick blur streaks (high / mid / low)!
    if (show_lightning_legs_fx) {
        const int dir = f.facing;
        for (int k = 0; k < 3; ++k) {
            const int phase = static_cast<int>((f.action_frame + k * 2) % 6);
            if (phase < 4) {
                const int ky = fy - 24 - k * 16 + ((phase % 2) * 3);
                const int len = 26 + phase * 6;
                const int kx = (dir > 0) ? (fx + 14) : (fx - 14 - len);
                SDL_SetRenderDrawColor(r, 140, 215, 255, 175);
                SDL_Rect streak{kx, ky, len, 7};
                SDL_RenderFillRect(r, &streak);
                SDL_SetRenderDrawColor(r, 255, 255, 255, 225);
                SDL_Rect tip{(dir > 0) ? (kx + len - 10) : kx, ky + 1, 10, 5};
                SDL_RenderFillRect(r, &tip);
            }
        }
    }

    // Ground impact dust puffs when slammed down into Knockdown!
    if (f.action == sf2::core::FighterAction::Knockdown &&
        fy >= sf2::core::to_px(sf2::core::kGroundY) - 4 &&
        f.action_frame < 12) {
        const int spread = 12 + static_cast<int>(f.action_frame) * 3;
        SDL_SetRenderDrawColor(r, 235, 228, 210, 170);
        SDL_Rect dust_l{fx - spread - 10, fy - 10, 14, 10};
        SDL_Rect dust_r{fx + spread - 4, fy - 10, 14, 10};
        SDL_RenderFillRect(r, &dust_l);
        SDL_RenderFillRect(r, &dust_r);
    }

    // Glowing ki charge orb between palms during Hadouken / projectile startup!
    if (show_ki_charge) {
        const int ki_x = fx - f.facing * 12;
        const int ki_y = fy - 48;
        const int rad = 5 + static_cast<int>((f.action_frame * 2u) % 7u);
        SDL_SetRenderDrawColor(r, 64, 184, 255, 195);
        SDL_Rect outer{ki_x - rad, ki_y - rad, rad * 2, rad * 2};
        SDL_RenderFillRect(r, &outer);
        SDL_SetRenderDrawColor(r, 240, 252, 255, 240);
        SDL_Rect core{ki_x - rad / 2, ki_y - rad / 2, rad, rad};
        SDL_RenderFillRect(r, &core);
    }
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
    const sf2::core::GameState& state,
    sf2::platform::DummyMode dummy_mode,
    bool show_hitboxes
) {
    constexpr int kBarW = 186;
    constexpr int kBarH = 14;
    constexpr int kBarY = 14;
    constexpr int kMarginX = 20;

    // P1 health bar
    const int p1_max = (state.fighters[0].max_health > 0) ? state.fighters[0].max_health : sf2::core::kMaxHealth;
    const int p1_fill = (state.fighters[0].health * kBarW) / p1_max;
    SDL_Rect p1_bg{kMarginX, kBarY, kBarW, kBarH};
    SDL_SetRenderDrawColor(r, 155, 28, 34, 240);
    SDL_RenderFillRect(r, &p1_bg);
    if (p1_fill > 0) {
        SDL_Rect p1_hp{kMarginX + (kBarW - p1_fill), kBarY, p1_fill, kBarH};
        SDL_SetRenderDrawColor(r, 242, 205, 42, 255);
        SDL_RenderFillRect(r, &p1_hp);
    }
    SDL_SetRenderDrawColor(r, 245, 245, 250, 255);
    SDL_RenderDrawRect(r, &p1_bg);

    // P2 health bar
    const int p2_x = sf2::core::kViewportWidth - kMarginX - kBarW;
    const int p2_max = (state.fighters[1].max_health > 0) ? state.fighters[1].max_health : sf2::core::kMaxHealth;
    const int p2_fill = (state.fighters[1].health * kBarW) / p2_max;
    SDL_Rect p2_bg{p2_x, kBarY, kBarW, kBarH};
    SDL_SetRenderDrawColor(r, 155, 28, 34, 240);
    SDL_RenderFillRect(r, &p2_bg);
    if (p2_fill > 0) {
        SDL_Rect p2_hp{p2_x, kBarY, p2_fill, kBarH};
        SDL_SetRenderDrawColor(r, 242, 205, 42, 255);
        SDL_RenderFillRect(r, &p2_hp);
    }
    SDL_SetRenderDrawColor(r, 245, 245, 250, 255);
    SDL_RenderDrawRect(r, &p2_bg);

    // Fighter names + Round win pips under health bars
    const char* p1_name = sf2::core::get_fighter_profile(state.fighters[0].character).name;
    const char* p2_name = sf2::core::get_fighter_profile(state.fighters[1].character).name;
    SDL_SetRenderDrawColor(r, 255, 245, 215, 255);
    draw_pixel_text(r, p1_name, kMarginX, kBarY + kBarH + 5, 2);
    const int p2_nw = measure_pixel_text(p2_name, 2);
    draw_pixel_text(r, p2_name, p2_x + kBarW - p2_nw, kBarY + kBarH + 5, 2);

    for (int pip = 0; pip < 2; ++pip) {
        // P1 pips (near center left)
        SDL_Rect p1_pip{kMarginX + kBarW - 14 - pip * 14, kBarY + kBarH + 5, 10, 8};
        SDL_SetRenderDrawColor(r, (state.rounds_won[0] > pip) ? 255 : 50, (state.rounds_won[0] > pip) ? 215 : 55, (state.rounds_won[0] > pip) ? 45 : 70, 255);
        SDL_RenderFillRect(r, &p1_pip);
        // P2 pips (near center right)
        SDL_Rect p2_pip{p2_x + 4 + pip * 14, kBarY + kBarH + 5, 10, 8};
        SDL_SetRenderDrawColor(r, (state.rounds_won[1] > pip) ? 255 : 50, (state.rounds_won[1] > pip) ? 215 : 55, (state.rounds_won[1] > pip) ? 45 : 70, 255);
        SDL_RenderFillRect(r, &p2_pip);
    }

    // Round timer (2 crisp digits with shadow)
    const int seconds = static_cast<int>((state.round_timer_frames + 59) / 60);
    const int clamped_sec = (seconds > 99) ? 99 : seconds;
    SDL_SetRenderDrawColor(r, 20, 18, 28, 220);
    draw_digit(r, clamped_sec / 10, sf2::core::kViewportWidth / 2 - 13, 13, 3);
    draw_digit(r, clamped_sec % 10, sf2::core::kViewportWidth / 2 + 5, 13, 3);
    SDL_SetRenderDrawColor(r, 255, 232, 85, 255);
    draw_digit(r, clamped_sec / 10, sf2::core::kViewportWidth / 2 - 14, 12, 3);
    draw_digit(r, clamped_sec % 10, sf2::core::kViewportWidth / 2 + 4, 12, 3);

    // Center Round / Fight / K.O. / Match Over banners
    const char* banner_text = nullptr;
    char round_buf[16] = {};
    if (state.round_phase == sf2::core::RoundPhase::Intro) {
        if (state.phase_timer > 30) {
            std::snprintf(round_buf, sizeof(round_buf), "ROUND %u", static_cast<unsigned>(state.round_number));
            banner_text = round_buf;
        } else {
            banner_text = "FIGHT!";
        }
    } else if (state.round_phase == sf2::core::RoundPhase::KoSlowMo) {
        banner_text = "K.O.!";
    } else if (state.round_phase == sf2::core::RoundPhase::RoundEnd) {
        banner_text = (state.round_over == 1) ? "1P WINS" : ((state.round_over == 2) ? "2P WINS" : "DRAW");
    } else if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
        banner_text = (state.rounds_won[0] >= 2) ? "1P VICTORY!" : "2P VICTORY!";
    }

    if (banner_text) {
        const int bw = measure_pixel_text(banner_text, 4);
        const int bx = (sf2::core::kViewportWidth - bw) / 2;
        SDL_SetRenderDrawColor(r, 15, 15, 24, 210);
        draw_pixel_text(r, banner_text, bx + 2, 92, 4);
        SDL_SetRenderDrawColor(r, 255, 215, 55, 255);
        draw_pixel_text(r, banner_text, bx, 90, 4);

        if (state.round_phase == sf2::core::RoundPhase::MatchOver) {
            const char* sub = "START: SELECT   X: REMATCH";
            const int sw = measure_pixel_text(sub, 2);
            SDL_SetRenderDrawColor(r, 240, 245, 255, 255);
            draw_pixel_text(r, sub, (sf2::core::kViewportWidth - sw) / 2, 132, 2);
        }
    }

    // Bottom-right P2 mode dots (4 modes: CPU / Idle / AutoBlock / ControlP2)
    for (int i = 0; i < 4; ++i) {
        const bool active = (static_cast<int>(dummy_mode) == i);
        if (i == 0) {
            SDL_SetRenderDrawColor(r, active ? 255 : 90, active ? 205 : 70, active ? 50 : 25, 230);
        } else if (i == 1) {
            SDL_SetRenderDrawColor(r, active ? 200 : 60, active ? 205 : 65, active ? 215 : 80, 230);
        } else if (i == 2) {
            SDL_SetRenderDrawColor(r, active ? 60 : 30, active ? 225 : 80, active ? 240 : 90, 230);
        } else {
            SDL_SetRenderDrawColor(r, active ? 245 : 90, active ? 110 : 45, active ? 80 : 40, 230);
        }
        SDL_Rect dot{sf2::core::kViewportWidth - 76 + i * 16, sf2::core::kViewportHeight - 14, 10, 7};
        SDL_RenderFillRect(r, &dot);
    }

    // Tiny green dot when hitbox overlay is active
    if (show_hitboxes) {
        SDL_SetRenderDrawColor(r, 80, 235, 120, 240);
        SDL_Rect dbg{16, sf2::core::kViewportHeight - 14, 10, 7};
        SDL_RenderFillRect(r, &dbg);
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

    // 1. Stage background with smooth parallax + classic SF2 floor perspective line-scroll!
    if (assets.stage) {
        const int cam_delta = cam_x - (sf2::core::kStageWidth - sf2::core::kViewportWidth) / 2;
        // Upper sky/walls (parallax 1/3)
        SDL_Rect sky_src{0, 0, 480, 228};
        SDL_Rect sky_dst{-cam_delta / 3 - 56, 0, sf2::core::kViewportWidth + 112, 228};
        SDL_RenderCopy(renderer, assets.stage, &sky_src, &sky_dst);

        // Classic SF2 floor perspective strips (progressively faster scroll toward bottom!)
        for (int s = 0; s < 4; ++s) {
            const int sy = 228 + s * 11;
            const int sh = (s == 3) ? (272 - sy) : 11;
            const int shift = -(cam_delta * (4 + s * 2)) / 10;
            SDL_Rect fsrc{0, sy, 480, sh};
            SDL_Rect fdst{shift - 96, sy, sf2::core::kViewportWidth + 192, sh};
            SDL_RenderCopy(renderer, assets.stage, &fsrc, &fdst);
        }
    } else {
        SDL_SetRenderDrawColor(renderer, 18, 22, 34, 255);
        SDL_RenderClear(renderer);
    }

    // 2. Fighters (draw defender first so attacker's punch/kick renders cleanly on top)
    const bool hitstop_flash = (state.hitstop_frames > 0);
    const int first = (state.fighters[0].action == sf2::core::FighterAction::Attack) ? 1 : 0;
    const int second = 1 - first;

    draw_fighter_sprite(renderer, assets.fighters[first], state.fighters[first], cam_x, hitstop_flash);
    draw_fighter_sprite(renderer, assets.fighters[second], state.fighters[second], cam_x, hitstop_flash);

    // Spinning Dizzy stars overhead when stunned!
    for (int i = 0; i < 2; ++i) {
        if (state.fighters[i].action == sf2::core::FighterAction::Dizzy) {
            const int fx = sf2::core::to_px(state.fighters[i].x) - cam_x;
            const int fy = sf2::core::to_px(state.fighters[i].y) - 96;
            for (int s = 0; s < 3; ++s) {
                const int phase = static_cast<int>((state.frame * 6 + s * 20) % 60);
                const int ox = (phase < 30) ? (phase - 15) : (45 - phase);
                SDL_SetRenderDrawColor(renderer, 255, 232, 60, 255);
                SDL_Rect star{fx + ox - 2, fy + (s % 2) * 4, 5, 5};
                SDL_RenderFillRect(renderer, &star);
            }
        }
    }

    // 3. Projectiles (Hadouken)
    for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
        const sf2::core::ProjectileState& p = state.projectiles[i];
        if (!p.active) {
            continue;
        }
        const SDL_Rect box = to_screen_rect(sf2::core::sim_get_projectile_box(p), cam_x);
        if (assets.hadouken) {
            // Distinct authentic color tint per signature projectile!
            switch (p.move_id) {
                case sf2::core::MoveId::SonicBoom:
                    SDL_SetTextureColorMod(assets.hadouken, 255, 232, 65);   // Golden crescent
                    break;
                case sf2::core::MoveId::YogaFire:
                    SDL_SetTextureColorMod(assets.hadouken, 255, 115, 42);   // Flaming orange-red
                    break;
                case sf2::core::MoveId::TigerShot:
                    SDL_SetTextureColorMod(assets.hadouken, 255, 175, 55);   // Fiery gold
                    break;
                case sf2::core::MoveId::Kikoken:
                    SDL_SetTextureColorMod(assets.hadouken, 145, 245, 255);  // Bright cyan orb
                    break;
                default:
                    SDL_SetTextureColorMod(assets.hadouken, 255, 255, 255);  // Classic blue Hadouken
                    break;
            }
            const int fidx = static_cast<int>((state.frame / 3) % 2);
            // Exact real SNES Hadouken 2-frame sprite sheet (112x40 = 2 frames of 56x40)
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

    // 3b. Authentic SF2 Hit Spark (orange/yellow/white burst) & Block Spark (cyan/white ring)
    if (state.spark_timer > 0 && state.spark_type != 0) {
        const int sx = sf2::core::to_px(state.spark_x) - cam_x;
        const int sy = sf2::core::to_px(state.spark_y);
        const int rad = 6 + static_cast<int>(10 - state.spark_timer) * 2;
        if (state.spark_type == 1) {
            SDL_SetRenderDrawColor(renderer, 255, 115, 28, 220);
            SDL_Rect outer{sx - rad, sy - rad / 2, rad * 2, rad};
            SDL_Rect outer2{sx - rad / 2, sy - rad, rad, rad * 2};
            SDL_RenderFillRect(renderer, &outer);
            SDL_RenderFillRect(renderer, &outer2);
            SDL_SetRenderDrawColor(renderer, 255, 242, 130, 245);
            SDL_Rect core{sx - rad / 2, sy - rad / 2, rad, rad};
            SDL_RenderFillRect(renderer, &core);
        } else {
            SDL_SetRenderDrawColor(renderer, 65, 225, 255, 210);
            SDL_Rect ring{sx - rad, sy - rad, rad * 2, rad * 2};
            SDL_RenderDrawRect(renderer, &ring);
            SDL_Rect inner{sx - rad / 2, sy - rad / 2, rad, rad};
            SDL_SetRenderDrawColor(renderer, 220, 250, 255, 235);
            SDL_RenderFillRect(renderer, &inner);
        }
    }

    // 4. Optional Debug Hitbox Overlay (toggled via L + R)
    if (show_hitboxes) {
        draw_hitbox_overlay(renderer, state.fighters[0], cam_x);
        draw_hitbox_overlay(renderer, state.fighters[1], cam_x);
    }

    // 5. HUD + Combo counter + Training Input History strip
    draw_hud(renderer, state, dummy_mode, show_hitboxes);

    // Score display at very top
    char sc1[16] = {};
    std::snprintf(sc1, sizeof(sc1), "%06u", static_cast<unsigned>(state.score[0]));
    SDL_SetRenderDrawColor(renderer, 240, 242, 255, 255);
    draw_pixel_text(renderer, sc1, 20, 4, 1);

    // Combo counter badge
    if (state.combo_count[0] >= 2) {
        char cb[16] = {};
        std::snprintf(cb, sizeof(cb), "%u HIT!", static_cast<unsigned>(state.combo_count[0]));
        SDL_SetRenderDrawColor(renderer, 255, 225, 48, 255);
        draw_pixel_text(renderer, cb, 24, 62, 2);
    }

    // Training Input History strip when Hitbox/Debug overlay is active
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
            draw_pixel_text(renderer, row, 10, 88 + age * 12, 1);
        }
    }

    SDL_RenderPresent(renderer);
}

}  // namespace sf2::render
