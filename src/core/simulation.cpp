#include "core/simulation.h"

#include "core/move_table.h"

namespace sf2::core {

namespace {

constexpr Fixed kWalkForwardSpeed = fixed_from_fraction(5, 2);    //  2.50 px/frame
constexpr Fixed kWalkBackSpeed    = fixed_from_fraction(9, 5);    //  1.80 px/frame
constexpr Fixed kJumpVelY         = to_fixed(-11);                // -11.0 px/frame
constexpr Fixed kJumpVelXForward  = fixed_from_fraction(13, 5);   //  2.60 px/frame
constexpr Fixed kJumpVelXBack     = fixed_from_fraction(-11, 5);  // -2.20 px/frame
constexpr Fixed kGravity          = fixed_from_fraction(5, 8);    //  0.625 px/frame^2
constexpr Fixed kGroundFriction   = fixed_from_fraction(3, 4);    //  0.75 px/frame^2
constexpr Fixed kThrowRange       = to_fixed(54);

constexpr int16_t kStandPushW = 34;
constexpr int16_t kStandPushH = 74;
constexpr int16_t kCrouchPushW = 34;
constexpr int16_t kCrouchPushH = 52;

constexpr int16_t kStandHurtW = 42;
constexpr int16_t kStandHurtH = 88;
constexpr int16_t kCrouchHurtW = 46;
constexpr int16_t kCrouchHurtH = 58;

constexpr Fixed kHalfFighterWidth = to_fixed(kStandPushW / 2);

bool is_grounded(const FighterState& f) {
    return f.y >= kGroundY;
}

Fixed abs_fixed(Fixed v) {
    return (v >= 0) ? v : -v;
}

Fixed clamp_stage_x(Fixed x) {
    const Fixed min_x = kStageLeftWall + kHalfFighterWidth;
    const Fixed max_x = kStageRightWall - kHalfFighterWidth;
    if (x < min_x) {
        return min_x;
    }
    if (x > max_x) {
        return max_x;
    }
    return x;
}

bool is_at_wall(const FighterState& f, int8_t push_dir) {
    const Fixed min_x = kStageLeftWall + kHalfFighterWidth;
    const Fixed max_x = kStageRightWall - kHalfFighterWidth;
    if (push_dir < 0) {
        return f.x <= min_x;
    }
    return f.x >= max_x;
}

bool is_invulnerable(const FighterState& f) {
    if (f.wakeup_invuln > 0) {
        return true;
    }
    if (f.action == FighterAction::Knockdown) {
        return true;
    }
    if (f.action == FighterAction::Attack && f.current_move != MoveId::None) {
        const MoveDef& m = get_move_def(f.current_move);
        if (f.action_frame < m.invincible_frames) {
            return true;
        }
    }
    return false;
}

bool has_active_projectile(const GameState& state, uint8_t owner) {
    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        if (state.projectiles[i].active && state.projectiles[i].owner == owner) {
            return true;
        }
    }
    return false;
}

void spawn_projectile(GameState& state, uint8_t owner, const FighterState& f, const MoveDef& move) {
    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        if (!state.projectiles[i].active) {
            ProjectileState& p = state.projectiles[i];
            p = ProjectileState{};
            p.active = true;
            p.owner = owner;
            const Rect box = make_box_relative(
                f.x, f.y, f.facing,
                move.projectile_box.off_x,
                move.projectile_box.off_y,
                move.projectile_box.w,
                move.projectile_box.h
            );
            p.x = box.x;
            p.y = box.y;
            p.w = move.projectile_box.w;
            p.h = move.projectile_box.h;

            // LP = slower, MP = normal, HP = faster Hadouken!
            const InputFrame cur = f.input_buffer.get(0);
            Fixed speed = move.projectile_speed;
            if (cur.has(kBtnHP)) {
                speed = fixed_from_fraction(11, 2);  // 5.5 px/frame
            } else if (cur.has(kBtnLP)) {
                speed = fixed_from_fraction(7, 2);   // 3.5 px/frame
            }
            p.vx = speed * f.facing;
            p.damage = move.damage;
            p.chip_damage = move.chip_damage;
            p.hitstun = move.hitstun;
            p.blockstun = move.blockstun;
            p.hitstop = move.hitstop;
            p.hit_pushback = move.hit_pushback;
            p.block_pushback = move.block_pushback;
            p.lifetime = 200;
            return;
        }
    }
}

