#include "world_tour/world_tour.h"

#include "render/menu_renderer.h"

#include <cstdio>

namespace sf2::world_tour {

namespace {

constexpr MasterNpc kMasters[kNumMasters] = {
    { sf2::core::CharacterId::Ryu,     "MASTER RYU",     88,  92,
      sf2::core::MoveId::Hadouken, sf2::core::MoveId::Shoryuken, "HADOUKEN + SHORYUKEN" },
    { sf2::core::CharacterId::Guile,   "MASTER GUILE",   188, 72,
      sf2::core::MoveId::SonicBoom, sf2::core::MoveId::FlashKick, "SONIC BOOM + FLASH KICK" },
    { sf2::core::CharacterId::ChunLi,  "MASTER CHUN-LI", 292, 72,
      sf2::core::MoveId::Kikoken, sf2::core::MoveId::LightningLegs, "KIKOKEN + LIGHTNING LEGS" },
    { sf2::core::CharacterId::Zangief, "MASTER ZANGIEF", 392, 92,
      sf2::core::MoveId::SpinningPiledriver, sf2::core::MoveId::Throw, "SPINNING PILEDRIVER" },
    { sf2::core::CharacterId::Bison,   "MASTER BISON",   240, 128,
      sf2::core::MoveId::PsychoCrusher, sf2::core::MoveId::Shoryuken, "PSYCHO CRUSHER" },
};

int iabs(int v) {
    return (v >= 0) ? v : -v;
}

}  // namespace

const MasterNpc& wt_get_master(int idx) {
    if (idx < 0 || idx >= kNumMasters) return kMasters[0];
    return kMasters[idx];
}

void wt_init(WorldTourState& wt) {
    wt = WorldTourState{};
    // Default avatar starts with Ryu's Shoto kit, ready to swap specials from any Master!
    const auto& ryu = sf2::core::get_fighter_profile(sf2::core::CharacterId::Ryu);
    for (uint8_t i = 0; i < sf2::core::kMaxMoveSlots; ++i) {
        wt.avatar_moves[i] = ryu.move_slots[i];
    }
}

int wt_update(WorldTourState& wt, const sf2::platform::PollResult& poll) {
    constexpr int kSpeed = 3;
    const auto in = poll.p1_input;
    if (in.has(sf2::core::kDirLeft))  wt.player_x -= kSpeed;
    if (in.has(sf2::core::kDirRight)) wt.player_x += kSpeed;
    if (in.has(sf2::core::kDirUp))    wt.player_y -= kSpeed;
    if (in.has(sf2::core::kDirDown))  wt.player_y += kSpeed;

    if (wt.player_x < 28)  wt.player_x = 28;
    if (wt.player_x > 452) wt.player_x = 452;
    if (wt.player_y < 52)  wt.player_y = 52;
    if (wt.player_y > 232) wt.player_y = 232;

    if (wt.message_timer > 0) --wt.message_timer;

    // Detect closest master within interaction radius
    wt.nearby_master = -1;
    for (int i = 0; i < kNumMasters; ++i) {
        if (iabs(wt.player_x - kMasters[i].x) < 34 && iabs(wt.player_y - kMasters[i].y) < 34) {
            wt.nearby_master = i;
            break;
        }
    }

    if (wt.nearby_master >= 0) {
        const MasterNpc& m = kMasters[wt.nearby_master];
        // Square (LP) learns & equips the Master's specials onto Avatar!
        if (in.has(sf2::core::kBtnLP)) {
            wt.avatar_moves[0] = m.special_a;
            wt.avatar_moves[1] = m.special_b;
            wt.status_msg = m.move_label;
            wt.message_timer = 120;
        }
        // Cross / Start starts a spar against the Master!
        if (poll.menu_confirm) {
            return wt.nearby_master;
        }
    }

    return -1;
}

void wt_apply_avatar_moveset(const WorldTourState& wt, sf2::core::GameState& state) {
    for (uint8_t i = 0; i < sf2::core::kMaxMoveSlots; ++i) {
        state.fighters[0].move_slots[i] = wt.avatar_moves[i];
    }
}

void wt_render(SDL_Renderer* r, const WorldTourState& wt, uint32_t frame) {
    // Top-down Metro City Dojo Plaza
    SDL_SetRenderDrawColor(r, 34, 48, 62, 255);
    SDL_RenderClear(r);

    // Street plaza tiles
    SDL_SetRenderDrawColor(r, 46, 62, 78, 255);
    for (int y = 44; y < 240; y += 24) {
        SDL_RenderDrawLine(r, 16, y, 464, y);
    }
    for (int x = 16; x < 464; x += 24) {
        SDL_RenderDrawLine(r, x, 44, x, 240);
    }

    // Center dojo mat
    SDL_Rect mat{176, 98, 128, 72};
    SDL_SetRenderDrawColor(r, 128, 42, 46, 255);
    SDL_RenderFillRect(r, &mat);
    SDL_SetRenderDrawColor(r, 235, 198, 56, 255);
    SDL_RenderDrawRect(r, &mat);

    // Header bar
    SDL_Rect hdr{0, 0, 480, 32};
    SDL_SetRenderDrawColor(r, 14, 18, 36, 245);
    SDL_RenderFillRect(r, &hdr);
    SDL_SetRenderDrawColor(r, 255, 215, 52, 255);
    sf2::render::draw_pixel_text(r, "WORLD TOUR 2D - METRO PLAZA", 14, 10, 2);

    char wins_buf[24] = {};
    std::snprintf(wins_buf, sizeof(wins_buf), "WINS:%u", static_cast<unsigned>(wt.victories));
    SDL_SetRenderDrawColor(r, 110, 235, 255, 255);
    sf2::render::draw_pixel_text(r, wins_buf, 396, 10, 2);

    // Draw Masters
    for (int i = 0; i < kNumMasters; ++i) {
        const MasterNpc& m = kMasters[i];
        const auto& prof = sf2::core::get_fighter_profile(m.fighter);
        const bool near = (i == wt.nearby_master);

        if (near && ((frame / 10u) % 2u == 0)) {
            SDL_SetRenderDrawColor(r, 255, 228, 56, 255);
            SDL_Rect ring{m.x - 16, m.y - 16, 32, 32};
            SDL_RenderDrawRect(r, &ring);
        }

        SDL_Rect body{m.x - 10, m.y - 10, 20, 20};
        SDL_SetRenderDrawColor(r, prof.color_r, prof.color_g, prof.color_b, 255);
        SDL_RenderFillRect(r, &body);
        SDL_SetRenderDrawColor(r, 20, 20, 30, 255);
        SDL_RenderDrawRect(r, &body);

        const int lw = sf2::render::measure_pixel_text(prof.name, 1);
        SDL_SetRenderDrawColor(r, 245, 248, 255, 255);
        sf2::render::draw_pixel_text(r, prof.name, m.x - lw / 2, m.y - 22, 1);
    }

    // Draw Player Avatar
    SDL_Rect pbox{wt.player_x - 8, wt.player_y - 8, 16, 16};
    SDL_SetRenderDrawColor(r, 65, 210, 255, 255);
    SDL_RenderFillRect(r, &pbox);
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderDrawRect(r, &pbox);
    sf2::render::draw_pixel_text(r, "YOU", wt.player_x - 7, wt.player_y + 11, 1);

    // Bottom interaction bar
    SDL_Rect bot{0, 242, 480, 30};
    SDL_SetRenderDrawColor(r, 12, 16, 32, 245);
    SDL_RenderFillRect(r, &bot);

    if (wt.message_timer > 0) {
        char eq[64] = {};
        std::snprintf(eq, sizeof(eq), "EQUIPPED: %s!", wt.status_msg);
        SDL_SetRenderDrawColor(r, 110, 245, 130, 255);
        sf2::render::draw_pixel_text(r, eq, 14, 252, 1);
    } else if (wt.nearby_master >= 0) {
        char prompt[64] = {};
        std::snprintf(prompt, sizeof(prompt), "%s  -  SQUARE: LEARN   X: SPAR   O: EXIT",
                      kMasters[wt.nearby_master].title);
        SDL_SetRenderDrawColor(r, 255, 225, 65, 255);
        sf2::render::draw_pixel_text(r, prompt, 14, 252, 1);
    } else {
        SDL_SetRenderDrawColor(r, 185, 205, 235, 255);
        sf2::render::draw_pixel_text(r, "D-PAD: WALK TO MASTER   O: TITLE SCREEN", 14, 252, 1);
    }

    SDL_RenderPresent(r);
}

}  // namespace sf2::world_tour
