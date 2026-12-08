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
        case sf2::core::FighterAction::Knockdown:
            return 12;
        case sf2::core::FighterAction::Hitstun:
            return 11;
        case sf2::core::FighterAction::Blockstun:
            return 10;
        case sf2::core::FighterAction::Jump:
            return 5;
        case sf2::core::FighterAction::Crouch:
            return 4;
        case sf2::core::FighterAction::Attack: {
            const sf2::core::MoveDef& m = sf2::core::get_move_def(f.current_move);
            const bool active = (f.action_frame >= m.startup_frames) &&
                                (f.action_frame < static_cast<uint16_t>(m.startup_frames + m.active_frames));
            switch (f.current_move) {
                case sf2::core::MoveId::Hadouken:
                case sf2::core::MoveId::SonicBoom:
                case sf2::core::MoveId::Kikoken:
                case sf2::core::MoveId::YogaFire:
                case sf2::core::MoveId::TigerShot:          return 9;
                case sf2::core::MoveId::Shoryuken:
                case sf2::core::MoveId::FlashKick:
                case sf2::core::MoveId::FlyingBarcelona:
                case sf2::core::MoveId::SpinningPiledriver: return 14;
                case sf2::core::MoveId::Tatsumaki:
                case sf2::core::MoveId::SumoHeadbutt:
                case sf2::core::MoveId::RollingAttack:
                case sf2::core::MoveId::DashStraight:
                case sf2::core::MoveId::PsychoCrusher:      return 15;
                case sf2::core::MoveId::LightningLegs:      return ((f.action_frame / 3) % 2 == 0) ? 13 : 8;
                case sf2::core::MoveId::StandKick:
                case sf2::core::MoveId::JumpKick:           return 13;
                case sf2::core::MoveId::CrouchKick:         return active ? 8 : 4;
                case sf2::core::MoveId::CrouchPunch:        return active ? 7 : 4;
                case sf2::core::MoveId::JumpPunch:          return 7;
                case sf2::core::MoveId::Throw:              return 9;
                default:                                    return active ? 7 : 6;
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
    const bool flip_left = (f.facing < 0);

    SDL_Rect dst{
        fx - (flip_left ? kAnchorXLeft : kAnchorXRight),
        fy - kAnchorY,
        kCellSize,
        kCellSize
    };

    // Subtle flash tint during hitstop impact
    if (hitstop_flash &&
        (f.action == sf2::core::FighterAction::Hitstun || f.action == sf2::core::FighterAction::Blockstun)) {
        SDL_SetTextureColorMod(sheet, 255, 190, 190);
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

    // 1. Stage background with smooth parallax scroll across 768px arena
    if (assets.stage) {
        const int parallax_shift = -(cam_x - (sf2::core::kStageWidth - sf2::core::kViewportWidth) / 2) / 3;
        SDL_Rect bg_dst{parallax_shift - 60, 0, sf2::core::kViewportWidth + 120, sf2::core::kViewportHeight};
        SDL_RenderCopy(renderer, assets.stage, nullptr, &bg_dst);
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

    // 3. Projectiles (Hadouken)
    for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
        const sf2::core::ProjectileState& p = state.projectiles[i];
        if (!p.active) {
            continue;
        }
        const SDL_Rect box = to_screen_rect(sf2::core::sim_get_projectile_box(p), cam_x);
        if (assets.hadouken) {
            const int fidx = static_cast<int>((state.frame / 4) % 2);
            SDL_Rect src{fidx * 32, 0, 32, 32};
            SDL_Rect dst{box.x - 4, box.y - 7, 32, 32};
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

    // 4. Optional Debug Hitbox Overlay (toggled via L + R)
    if (show_hitboxes) {
        draw_hitbox_overlay(renderer, state.fighters[0], cam_x);
        draw_hitbox_overlay(renderer, state.fighters[1], cam_x);
    }

    // 5. HUD
    draw_hud(renderer, state, dummy_mode, show_hitboxes);

    SDL_RenderPresent(renderer);
}

}  // namespace sf2::render