void start_move(GameState& state, FighterState& f, MoveId id) {
    const MoveDef& def = get_move_def(id);
    f.action = FighterAction::Attack;
    f.action_frame = 0;
    f.current_move = id;
    f.move_hit_connected = false;
    f.crouching = def.requires_crouch;

    if (!def.air_only) {
        if (def.launch_vx != 0 || def.launch_vy != 0) {
            f.vx = def.launch_vx * f.facing;
            f.vy = def.launch_vy;
        } else {
            f.vx = 0;
        }
    }

    if (!def.spawns_projectile) {
        state.audio_events |= kSfxWhiff;
    }
}

MoveId check_triggered_move(const GameState& state, uint8_t player_idx, bool special_only, bool airborne) {
    const FighterState& f = state.fighters[player_idx];
    const FighterState& opp = state.fighters[1 - player_idx];
    const uint8_t dir = to_numpad_dir(f.input_buffer.get(0), f.facing);
    const bool holding_down = (dir == 1 || dir == 2 || dir == 3);

    if (airborne) {
        if (special_only) {
            return MoveId::None;
        }
        for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
            const MoveId id = f.move_slots[i];
            if (id == MoveId::None) continue;
            const MoveDef& def = get_move_def(id);
            if (!def.air_only) continue;
            if (f.input_buffer.button_just_pressed(def.button_mask)) {
                return id;
            }
        }
        return MoveId::None;
    }

    // 1. Special motions (DP -> QCF -> QCB -> CloseThrow)
    for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
        const MoveId id = f.move_slots[i];
        if (id == MoveId::None) continue;
        const MoveDef& def = get_move_def(id);
        if (def.air_only || def.motion == MotionType::None) continue;
        if (def.spawns_projectile && has_active_projectile(state, player_idx)) continue;
        if (!f.input_buffer.button_just_pressed(def.button_mask)) continue;

        if (def.motion == MotionType::DragonPunch && f.input_buffer.check_dp(f.facing)) {
            return id;
        }
        if (def.motion == MotionType::QuarterCircleForward && f.input_buffer.check_qcf(f.facing)) {
            return id;
        }
        if (def.motion == MotionType::QuarterCircleBack && f.input_buffer.check_qcb(f.facing)) {
            return id;
        }
        if (!special_only && def.motion == MotionType::CloseThrow) {
            const bool holding_horiz = (dir == 6 || dir == 4);
            const bool close_enough = abs_fixed(opp.x - f.x) <= kThrowRange;
            if (holding_horiz && close_enough && is_grounded(opp) && !is_invulnerable(opp)) {
                return id;
            }
        }
    }

    if (special_only) {
        return MoveId::None;
    }

    // 2. Grounded normals
    for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
        const MoveId id = f.move_slots[i];
        if (id == MoveId::None) continue;
        const MoveDef& def = get_move_def(id);
        if (def.air_only || def.motion != MotionType::None) continue;
        if (def.requires_crouch != holding_down) continue;
        if (f.input_buffer.button_just_pressed(def.button_mask)) {
            return id;
        }
    }

    return MoveId::None;
}

void apply_ground_friction(FighterState& f) {
    if (f.vx > 0) {
        f.vx -= kGroundFriction;
        if (f.vx < 0) f.vx = 0;
    } else if (f.vx < 0) {
        f.vx += kGroundFriction;
        if (f.vx > 0) f.vx = 0;
    }
}

