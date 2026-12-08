#include "render/sprite_renderer.h"

#include "core/fixed.h"
#include "core/move_table.h"
#include "core/simulation.h"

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
                case sf2::core::MoveId::Hadouken:    return 9;
                case sf2::core::MoveId::Shoryuken:   return 14;
                case sf2::core::MoveId::Tatsumaki:   return 15;
                case sf2::core::MoveId::StandKick:
                case sf2::core::MoveId::JumpKick:    return 13;
                case sf2::core::MoveId::CrouchKick:  return active ? 8 : 4;
                case sf2::core::MoveId::CrouchPunch: return active ? 7 : 4;
                case sf2::core::MoveId::JumpPunch:   return 7;
                case sf2::core::MoveId::Throw:       return 9;
                default:                             return active ? 7 : 6;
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
    const int p1_fill = (state.fighters[0].health * kBarW) / sf2::core::kMaxHealth;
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
    const int p2_fill = (state.fighters[1].health * kBarW) / sf2::core::kMaxHealth;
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

    // Round timer (2 crisp digits with shadow)
    const int seconds = static_cast<int>((state.round_timer_frames + 59) / 60);
    const int clamped_sec = (seconds > 99) ? 99 : seconds;
    SDL_SetRenderDrawColor(r, 20, 18, 28, 220);
    draw_digit(r, clamped_sec / 10, sf2::core::kViewportWidth / 2 - 13, 13, 3);
    draw_digit(r, clamped_sec % 10, sf2::core::kViewportWidth / 2 + 5, 13, 3);
    SDL_SetRenderDrawColor(r, 255, 232, 85, 255);
    draw_digit(r, clamped_sec / 10, sf2::core::kViewportWidth / 2 - 14, 12, 3);
    draw_digit(r, clamped_sec % 10, sf2::core::kViewportWidth / 2 + 4, 12, 3);

    // Round over banner
    if (state.round_over != 0) {
        SDL_Rect banner{sf2::core::kViewportWidth / 2 - 52, 42, 104, 12};
        if (state.round_over == 1) {
            SDL_SetRenderDrawColor(r, 60, 155, 255, 225);
        } else if (state.round_over == 2) {
            SDL_SetRenderDrawColor(r, 235, 70, 70, 225);
        } else {
            SDL_SetRenderDrawColor(r, 230, 205, 60, 225);
        }
        SDL_RenderFillRect(r, &banner);
    }

    // Bottom-right P2 dummy mode dots
    for (int i = 0; i < 3; ++i) {
        const bool active = (static_cast<int>(dummy_mode) == i);
        if (i == 0) {
            SDL_SetRenderDrawColor(r, active ? 200 : 60, active ? 205 : 65, active ? 215 : 80, 230);
        } else if (i == 1) {
            SDL_SetRenderDrawColor(r, active ? 60 : 30, active ? 225 : 80, active ? 240 : 90, 230);
        } else {
            SDL_SetRenderDrawColor(r, active ? 245 : 90, active ? 110 : 45, active ? 80 : 40, 230);
        }
        SDL_Rect dot{sf2::core::kViewportWidth - 62 + i * 16, sf2::core::kViewportHeight - 14, 10, 7};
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
