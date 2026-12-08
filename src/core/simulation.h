#pragma once

#include "core/fixed.h"
#include "core/game_state.h"
#include "core/input.h"

namespace sf2::core {

void sim_init(GameState& state);
void sim_step(GameState& state, InputFrame p1_input, InputFrame p2_input);

// Single source of truth for boxes (used by both simulation and debug renderer).
Rect sim_get_pushbox(const FighterState& f);
Rect sim_get_hurtbox(const FighterState& f);
bool sim_get_active_hitbox(const FighterState& f, Rect& out_box);
Rect sim_get_projectile_box(const ProjectileState& p);

}  // namespace sf2::core