void update_fighter(GameState& state, uint8_t idx) {
    FighterState& f = state.fighters[idx];
    const FighterState& opp = state.fighters[1 - idx];

    if (f.wakeup_invuln > 0) {
        --f.wakeup_invuln;
    }

    // Stun states
    if (f.action == FighterAction::Hitstun || f.action == FighterAction::Blockstun) {
        ++f.action_frame;
        if (f.stun_frames > 0) --f.stun_frames;
        if (is_grounded(f)) {
            apply_ground_friction(f);
        } else {
            f.vy += kGravity;
        }
        f.x = clamp_stage_x(f.x + f.vx);
        f.y += f.vy;
        if (f.y >= kGroundY) {
            f.y = kGroundY;
            f.vy = 0;
        }
        if (f.stun_frames == 0 && is_grounded(f)) {
            f.action = f.crouching ? FighterAction::Crouch : FighterAction::Idle;
            f.action_frame = 0;
            f.vx = 0;
        }
        return;
    }

    // Knockdown state (gets back up after knockdown_frames if alive)
    if (f.action == FighterAction::Knockdown) {
        ++f.action_frame;
        if (is_grounded(f)) {
            apply_ground_friction(f);
        } else {
            f.vy += kGravity;
        }
        f.x = clamp_stage_x(f.x + f.vx);
        f.y += f.vy;
        if (f.y >= kGroundY) {
            f.y = kGroundY;
            f.vy = 0;
        }
        if (f.health > 0 && is_grounded(f)) {
            if (f.knockdown_frames > 0) {
                --f.knockdown_frames;
            }
            if (f.knockdown_frames == 0) {
                f.action = FighterAction::Idle;
                f.action_frame = 0;
                f.crouching = false;
                f.vx = 0;
                f.wakeup_invuln = 10;
            }
        }
        return;
    }

    // Attack state
    if (f.action == FighterAction::Attack) {
        const MoveDef& move = get_move_def(f.current_move);

        if (move.cancellable_into_special && f.move_hit_connected && is_grounded(f)) {
            const MoveId cancel_move = check_triggered_move(state, idx, true, false);
            if (cancel_move != MoveId::None) {
                start_move(state, f, cancel_move);
                return;
            }
        }

        ++f.action_frame;
        if (move.spawns_projectile && f.action_frame == move.projectile_spawn_frame) {
            spawn_projectile(state, idx, f, move);
            state.audio_events |= kSfxHadouken;
        }

        // Tatsumaki glides horizontally during active frames; Shoryuken & jump attacks follow gravity
        const bool tatsumaki_glide =
            (f.current_move == MoveId::Tatsumaki) &&
            (f.action_frame >= move.startup_frames) &&
            (f.action_frame < static_cast<uint16_t>(move.startup_frames + move.active_frames));

        if (tatsumaki_glide) {
            f.vy = 0;
        } else if (!is_grounded(f) || f.vy < 0) {
            f.vy += kGravity;
        } else {
            apply_ground_friction(f);
        }

        f.x = clamp_stage_x(f.x + f.vx);
        f.y += f.vy;

        if (f.y >= kGroundY) {
            f.y = kGroundY;
            f.vy = 0;
            // Landing cancels aerial normals cleanly
            if (move.air_only) {
                f.current_move = MoveId::None;
                f.move_hit_connected = false;
                f.action = FighterAction::Idle;
                f.action_frame = 0;
                f.vx = 0;
                return;
            }
        }

        if (f.action_frame >= move.total_frames() && is_grounded(f)) {
            f.current_move = MoveId::None;
            f.move_hit_connected = false;
            f.action = FighterAction::Idle;
            f.action_frame = 0;
            f.vx = 0;
        }
        return;
    }

    // Airborne jump state (supports JumpPunch / JumpKick!)
    if (f.action == FighterAction::Jump) {
        if (state.round_over == 0) {
            const MoveId air_move = check_triggered_move(state, idx, false, true);
            if (air_move != MoveId::None) {
                start_move(state, f, air_move);
                return;
            }
        }
        ++f.action_frame;
        f.vy += kGravity;
        f.x = clamp_stage_x(f.x + f.vx);
        f.y += f.vy;
        if (f.y >= kGroundY) {
            f.y = kGroundY;
            f.vy = 0;
            f.vx = 0;
            f.action = FighterAction::Idle;
            f.action_frame = 0;
            f.crouching = false;
        }
        return;
    }

    // Grounded controllable states: auto-facing toward opponent
    if (opp.x != f.x) {
        f.facing = (opp.x > f.x) ? 1 : -1;
    }

    if (state.round_over != 0) {
        f.vx = 0;
        f.action = FighterAction::Idle;
        f.crouching = false;
        return;
    }

    const MoveId triggered = check_triggered_move(state, idx, false, false);
    if (triggered != MoveId::None) {
        start_move(state, f, triggered);
        return;
    }

    const uint8_t dir = to_numpad_dir(f.input_buffer.get(0), f.facing);

    // Jump (7, 8, 9)
    if (dir == 7 || dir == 8 || dir == 9) {
        f.action = FighterAction::Jump;
        f.action_frame = 0;
        f.crouching = false;
        f.vy = kJumpVelY;
        if (dir == 9) {
            f.vx = kJumpVelXForward * f.facing;
        } else if (dir == 7) {
            f.vx = kJumpVelXBack * f.facing;
        } else {
            f.vx = 0;
        }
        f.x = clamp_stage_x(f.x + f.vx);
        f.y += f.vy;
        return;
    }

    // Crouch (1, 2, 3)
    if (dir == 1 || dir == 2 || dir == 3) {
        f.action = FighterAction::Crouch;
        f.crouching = true;
        f.vx = 0;
        ++f.action_frame;
        return;
    }

    // Walk forward / Walk back / Idle
    f.crouching = false;
    if (dir == 6) {
        f.action = FighterAction::WalkForward;
        f.vx = kWalkForwardSpeed * f.facing;
    } else if (dir == 4) {
        f.action = FighterAction::WalkBack;
        f.vx = -kWalkBackSpeed * f.facing;
    } else {
        f.action = FighterAction::Idle;
        f.vx = 0;
    }

    f.x = clamp_stage_x(f.x + f.vx);
    ++f.action_frame;
}

