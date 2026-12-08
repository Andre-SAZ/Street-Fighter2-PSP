#pragma once

#include "core/fighter_def.h"
#include "core/game_state.h"
#include "core/move_data.h"
#include "platform/input_psp.h"

#include <SDL2/SDL.h>
#include <cstdint>

namespace sf2::world_tour {

inline constexpr int kNumMasters = 5;

struct MasterNpc {
    sf2::core::CharacterId fighter;
    const char* title;
    int x;
    int y;
    sf2::core::MoveId special_a;
    sf2::core::MoveId special_b;
    const char* move_label;
};

struct WorldTourState {
    int player_x = 240;
    int player_y = 196;
    int nearby_master = -1;
    uint32_t message_timer = 0;
    const char* status_msg = "WALK TO A MASTER: SQUARE=LEARN  X=SPAR";

    // Avatar's swappable custom moveset (data-driven MoveId slots!)
    sf2::core::MoveId avatar_moves[sf2::core::kMaxMoveSlots] = {};
    uint32_t victories = 0;
};

void wt_init(WorldTourState& wt);

// Updates top-down movement & interactions. Returns master index (>=0) if player starts a spar!
int wt_update(WorldTourState& wt, const sf2::platform::PollResult& poll);

// Copies the avatar's custom equipped MoveId slots onto P1 in GameState!
void wt_apply_avatar_moveset(const WorldTourState& wt, sf2::core::GameState& state);

const MasterNpc& wt_get_master(int idx);

void wt_render(SDL_Renderer* r, const WorldTourState& wt, uint32_t frame);

}  // namespace sf2::world_tour
