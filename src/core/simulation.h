#pragma once

#include "core/fighter_def.h"
#include "core/fixed.h"
#include "core/game_state.h"
#include "core/input.h"

namespace sf2::core {

// Initializes a full Best-of-3 match (with optional Intro phase; pass skip_intro=true for instant tests/training).
void sim_init_match(GameState& state, CharacterId p1, CharacterId p2, bool skip_intro = false);

// Convenience default initializer (Ryu vs Ken, instant Fight phase — backwards compatible with core tests).
void sim_init(GameState& state);

void sim_step(GameState& state, InputFrame p1_input, InputFrame p2_input);

// Single source of truth for boxes (used by both simulation and renderers).
Rect sim_get_pushbox(const FighterState& f);
Rect sim_get_hurtbox(const FighterState& f);
bool sim_get_active_hitbox(const FighterState& f, Rect& out_box);
Rect sim_get_projectile_box(const ProjectileState& p);

}  // namespace sf2::core