void resolve_pushboxes_and_camera(GameState& state) {
    FighterState& p1 = state.fighters[0];
    FighterState& p2 = state.fighters[1];

    // 1. Prevent fighters from overlapping pushboxes
    const Rect b1 = sim_get_pushbox(p1);
    const Rect b2 = sim_get_pushbox(p2);
    if (rect_intersects(b1, b2)) {
        const Fixed center1 = b1.x + (b1.w / 2);
        const Fixed center2 = b2.x + (b2.w / 2);
        const Fixed min_dist = (b1.w + b2.w) / 2;
        const Fixed diff = center2 - center1;
        const Fixed abs_diff = abs_fixed(diff);
        const Fixed overlap = min_dist - abs_diff;
        if (overlap > 0) {
            const Fixed half_push = (overlap + 1) / 2;
            if (diff >= 0) {
                p1.x = clamp_stage_x(p1.x - half_push);
                p2.x = clamp_stage_x(p2.x + half_push);
            } else {
                p1.x = clamp_stage_x(p1.x + half_push);
                p2.x = clamp_stage_x(p2.x - half_push);
            }
        }
    }

    // 2. Clamp maximum horizontal separation (classic SF2 screen edge tether)
    const Fixed sep = p2.x - p1.x;
    if (abs_fixed(sep) > kMaxFighterSeparation) {
        const Fixed excess = (abs_fixed(sep) - kMaxFighterSeparation + 1) / 2;
        if (sep > 0) {
            p1.x = clamp_stage_x(p1.x + excess);
            p2.x = clamp_stage_x(p2.x - excess);
        } else {
            p1.x = clamp_stage_x(p1.x - excess);
            p2.x = clamp_stage_x(p2.x + excess);
        }
    }

    // 3. Center scrolling camera on midpoint between P1 and P2
    const Fixed mid_x = (p1.x + p2.x) / 2;
    Fixed cam = mid_x - to_fixed(kViewportWidth / 2);
    const Fixed max_cam = to_fixed(kStageWidth - kViewportWidth);
    if (cam < 0) cam = 0;
    if (cam > max_cam) cam = max_cam;
    state.camera_x = cam;
}

bool can_block_hit(const FighterState& defender, HitHeight height, bool unblockable) {
    if (unblockable || !is_grounded(defender)) {
        return false;
    }
    if (defender.action == FighterAction::Attack ||
        defender.action == FighterAction::Hitstun ||
        defender.action == FighterAction::Knockdown) {
        return false;
    }

    const uint8_t dir = to_numpad_dir(defender.input_buffer.get(0), defender.facing);
    const bool holding_stand_back = (dir == 4);
    const bool holding_crouch_back = (dir == 1);

    switch (height) {
        case HitHeight::Mid:  return holding_stand_back || holding_crouch_back;
        case HitHeight::Low:  return holding_crouch_back;
        case HitHeight::High: return holding_stand_back;
    }
    return false;
}

