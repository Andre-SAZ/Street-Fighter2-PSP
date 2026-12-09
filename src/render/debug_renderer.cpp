#include "render/debug_renderer.h"

#include "core/fixed.h"
#include "core/simulation.h"
#include "platform/video_sdl.h"

#include <cstdint>

namespace sf2::render {

namespace {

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
    if (digit < 0 || digit > 9) return;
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

void draw_stage(SDL_Renderer* r, int cam_x) {
    const int ground_y = sf2::core::to_px(sf2::core::kGroundY);
    const int left_wall = sf2::core::to_px(sf2::core::kStageLeftWall) - cam_x;
    const int right_wall = sf2::core::to_px(sf2::core::kStageRightWall) - cam_x;
    const int center_x = sf2::core::kStageWidth / 2 - cam_x;

    SDL_SetRenderDrawColor(r, 18, 22, 34, 255);
    SDL_RenderClear(r);

    SDL_SetRenderDrawColor(r, 34, 40, 58, 255);
    SDL_RenderDrawLine(r, center_x, 46, center_x, ground_y);

    SDL_SetRenderDrawColor(r, 52, 60, 82, 255);
    SDL_RenderDrawLine(r, left_wall, 46, left_wall, ground_y);
    SDL_RenderDrawLine(r, right_wall, 46, right_wall, ground_y);

    SDL_SetRenderDrawColor(r, 38, 44, 62, 255);
    SDL_Rect floor_rect{0, ground_y, sf2::core::kViewportWidth, sf2::core::kViewportHeight - ground_y};
    SDL_RenderFillRect(r, &floor_rect);

    SDL_SetRenderDrawColor(r, 115, 130, 165, 255);
    SDL_RenderDrawLine(r, 0, ground_y, sf2::core::kViewportWidth, ground_y);
}

void draw_hud(SDL_Renderer* r, const sf2::core::GameState& state, sf2::platform::DummyMode dummy_mode) {
    constexpr int kBarW = 186;
    constexpr int kBarH = 14;
    constexpr int kBarY = 16;
    constexpr int kMarginX = 20;

    // P1 health bar
    const int p1_max = (state.fighters[0].max_health > 0) ? state.fighters[0].max_health : sf2::core::kMaxHealth;
    const int p1_fill = (state.fighters[0].health * kBarW) / p1_max;
    SDL_Rect p1_bg{kMarginX, kBarY, kBarW, kBarH};
    SDL_SetRenderDrawColor(r, 150, 32, 36, 255);
    SDL_RenderFillRect(r, &p1_bg);
    if (p1_fill > 0) {
        SDL_Rect p1_hp{kMarginX + (kBarW - p1_fill), kBarY, p1_fill, kBarH};
        SDL_SetRenderDrawColor(r, 235, 200, 42, 255);
        SDL_RenderFillRect(r, &p1_hp);
    }
    SDL_SetRenderDrawColor(r, 235, 238, 245, 255);
    SDL_RenderDrawRect(r, &p1_bg);

    // P2 health bar
    const int p2_x = sf2::core::kViewportWidth - kMarginX - kBarW;
    const int p2_max = (state.fighters[1].max_health > 0) ? state.fighters[1].max_health : sf2::core::kMaxHealth;
    const int p2_fill = (state.fighters[1].health * kBarW) / p2_max;
    SDL_Rect p2_bg{p2_x, kBarY, kBarW, kBarH};
    SDL_SetRenderDrawColor(r, 150, 32, 36, 255);
    SDL_RenderFillRect(r, &p2_bg);
    if (p2_fill > 0) {
        SDL_Rect p2_hp{p2_x, kBarY, p2_fill, kBarH};
        SDL_SetRenderDrawColor(r, 235, 200, 42, 255);
        SDL_RenderFillRect(r, &p2_hp);
    }
    SDL_SetRenderDrawColor(r, 235, 238, 245, 255);
    SDL_RenderDrawRect(r, &p2_bg);

    // Round timer (2 crisp digits in top center)
    const int seconds = static_cast<int>((state.round_timer_frames + 59) / 60);
    const int clamped_sec = (seconds > 99) ? 99 : seconds;
    SDL_SetRenderDrawColor(r, 245, 245, 250, 255);
    draw_digit(r, clamped_sec / 10, sf2::core::kViewportWidth / 2 - 14, 14, 3);
    draw_digit(r, clamped_sec % 10, sf2::core::kViewportWidth / 2 + 4, 14, 3);

    // Round over banner indicator
    if (state.round_over != 0) {
        SDL_Rect banner{sf2::core::kViewportWidth / 2 - 52, 42, 104, 12};
        if (state.round_over == 1) {
            SDL_SetRenderDrawColor(r, 60, 155, 255, 220);
        } else if (state.round_over == 2) {
            SDL_SetRenderDrawColor(r, 235, 80, 80, 220);
        } else {
            SDL_SetRenderDrawColor(r, 220, 200, 60, 220);
        }
        SDL_RenderFillRect(r, &banner);
    }

    // Bottom HUD strip: P2 mode indicator (4 dots: CPU / Idle / AutoBlock / ControlP2)
    for (int i = 0; i < 4; ++i) {
        const bool active = (static_cast<int>(dummy_mode) == i);
        if (i == 0) {
            SDL_SetRenderDrawColor(r, active ? 255 : 90, active ? 205 : 70, active ? 50 : 25, 255);
        } else if (i == 1) {
            SDL_SetRenderDrawColor(r, active ? 180 : 60, active ? 185 : 65, active ? 200 : 80, 255);
        } else if (i == 2) {
            SDL_SetRenderDrawColor(r, active ? 60 : 30, active ? 220 : 80, active ? 235 : 90, 255);
        } else {
            SDL_SetRenderDrawColor(r, active ? 245 : 90, active ? 110 : 45, active ? 80 : 40, 255);
        }
        SDL_Rect dot{sf2::core::kViewportWidth - 76 + i * 16, sf2::core::kViewportHeight - 16, 10, 8};
        SDL_RenderFillRect(r, &dot);
    }

    // 60 Hz heartbeat bar (bottom-left)
    const int pulse_w = static_cast<int>((state.frame % 60) * 2);
    SDL_SetRenderDrawColor(r, 80, 220, 130, 255);
    SDL_Rect pulse{16, sf2::core::kViewportHeight - 14, pulse_w, 5};
    SDL_RenderFillRect(r, &pulse);
}

void draw_fighter(SDL_Renderer* r, const sf2::core::FighterState& f, int cam_x, bool hitstop_flash) {
    const SDL_Rect hurt = to_screen_rect(sf2::core::sim_get_hurtbox(f), cam_x);
    const SDL_Rect push = to_screen_rect(sf2::core::sim_get_pushbox(f), cam_x);

    if (hitstop_flash && (f.action == sf2::core::FighterAction::Hitstun || f.action == sf2::core::FighterAction::Blockstun)) {
        SDL_SetRenderDrawColor(r, 250, 250, 255, 220);
    } else if (f.action == sf2::core::FighterAction::Hitstun) {
        SDL_SetRenderDrawColor(r, 240, 110, 45, 190);
    } else if (f.action == sf2::core::FighterAction::Blockstun) {
        SDL_SetRenderDrawColor(r, 70, 220, 235, 190);
    } else if (f.action == sf2::core::FighterAction::Dizzy) {
        SDL_SetRenderDrawColor(r, 245, 220, 55, 190);
    } else if (f.action == sf2::core::FighterAction::Knockdown) {
        SDL_SetRenderDrawColor(r, 110, 115, 130, 170);
    } else {
        SDL_SetRenderDrawColor(r, 45, 135, 245, 175);
    }
    SDL_RenderFillRect(r, &hurt);

    SDL_SetRenderDrawColor(r, 95, 180, 255, 255);
    SDL_RenderDrawRect(r, &hurt);

    SDL_SetRenderDrawColor(r, 245, 220, 55, 255);
    SDL_RenderDrawRect(r, &push);

    const int visor_w = 12;
    const int visor_x = (f.facing >= 0) ? (hurt.x + hurt.w - visor_w - 3) : (hurt.x + 3);
    SDL_Rect visor{visor_x, hurt.y + 8, visor_w, 5};
    SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
    SDL_RenderFillRect(r, &visor);

    sf2::core::Rect hitbox;
    if (sf2::core::sim_get_active_hitbox(f, hitbox)) {
        const SDL_Rect hb = to_screen_rect(hitbox, cam_x);
        SDL_SetRenderDrawColor(r, 240, 45, 55, 165);
        SDL_RenderFillRect(r, &hb);
        SDL_SetRenderDrawColor(r, 255, 95, 95, 255);
        SDL_RenderDrawRect(r, &hb);
    }
}

void draw_projectiles(SDL_Renderer* r, const sf2::core::GameState& state, int cam_x) {
    for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
        const sf2::core::ProjectileState& p = state.projectiles[i];
        if (!p.active) continue;
        const SDL_Rect box = to_screen_rect(sf2::core::sim_get_projectile_box(p), cam_x);
        SDL_SetRenderDrawColor(r, 70, 200, 255, 210);
        SDL_RenderFillRect(r, &box);
        SDL_Rect core{box.x + 4, box.y + 4, box.w - 8, box.h - 8};
        SDL_SetRenderDrawColor(r, 240, 250, 255, 255);
        SDL_RenderFillRect(r, &core);
        SDL_SetRenderDrawColor(r, 255, 70, 75, 255);
        SDL_RenderDrawRect(r, &box);
    }
}

}  // namespace

void render_debug_frame(
    SDL_Renderer* renderer,
    const sf2::core::GameState& state,
    sf2::platform::DummyMode dummy_mode
) {
    const int cam_x = sf2::core::to_px(state.camera_x);
    draw_stage(renderer, cam_x);
    draw_hud(renderer, state, dummy_mode);

    const bool hitstop_flash = (state.hitstop_frames > 0);
    draw_fighter(renderer, state.fighters[0], cam_x, hitstop_flash);
    draw_fighter(renderer, state.fighters[1], cam_x, hitstop_flash);
    draw_projectiles(renderer, state, cam_x);

    SDL_RenderPresent(renderer);
}

}  // namespace sf2::render