void apply_impact(
    GameState& state,
    uint8_t attacker_idx,
    uint8_t defender_idx,
    uint16_t damage,
    uint16_t chip_damage,
    uint8_t hitstun,
    uint8_t blockstun,
    uint8_t hitstop,
    Fixed hit_pushback,
    Fixed block_pushback,
    HitHeight height,
    bool is_projectile,
    bool causes_knockdown,
    bool unblockable
) {
    FighterState& atk = state.fighters[attacker_idx];
    FighterState& def = state.fighters[defender_idx];

    const bool blocked = can_block_hit(def, height, unblockable);
    const int8_t push_dir = (def.x >= atk.x) ? 1 : -1;
    const Fixed push_vel = (blocked ? block_pushback : hit_pushback) / 4;

    if (blocked) {
        def.health = static_cast<int16_t>(def.health - static_cast<int16_t>(chip_damage));
        if (def.health < 0) def.health = 0;
        def.action = FighterAction::Blockstun;
        def.action_frame = 0;
        def.stun_frames = blockstun;
        state.audio_events |= kSfxBlock;
    } else {
        def.health = static_cast<int16_t>(def.health - static_cast<int16_t>(damage));
        if (def.health < 0) def.health = 0;
        def.current_move = MoveId::None;
        def.move_hit_connected = false;
        state.audio_events |= kSfxHit;

        if (causes_knockdown || def.health <= 0) {
            def.action = FighterAction::Knockdown;
            def.action_frame = 0;
            def.stun_frames = 0;
            def.knockdown_frames = 45;
            def.vy = to_fixed(-5);
        } else {
            def.action = FighterAction::Hitstun;
            def.action_frame = 0;
            def.stun_frames = hitstun;
        }
    }

    if (!is_projectile && is_at_wall(def, push_dir)) {
        atk.vx = -push_vel * push_dir;
    } else {
        def.vx = push_vel * push_dir;
    }

    if (hitstop > state.hitstop_frames) {
        state.hitstop_frames = hitstop;
    }

    if (def.health <= 0) {
        def.action = FighterAction::Knockdown;
        def.action_frame = 0;
        def.stun_frames = 0;
        def.knockdown_frames = 255;
        state.audio_events |= kSfxKo;
    }
}

void update_projectiles(GameState& state) {
    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        ProjectileState& p = state.projectiles[i];
        if (!p.active) continue;
        p.x += p.vx;
        if (p.lifetime > 0) --p.lifetime;
        if (p.lifetime == 0 ||
            (p.x + to_fixed(p.w)) < state.camera_x - to_fixed(32) ||
            p.x > state.camera_x + to_fixed(kViewportWidth + 32)) {
            p.active = false;
        }
    }

    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        if (!state.projectiles[i].active) continue;
        for (uint8_t j = static_cast<uint8_t>(i + 1); j < kMaxProjectiles; ++j) {
            if (!state.projectiles[j].active) continue;
            if (state.projectiles[i].owner == state.projectiles[j].owner) continue;
            if (rect_intersects(
                    sim_get_projectile_box(state.projectiles[i]),
                    sim_get_projectile_box(state.projectiles[j]))) {
                state.projectiles[i].active = false;
                state.projectiles[j].active = false;
            }
        }
    }
}

void resolve_combat_hits(GameState& state) {
    bool melee_hit[2] = {false, false};
    for (uint8_t atk_idx = 0; atk_idx < 2; ++atk_idx) {
        const FighterState& atk = state.fighters[atk_idx];
        const FighterState& def = state.fighters[1 - atk_idx];
        if (atk.move_hit_connected || is_invulnerable(def)) {
            continue;
        }
        Rect hitbox;
        if (sim_get_active_hitbox(atk, hitbox)) {
            const Rect hurtbox = sim_get_hurtbox(def);
            if (rect_intersects(hitbox, hurtbox)) {
                melee_hit[atk_idx] = true;
            }
        }
    }

    for (uint8_t atk_idx = 0; atk_idx < 2; ++atk_idx) {
        if (!melee_hit[atk_idx]) continue;
        FighterState& atk = state.fighters[atk_idx];
        const MoveDef& move = get_move_def(atk.current_move);
        atk.move_hit_connected = true;
        apply_impact(
            state,
            atk_idx,
            static_cast<uint8_t>(1 - atk_idx),
            move.damage,
            move.chip_damage,
            move.hitstun,
            move.blockstun,
            move.hitstop,
            move.hit_pushback,
            move.block_pushback,
            move.hit_height,
            false,
            move.causes_knockdown,
            move.unblockable
        );
    }

    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        ProjectileState& p = state.projectiles[i];
        if (!p.active) continue;
        const uint8_t def_idx = static_cast<uint8_t>(1 - p.owner);
        if (is_invulnerable(state.fighters[def_idx])) continue;
        const Rect pbox = sim_get_projectile_box(p);
        const Rect hurtbox = sim_get_hurtbox(state.fighters[def_idx]);
        if (rect_intersects(pbox, hurtbox)) {
            p.active = false;
            apply_impact(
                state,
                p.owner,
                def_idx,
                p.damage,
                p.chip_damage,
                p.hitstun,
                p.blockstun,
                p.hitstop,
                p.hit_pushback,
                p.block_pushback,
                HitHeight::Mid,
                true,
                false,
                false
            );
        }
    }
}

void evaluate_round_end(GameState& state) {
    if (state.round_over != 0) return;

    const bool p1_ko = state.fighters[0].health <= 0;
    const bool p2_ko = state.fighters[1].health <= 0;
    if (p1_ko && p2_ko) {
        state.round_over = 3;
    } else if (p2_ko) {
        state.round_over = 1;
    } else if (p1_ko) {
        state.round_over = 2;
    } else if (state.round_timer_frames == 0) {
        if (state.fighters[0].health > state.fighters[1].health) {
            state.round_over = 1;
        } else if (state.fighters[1].health > state.fighters[0].health) {
            state.round_over = 2;
        } else {
            state.round_over = 3;
        }
    }
}

}  // namespace

void sim_init(GameState& state) {
    state = GameState{};
    state.round_timer_frames = kRoundTimerFrames;

    for (uint8_t i = 0; i < 2; ++i) {
        FighterState& f = state.fighters[i];
        f = FighterState{};
        f.y = kGroundY;
        f.health = kMaxHealth;

        // Full data-driven Shoto moveset (priority order: specials -> throw -> normals -> air)
        f.move_slots[0] = MoveId::Shoryuken;
        f.move_slots[1] = MoveId::Hadouken;
        f.move_slots[2] = MoveId::Tatsumaki;
        f.move_slots[3] = MoveId::Throw;
        f.move_slots[4] = MoveId::CrouchKick;
        f.move_slots[5] = MoveId::CrouchPunch;
        f.move_slots[6] = MoveId::StandKick;
        f.move_slots[7] = MoveId::StandPunch;
        f.move_slots[8] = MoveId::JumpKick;
        f.move_slots[9] = MoveId::JumpPunch;
    }

    // Start centered in the 768px scrolling arena
    state.fighters[0].x = to_fixed(294);
    state.fighters[0].facing = 1;

    state.fighters[1].x = to_fixed(474);
    state.fighters[1].facing = -1;

    state.camera_x = to_fixed((kStageWidth - kViewportWidth) / 2);
}

void sim_step(GameState& state, InputFrame p1_input, InputFrame p2_input) {
    ++state.frame;
    state.audio_events = 0;

    state.fighters[0].input_buffer.push(p1_input);
    state.fighters[1].input_buffer.push(p2_input);

    if (state.hitstop_frames > 0) {
        --state.hitstop_frames;
        return;
    }

    if (state.round_over == 0 && state.round_timer_frames > 0) {
        --state.round_timer_frames;
    }

    update_fighter(state, 0);
    update_fighter(state, 1);
    resolve_pushboxes_and_camera(state);
    update_projectiles(state);
    resolve_combat_hits(state);
    evaluate_round_end(state);
}

Rect sim_get_pushbox(const FighterState& f) {
    const int16_t w = f.crouching ? kCrouchPushW : kStandPushW;
    const int16_t h = f.crouching ? kCrouchPushH : kStandPushH;
    return Rect{
        f.x - to_fixed(w / 2),
        f.y - to_fixed(h),
        to_fixed(w),
        to_fixed(h)
    };
}

Rect sim_get_hurtbox(const FighterState& f) {
    const int16_t w = f.crouching ? kCrouchHurtW : kStandHurtW;
    const int16_t h = f.crouching ? kCrouchHurtH : kStandHurtH;
    return Rect{
        f.x - to_fixed(w / 2),
        f.y - to_fixed(h),
        to_fixed(w),
        to_fixed(h)
    };
}

bool sim_get_active_hitbox(const FighterState& f, Rect& out_box) {
    if (f.action != FighterAction::Attack || f.current_move == MoveId::None) {
        return false;
    }
    const MoveDef& move = get_move_def(f.current_move);
    if (move.spawns_projectile || move.active_frames == 0) {
        return false;
    }
    const uint16_t active_start = move.startup_frames;
    const uint16_t active_end = static_cast<uint16_t>(move.startup_frames + move.active_frames);
    if (f.action_frame < active_start || f.action_frame >= active_end) {
        return false;
    }
    out_box = make_box_relative(
        f.x, f.y, f.facing,
        move.hitbox.off_x,
        move.hitbox.off_y,
        move.hitbox.w,
        move.hitbox.h
    );
    return true;
}

Rect sim_get_projectile_box(const ProjectileState& p) {
    return Rect{p.x, p.y, to_fixed(p.w), to_fixed(p.h)};
}

}  // namespace sf2::core
