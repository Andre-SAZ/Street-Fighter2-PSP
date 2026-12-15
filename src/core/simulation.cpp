#include "core/simulation.h"

#include "core/fighter_def.h"
#include "core/move_table.h"

namespace sf2::core {

namespace {

constexpr Fixed kJumpVelXForward  = fixed_from_fraction(13, 5);   //  2.60 px/frame
constexpr Fixed kJumpVelXBack     = fixed_from_fraction(-11, 5);  // -2.20 px/frame
constexpr Fixed kGravity          = fixed_from_fraction(5, 8);    //  0.625 px/frame^2
constexpr Fixed kGroundFriction   = fixed_from_fraction(3, 4);    //  0.75 px/frame^2
constexpr Fixed kCloseNormalRange = to_fixed(52);

Fixed get_throw_range(CharacterId cid, MoveId mid) {
    if (mid == MoveId::SpinningPiledriver) return to_fixed(76);
    if (cid == CharacterId::Zangief) return to_fixed(64);
    if (cid == CharacterId::Honda || cid == CharacterId::Blanka) return to_fixed(58);
    return to_fixed(50);
}

uint8_t effective_startup(const FighterState& f, const MoveDef& m) {
    if (m.motion != MotionType::None || m.air_only) return m.startup_frames;
    if (f.move_strength == 0) {
        return (m.startup_frames > 3) ? static_cast<uint8_t>(m.startup_frames - 2) : 3;
    }
    if (f.move_strength == 2 && !f.close_normal) {
        return static_cast<uint8_t>(m.startup_frames + 2);
    }
    return m.startup_frames;
}

uint8_t effective_recovery(const FighterState& f, const MoveDef& m) {
    if (m.motion != MotionType::None || m.air_only) return m.recovery_frames;
    if (f.move_strength == 0) {
        return (m.recovery_frames > 5) ? static_cast<uint8_t>(m.recovery_frames - 3) : 5;
    }
    if (f.move_strength == 2) {
        return static_cast<uint8_t>(m.recovery_frames + 4);
    }
    return m.recovery_frames;
}

uint16_t effective_total_frames(const FighterState& f, const MoveDef& m) {
    return static_cast<uint16_t>(effective_startup(f, m)) +
           static_cast<uint16_t>(m.active_frames) +
           static_cast<uint16_t>(effective_recovery(f, m));
}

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
    if (x < min_x) return min_x;
    if (x > max_x) return max_x;
    return x;
}

bool is_at_wall(const FighterState& f, int8_t push_dir) {
    const Fixed min_x = kStageLeftWall + kHalfFighterWidth;
    const Fixed max_x = kStageRightWall - kHalfFighterWidth;
    return (push_dir < 0) ? (f.x <= min_x) : (f.x >= max_x);
}

bool is_invulnerable(const FighterState& f) {
    if (f.wakeup_invuln > 0 || f.action == FighterAction::Knockdown) {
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

void reset_round_positions(GameState& state, bool skip_intro) {
    state.round_timer_frames = kRoundTimerFrames;
    state.hitstop_frames = 0;
    state.round_over = 0;
    state.round_phase = skip_intro ? RoundPhase::Fight : RoundPhase::Intro;
    state.phase_timer = skip_intro ? 0 : 90;

    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        state.projectiles[i] = ProjectileState{};
    }

    for (uint8_t i = 0; i < 2; ++i) {
        FighterState& f = state.fighters[i];
        const CharacterId cid = f.character;
        const FighterProfile& prof = get_fighter_profile(cid);

        const bool keep_custom = f.custom_loadout;
        const int16_t custom_hp = f.max_health;
        MoveId saved_slots[kMaxMoveSlots] = {};
        MotionType saved_motions[kMaxMoveSlots] = {};
        uint16_t saved_buttons[kMaxMoveSlots] = {};
        if (keep_custom) {
            for (uint8_t m = 0; m < kMaxMoveSlots; ++m) {
                saved_slots[m] = f.move_slots[m];
                saved_motions[m] = f.move_motions[m];
                saved_buttons[m] = f.move_buttons[m];
            }
        }

        f = FighterState{};
        f.character = cid;
        f.y = kGroundY;
        if (keep_custom) {
            f.custom_loadout = true;
            f.max_health = (custom_hp > 0) ? custom_hp : prof.max_health;
            f.health = f.max_health;
            for (uint8_t m = 0; m < kMaxMoveSlots; ++m) {
                f.move_slots[m] = saved_slots[m];
                f.move_motions[m] = saved_motions[m];
                f.move_buttons[m] = saved_buttons[m];
            }
        } else {
            f.health = prof.max_health;
            f.max_health = prof.max_health;
            for (uint8_t m = 0; m < kMaxMoveSlots; ++m) {
                f.move_slots[m] = prof.move_slots[m];
            }
        }
    }

    state.fighters[0].x = to_fixed(294);
    state.fighters[0].facing = 1;
    state.fighters[1].x = to_fixed(474);
    state.fighters[1].facing = -1;
    state.camera_x = to_fixed((kStageWidth - kViewportWidth) / 2);
}

void update_charge_and_mash(FighterState& f) {
    const uint8_t dir = to_numpad_dir(f.input_buffer.get(0), f.facing);
    const bool holding_back = (dir == 4 || dir == 1 || dir == 7);
    const bool holding_down = (dir == 1 || dir == 2 || dir == 3);

    // Back charge (for Sonic Boom)
    if (holding_back) {
        if (f.back_charge < 60) ++f.back_charge;
        if (f.back_charge >= kChargeRequiredFrames) {
            f.back_charge_window = kChargeReleaseWindow;
        }
    } else {
        f.back_charge = 0;
        if (f.back_charge_window > 0) --f.back_charge_window;
    }

    // Down charge (for Flash Kick)
    if (holding_down) {
        if (f.down_charge < 60) ++f.down_charge;
        if (f.down_charge >= kChargeRequiredFrames) {
            f.down_charge_window = kChargeReleaseWindow;
        }
    } else {
        f.down_charge = 0;
        if (f.down_charge_window > 0) --f.down_charge_window;
    }

    // Kick mash tracker (for Chun-Li Lightning Legs)
    if (f.kick_mash_timer > 0) {
        --f.kick_mash_timer;
        if (f.kick_mash_timer == 0) f.kick_mash_count = 0;
    }
    if (f.input_buffer.button_just_pressed(kAnyKickMask)) {
        if (f.kick_mash_count < 10) ++f.kick_mash_count;
        f.kick_mash_timer = 24;
    }

    // Punch mash tracker (for Honda / Blanka & Dizzy recovery!)
    if (f.punch_mash_timer > 0) {
        --f.punch_mash_timer;
        if (f.punch_mash_timer == 0) f.punch_mash_count = 0;
    }
    if (f.input_buffer.button_just_pressed(kAnyPunchMask)) {
        if (f.punch_mash_count < 10) ++f.punch_mash_count;
        f.punch_mash_timer = 24;
    }
}

void spawn_projectile(GameState& state, uint8_t owner, const FighterState& f, const MoveDef& move) {
    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        if (!state.projectiles[i].active) {
            ProjectileState& p = state.projectiles[i];
            p = ProjectileState{};
            p.active = true;
            p.owner = owner;
            p.move_id = move.id;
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

            const InputFrame cur = f.input_buffer.get(0);
            Fixed speed = move.projectile_speed;
            if (cur.has(kBtnHP)) {
                speed += fixed_from_fraction(1, 1);
            } else if (cur.has(kBtnLP)) {
                speed -= fixed_from_fraction(1, 1);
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

void start_move(GameState& state, FighterState& f, MoveId id, MotionType used_motion = MotionType::None) {
    const MoveDef& def = get_move_def(id);
    const MotionType eff_motion = (used_motion != MotionType::None) ? used_motion : def.motion;
    const FighterState& opp = (&f == &state.fighters[0]) ? state.fighters[1] : state.fighters[0];
    f.action = FighterAction::Attack;
    f.action_frame = 0;
    f.current_move = id;
    f.move_hit_connected = false;
    f.crouching = def.requires_crouch;
    f.close_normal = (def.motion == MotionType::None && !def.air_only &&
                      abs_fixed(opp.x - f.x) <= kCloseNormalRange);

    // Detect 6-button strength (0=Light, 1=Medium, 2=Heavy)
    const InputFrame cur = f.input_buffer.get(0);
    if (cur.has(kBtnHP | kBtnHK)) {
        f.move_strength = 2;
    } else if (cur.has(kBtnLP | kBtnLK)) {
        f.move_strength = 0;
    } else {
        f.move_strength = 1;
    }

    if (eff_motion == MotionType::ChargeBackForward) {
        f.back_charge = 0;
        f.back_charge_window = 0;
    } else if (eff_motion == MotionType::ChargeDownUp) {
        f.down_charge = 0;
        f.down_charge_window = 0;
    } else if (eff_motion == MotionType::MashKick) {
        f.kick_mash_count = 0;
        f.kick_mash_timer = 0;
    } else if (eff_motion == MotionType::MashPunch) {
        f.punch_mash_count = 0;
        f.punch_mash_timer = 0;
    }

    if (!def.air_only) {
        if (def.launch_vx != 0 || def.launch_vy != 0) {
            f.vx = def.launch_vx * f.facing;
            f.vy = def.launch_vy;
        } else {
            f.vx = 0;
        }
    }

    switch (def.id) {
        case MoveId::Shoryuken:     state.audio_events |= kVoxShoryuken; break;
        case MoveId::Tatsumaki:     state.audio_events |= kVoxTatsumaki; break;
        case MoveId::SonicBoom:     state.audio_events |= kVoxSonicBoom; break;
        case MoveId::YogaFire:      state.audio_events |= kVoxYogaFire;  break;
        case MoveId::TigerShot:     state.audio_events |= kVoxTiger;     break;
        case MoveId::Kikoken:
        case MoveId::LightningLegs: state.audio_events |= kVoxChunLi;    break;
        default: break;
    }

    if (!def.spawns_projectile) {
        if (def.motion != MotionType::None && def.motion != MotionType::CloseThrow) {
            if (def.id != MoveId::Shoryuken && def.id != MoveId::Tatsumaki) {
                state.audio_events |= kSfxSpecial;
            }
        } else {
            state.audio_events |= kSfxWhiff;
        }
    }
}

MoveId check_triggered_move(
    const GameState& state,
    uint8_t player_idx,
    bool special_only,
    bool airborne,
    MotionType* out_motion = nullptr
) {
    if (out_motion) *out_motion = MotionType::None;
    const FighterState& f = state.fighters[player_idx];
    const FighterState& opp = state.fighters[1 - player_idx];
    const uint8_t dir = to_numpad_dir(f.input_buffer.get(0), f.facing);
    const bool holding_down = (dir == 1 || dir == 2 || dir == 3);
    const bool holding_forward = (dir == 6 || dir == 3 || dir == 9);
    const bool holding_up = (dir == 7 || dir == 8 || dir == 9);

    if (airborne) {
        if (special_only) return MoveId::None;
        for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
            const MoveId id = f.move_slots[i];
            if (id == MoveId::None) continue;
            const MoveDef& def = get_move_def(id);
            if (!def.air_only) continue;
            const uint16_t btn_mask = (f.move_buttons[i] != 0) ? f.move_buttons[i] : def.button_mask;
            if (f.input_buffer.button_just_pressed(btn_mask)) {
                return id;
            }
        }
        return MoveId::None;
    }

    // 1. Special motions (DP, Charge, Mash, QCF, QCB, CloseThrow)
    for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
        const MoveId id = f.move_slots[i];
        if (id == MoveId::None) continue;
        const MoveDef& def = get_move_def(id);
        const MotionType motion = (f.move_motions[i] != MotionType::None) ? f.move_motions[i] : def.motion;
        if (def.air_only || motion == MotionType::None) continue;
        if (def.spawns_projectile && has_active_projectile(state, player_idx)) continue;
        const uint16_t btn_mask = (f.move_buttons[i] != 0) ? f.move_buttons[i] : def.button_mask;
        if (!f.input_buffer.button_just_pressed(btn_mask)) continue;

        bool matched = false;
        switch (motion) {
            case MotionType::DragonPunch:
                matched = f.input_buffer.check_dp(f.facing);
                break;
            case MotionType::QuarterCircleForward:
                matched = f.input_buffer.check_qcf(f.facing);
                break;
            case MotionType::QuarterCircleBack:
                matched = f.input_buffer.check_qcb(f.facing);
                break;
            case MotionType::ChargeBackForward:
                matched = (holding_forward && f.back_charge_window > 0);
                break;
            case MotionType::ChargeDownUp:
                matched = (holding_up && f.down_charge_window > 0);
                break;
            case MotionType::MashKick:
                matched = (f.kick_mash_count >= 3);
                break;
            case MotionType::MashPunch:
                matched = (f.punch_mash_count >= 3);
                break;
            case MotionType::CloseThrow:
                if (!special_only) {
                    const bool holding_horiz = (dir == 6 || dir == 4);
                    const Fixed range = get_throw_range(f.character, id);
                    const bool close_enough = abs_fixed(opp.x - f.x) <= range;
                    matched = (holding_horiz && close_enough && is_grounded(opp) && !is_invulnerable(opp));
                }
                break;
            default:
                break;
        }
        if (matched) {
            if (out_motion) *out_motion = motion;
            return id;
        }
    }

    if (special_only) return MoveId::None;

    // 2. Grounded normals
    for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
        const MoveId id = f.move_slots[i];
        if (id == MoveId::None) continue;
        const MoveDef& def = get_move_def(id);
        const MotionType motion = (f.move_motions[i] != MotionType::None) ? f.move_motions[i] : def.motion;
        if (def.air_only || motion != MotionType::None) continue;
        if (def.requires_crouch != holding_down) continue;
        const uint16_t btn_mask = (f.move_buttons[i] != 0) ? f.move_buttons[i] : def.button_mask;
        if (f.input_buffer.button_just_pressed(btn_mask)) {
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
    const FighterProfile& prof = get_fighter_profile(f.character);

    if (f.wakeup_invuln > 0) {
        --f.wakeup_invuln;
    }
    if (f.dizzy_meter > 0 && f.action != FighterAction::Hitstun && f.action != FighterAction::Dizzy) {
        f.dizzy_meter = (f.dizzy_meter > 2) ? static_cast<uint16_t>(f.dizzy_meter - 2) : 0;
    }
    if (f.action == FighterAction::Idle || f.action == FighterAction::WalkForward ||
        f.action == FighterAction::WalkBack || f.action == FighterAction::Crouch ||
        f.action == FighterAction::Jump) {
        f.redizzy_locked = false;
    }

    // Dizzy state (stars overhead; mashing buttons/directions recovers faster!)
    if (f.action == FighterAction::Dizzy) {
        ++f.action_frame;
        apply_ground_friction(f);
        f.x = clamp_stage_x(f.x + f.vx);
        if (f.dizzy_frames > 0) {
            --f.dizzy_frames;
            if (f.input_buffer.button_just_pressed(kAnyPunchMask | kAnyKickMask) && f.dizzy_frames > 4) {
                f.dizzy_frames = static_cast<uint8_t>(f.dizzy_frames - 4);
            }
        }
        if (f.dizzy_frames == 0) {
            f.action = FighterAction::Idle;
            f.action_frame = 0;
            f.dizzy_meter = 0;
        }
        return;
    }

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
            state.combo_count[1 - idx] = 0;
            if (f.dizzy_meter >= 360 && !f.redizzy_locked) {
                f.action = FighterAction::Dizzy;
                f.action_frame = 0;
                f.dizzy_frames = 110;
                f.dizzy_meter = 0;
                f.redizzy_locked = true;
                f.vx = 0;
                state.audio_events |= kSfxDizzy;
            } else {
                f.action = f.crouching ? FighterAction::Crouch : FighterAction::Idle;
                f.action_frame = 0;
                f.vx = 0;
            }
        }
        return;
    }

    if (f.action == FighterAction::Knockdown) {
        ++f.action_frame;
        const bool was_airborne = !is_grounded(f);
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
            if (was_airborne) {
                state.audio_events |= kSfxKnockdown;
            }
        }
        if (f.health > 0 && is_grounded(f)) {
            if (f.knockdown_frames > 0) --f.knockdown_frames;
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

    if (f.action == FighterAction::Attack) {
        const MoveDef& move = get_move_def(f.current_move);

        // CrouchHK sweep (strength 2) is non-cancellable; CrouchLK/MK and other cancellables cancel into specials!
        const bool can_cancel = move.cancellable_into_special &&
                                !(f.current_move == MoveId::CrouchKick && f.move_strength == 2);
        if (can_cancel && f.move_hit_connected && is_grounded(f) &&
            state.round_phase == RoundPhase::Fight) {
            const bool allow_chain = (f.move_strength == 0) && (move.motion == MotionType::None);
            MotionType cancel_motion = MotionType::None;
            const MoveId cancel_move = check_triggered_move(state, idx, !allow_chain, false, &cancel_motion);
            if (cancel_move != MoveId::None) {
                start_move(state, f, cancel_move, cancel_motion);
                return;
            }
        }

        ++f.action_frame;
        if (move.spawns_projectile && f.action_frame == move.projectile_spawn_frame) {
            spawn_projectile(state, idx, f, move);
            if (f.current_move == MoveId::Hadouken) {
                state.audio_events |= kSfxHadouken;
            }
        }

        const uint8_t eff_startup = effective_startup(f, move);
        const bool horizontal_rush =
            (f.current_move == MoveId::Tatsumaki ||
             f.current_move == MoveId::SumoHeadbutt ||
             f.current_move == MoveId::RollingAttack ||
             f.current_move == MoveId::DashStraight ||
             f.current_move == MoveId::PsychoCrusher) &&
            (f.action_frame >= eff_startup) &&
            (f.action_frame < static_cast<uint16_t>(eff_startup + move.active_frames));

        if (horizontal_rush) {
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
            if (move.air_only) {
                f.current_move = MoveId::None;
                f.move_hit_connected = false;
                f.action = FighterAction::Idle;
                f.action_frame = 0;
                f.vx = 0;
                return;
            }
        }

        if (f.action_frame >= effective_total_frames(f, move) && is_grounded(f)) {
            f.current_move = MoveId::None;
            f.move_hit_connected = false;
            f.action = FighterAction::Idle;
            f.action_frame = 0;
            f.vx = 0;
        }
        return;
    }

    if (f.action == FighterAction::Jump) {
        if (state.round_phase == RoundPhase::Fight) {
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

    // Auto-facing toward opponent when grounded and controllable
    if (opp.x != f.x) {
        f.facing = (opp.x > f.x) ? 1 : -1;
    }

    if (state.round_phase != RoundPhase::Fight) {
        f.vx = 0;
        f.action = FighterAction::Idle;
        f.crouching = false;
        ++f.action_frame;
        return;
    }

    MotionType trig_motion = MotionType::None;
    const MoveId triggered = check_triggered_move(state, idx, false, false, &trig_motion);
    if (triggered != MoveId::None) {
        start_move(state, f, triggered, trig_motion);
        return;
    }

    const uint8_t dir = to_numpad_dir(f.input_buffer.get(0), f.facing);

    // Jump (7, 8, 9)
    if (dir == 7 || dir == 8 || dir == 9) {
        f.action = FighterAction::Jump;
        f.action_frame = 0;
        f.crouching = false;
        f.vy = prof.jump_vel_y;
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

    // Walk forward / Walk back / Proximity Guard / Idle
    f.crouching = false;
    const bool prox_guard =
        (dir == 4) &&
        (opp.action == FighterAction::Attack) &&
        (abs_fixed(opp.x - f.x) < to_fixed(120));

    if (dir == 6) {
        f.action = FighterAction::WalkForward;
        f.vx = prof.walk_forward_speed * f.facing;
    } else if (prox_guard) {
        f.action = FighterAction::Idle;
        f.vx = 0;
    } else if (dir == 4) {
        f.action = FighterAction::WalkBack;
        f.vx = -prof.walk_back_speed * f.facing;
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

    const Rect b1 = sim_get_pushbox(p1);
    const Rect b2 = sim_get_pushbox(p2);
    if (rect_intersects(b1, b2)) {
        const Fixed center1 = b1.x + (b1.w / 2);
        const Fixed center2 = b2.x + (b2.w / 2);
        const Fixed min_dist = (b1.w + b2.w) / 2;
        const Fixed diff = center2 - center1;
        const Fixed overlap = min_dist - abs_fixed(diff);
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

    const Fixed mid_x = (p1.x + p2.x) / 2;
    Fixed cam = mid_x - to_fixed(kViewportWidth / 2);
    const Fixed max_cam = to_fixed(kStageWidth - kViewportWidth);
    if (cam < 0) cam = 0;
    if (cam > max_cam) cam = max_cam;
    state.camera_x = cam;
}

bool can_block_hit(const FighterState& attacker, const FighterState& defender, HitHeight height, bool unblockable) {
    if (unblockable || !is_grounded(defender)) return false;
    if (defender.action == FighterAction::Attack ||
        defender.action == FighterAction::Hitstun ||
        defender.action == FighterAction::Knockdown ||
        defender.action == FighterAction::Dizzy) {
        return false;
    }

    // Authentic SF2 cross-up guard check: block direction is relative to attacker's actual X position!
    const int8_t guard_facing = (attacker.x > defender.x)
        ? 1
        : ((attacker.x < defender.x) ? -1 : defender.facing);
    const uint8_t dir = to_numpad_dir(defender.input_buffer.get(0), guard_facing);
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

    const bool blocked = can_block_hit(atk, def, height, unblockable);
    int8_t push_dir = (def.x >= atk.x) ? 1 : -1;

    // Back-Throw side swap: holding Back during a Close Throw tosses defender behind attacker!
    if (unblockable && !is_projectile) {
        const uint8_t atk_dir = to_numpad_dir(atk.input_buffer.get(0), atk.facing);
        if (atk_dir == 4) {
            def.x = clamp_stage_x(atk.x - to_fixed(42) * atk.facing);
            push_dir = static_cast<int8_t>(-atk.facing);
        }
    }

    // Spawn Hit / Block visual spark at midpoint between fighters
    state.spark_x = (atk.x + def.x) / 2;
    state.spark_y = def.y - to_fixed(def.crouching ? 34 : 52);
    state.spark_type = blocked ? 2 : ((damage <= 55) ? 3 : 1);
    state.spark_timer = 10;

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
        if (damage >= 100 || causes_knockdown) {
            state.audio_events |= kSfxHit;
        } else if (damage >= 75) {
            state.audio_events |= kSfxHitMed;
        } else {
            state.audio_events |= kSfxHitLight;
        }

        // Combo counter, arcade score & Dizzy stun meter accumulation
        if (def.action == FighterAction::Hitstun || def.action == FighterAction::Dizzy) {
            if (state.combo_count[attacker_idx] < 99) ++state.combo_count[attacker_idx];
        } else {
            state.combo_count[attacker_idx] = 1;
        }
        state.score[attacker_idx] += static_cast<uint32_t>(damage) * 10u;

        if (def.action == FighterAction::Dizzy) {
            def.dizzy_frames = 0;
            def.dizzy_meter = 0;
            def.redizzy_locked = true;
        } else if (!def.redizzy_locked) {
            def.dizzy_meter = static_cast<uint16_t>(def.dizzy_meter + damage);
        }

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
        state.audio_events |= (def.character == CharacterId::ChunLi) ? kVoxKoFemale : kSfxKo;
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
    // True multi-hit specials (Chun-Li's 5-hit Lightning Legs & Ryu/Ken's 3-hit Tatsumaki!)
    for (uint8_t idx = 0; idx < 2; ++idx) {
        FighterState& f = state.fighters[idx];
        if (f.action == FighterAction::Attack && f.move_hit_connected) {
            const MoveDef& m = get_move_def(f.current_move);
            if (f.action_frame >= m.startup_frames) {
                const uint16_t rel = static_cast<uint16_t>(f.action_frame - m.startup_frames);
                if (f.current_move == MoveId::LightningLegs && rel > 0 && (rel % 5u) == 0u) {
                    f.move_hit_connected = false;
                } else if (f.current_move == MoveId::Tatsumaki && rel > 0 && (rel % 7u) == 0u) {
                    f.move_hit_connected = false;
                }
            }
        }
    }

    bool melee_hit[2] = {false, false};
    for (uint8_t atk_idx = 0; atk_idx < 2; ++atk_idx) {
        const FighterState& atk = state.fighters[atk_idx];
        const FighterState& def = state.fighters[1 - atk_idx];
        if (atk.move_hit_connected || is_invulnerable(def)) continue;
        Rect hitbox;
        if (sim_get_active_hitbox(atk, hitbox)) {
            if (rect_intersects(hitbox, sim_get_hurtbox(def))) {
                melee_hit[atk_idx] = true;
            }
        }
    }

    for (uint8_t atk_idx = 0; atk_idx < 2; ++atk_idx) {
        if (!melee_hit[atk_idx]) continue;
        FighterState& atk = state.fighters[atk_idx];
        const MoveDef& move = get_move_def(atk.current_move);
        atk.move_hit_connected = true;

        // 6-button Light/Medium/Heavy damage, stun & sweep knockdown scaling for normals
        uint16_t scaled_dmg = move.damage;
        uint8_t scaled_hitstun = move.hitstun;
        uint8_t scaled_blockstun = move.blockstun;
        bool causes_kd = move.causes_knockdown;
        if (move.motion == MotionType::None) {
            if (atk.move_strength == 0) {
                scaled_dmg = static_cast<uint16_t>((move.damage * 3u) / 4u);
                scaled_hitstun = (move.hitstun > 4) ? static_cast<uint8_t>(move.hitstun - 3) : move.hitstun;
                scaled_blockstun = (move.blockstun > 3) ? static_cast<uint8_t>(move.blockstun - 2) : move.blockstun;
            } else if (atk.move_strength == 2) {
                scaled_dmg = static_cast<uint16_t>((move.damage * 5u) / 4u);
                scaled_hitstun = static_cast<uint8_t>(move.hitstun + 3);
                scaled_blockstun = static_cast<uint8_t>(move.blockstun + 2);
            }
            // Only Heavy CrouchKick (CrouchHK sweep) causes knockdown; CrouchLK/MK leave foe standing for combos!
            if (atk.current_move == MoveId::CrouchKick) {
                causes_kd = (atk.move_strength == 2);
            }
        }

        apply_impact(
            state, atk_idx, static_cast<uint8_t>(1 - atk_idx),
            scaled_dmg, move.chip_damage, scaled_hitstun, scaled_blockstun, move.hitstop,
            move.hit_pushback, move.block_pushback, move.hit_height,
            false, causes_kd, move.unblockable
        );
    }

    for (uint8_t i = 0; i < kMaxProjectiles; ++i) {
        ProjectileState& p = state.projectiles[i];
        if (!p.active) continue;
        const uint8_t def_idx = static_cast<uint8_t>(1 - p.owner);
        if (is_invulnerable(state.fighters[def_idx])) continue;
        if (rect_intersects(sim_get_projectile_box(p), sim_get_hurtbox(state.fighters[def_idx]))) {
            p.active = false;
            apply_impact(
                state, p.owner, def_idx,
                p.damage, p.chip_damage, p.hitstun, p.blockstun, p.hitstop,
                p.hit_pushback, p.block_pushback, HitHeight::Mid,
                true, false, false
            );
        }
    }
}

void evaluate_round_end(GameState& state) {
    if (state.round_phase != RoundPhase::Fight) return;

    const bool p1_ko = state.fighters[0].health <= 0;
    const bool p2_ko = state.fighters[1].health <= 0;

    uint8_t winner = 0;
    bool by_ko = false;
    if (p1_ko && p2_ko) {
        winner = 3;
        by_ko = true;
    } else if (p2_ko) {
        winner = 1;
        by_ko = true;
    } else if (p1_ko) {
        winner = 2;
        by_ko = true;
    } else if (state.round_timer_frames == 0) {
        if (state.fighters[0].health > state.fighters[1].health) {
            winner = 1;
        } else if (state.fighters[1].health > state.fighters[0].health) {
            winner = 2;
        } else {
            winner = 3;
        }
    }

    if (winner != 0) {
        state.round_over = winner;
        state.perfect_round = false;
        if (winner == 1) {
            if (state.rounds_won[0] < 2) ++state.rounds_won[0];
            state.score[0] += 5000u + static_cast<uint32_t>(state.round_timer_frames / 60u) * 100u;
            if (state.fighters[0].health >= state.fighters[0].max_health) {
                state.perfect_round = true;
                state.score[0] += 30000u;
            }
        } else if (winner == 2) {
            if (state.rounds_won[1] < 2) ++state.rounds_won[1];
            state.score[1] += 5000u + static_cast<uint32_t>(state.round_timer_frames / 60u) * 100u;
            if (state.fighters[1].health >= state.fighters[1].max_health) {
                state.perfect_round = true;
                state.score[1] += 30000u;
            }
        }

        if (by_ko) {
            state.round_phase = RoundPhase::KoSlowMo;
            state.phase_timer = 54;  // Dramatic SF2 slow-motion K.O.
        } else {
            state.round_phase = RoundPhase::RoundEnd;
            state.phase_timer = 75;
            if (state.perfect_round) {
                state.audio_events |= kVoxPerfect;
            } else if (state.round_over == 1) {
                state.audio_events |= kVoxYouWin;
            } else if (state.round_over == 2) {
                state.audio_events |= kVoxYouLose;
            }
        }
    }
}

}  // namespace

void sim_init_match(GameState& state, CharacterId p1, CharacterId p2, bool skip_intro) {
    state = GameState{};
    state.round_number = 1;
    state.rounds_won[0] = 0;
    state.rounds_won[1] = 0;
    state.fighters[0].character = p1;
    state.fighters[1].character = p2;
    reset_round_positions(state, skip_intro);
}

void sim_init(GameState& state) {
    sim_init_match(state, CharacterId::Ryu, CharacterId::Ken, true);
}

void sim_configure_custom_fighter(
    GameState& state,
    uint8_t player_idx,
    CharacterId base_style,
    int16_t max_health,
    const MoveId specials[4],
    const MotionType special_motions[4],
    const uint16_t special_buttons[4]
) {
    if (player_idx > 1) return;
    FighterState& f = state.fighters[player_idx];
    const FighterProfile& prof = get_fighter_profile(base_style);

    f.character = base_style;
    f.custom_loadout = true;
    f.max_health = (max_health > 0) ? max_health : prof.max_health;
    f.health = f.max_health;

    for (uint8_t i = 0; i < kMaxMoveSlots; ++i) {
        f.move_slots[i] = MoveId::None;
        f.move_motions[i] = MotionType::None;
        f.move_buttons[i] = 0;
    }

    uint8_t cursor = 0;
    // Place DragonPunch motions first so →↓↘ takes input precedence over ↓↘→ when sharing Punch/Kick.
    for (int pass = 0; pass < 2; ++pass) {
        for (int s = 0; s < 4; ++s) {
            const MoveId mid = specials ? specials[s] : MoveId::None;
            if (mid == MoveId::None) continue;
            const MoveDef& def = get_move_def(mid);
            const MotionType eff_mot = (special_motions && special_motions[s] != MotionType::None)
                ? special_motions[s]
                : def.motion;
            const bool is_dp = (eff_mot == MotionType::DragonPunch);
            if ((pass == 0 && !is_dp) || (pass == 1 && is_dp)) continue;
            if (cursor < kMaxMoveSlots) {
                f.move_slots[cursor] = mid;
                f.move_motions[cursor] = (special_motions != nullptr) ? special_motions[s] : MotionType::None;
                f.move_buttons[cursor] = (special_buttons != nullptr) ? special_buttons[s] : 0;
                ++cursor;
            }
        }
    }

    // Standard universal throw + 6 normals from base style
    constexpr MoveId kCoreKit[7] = {
        MoveId::Throw,
        MoveId::CrouchKick,
        MoveId::CrouchPunch,
        MoveId::StandKick,
        MoveId::StandPunch,
        MoveId::JumpKick,
        MoveId::JumpPunch
    };
    for (MoveId mid : kCoreKit) {
        if (cursor < kMaxMoveSlots) {
            f.move_slots[cursor++] = mid;
        }
    }
}

void sim_step(GameState& state, InputFrame p1_input, InputFrame p2_input) {
    ++state.frame;
    state.audio_events = 0;
    if (state.spark_timer > 0) {
        --state.spark_timer;
        if (state.spark_timer == 0) state.spark_type = 0;
    }

    state.fighters[0].input_buffer.push(p1_input);
    state.fighters[1].input_buffer.push(p2_input);
    update_charge_and_mash(state.fighters[0]);
    update_charge_and_mash(state.fighters[1]);

    // Round phase transitions
    if (state.round_phase == RoundPhase::Intro) {
        if (state.phase_timer == 89u) {
            if (state.round_number == 1) {
                state.audio_events |= kSfxFight;
            } else if (state.round_number == 2) {
                state.audio_events |= kVoxRound2;
            } else {
                state.audio_events |= kVoxFinalRound;
            }
        }
        if (state.phase_timer > 0) --state.phase_timer;
        if (state.phase_timer == 0) {
            state.round_phase = RoundPhase::Fight;
        }
        update_fighter(state, 0);
        update_fighter(state, 1);
        return;
    }

    if (state.round_phase == RoundPhase::KoSlowMo) {
        if (state.phase_timer > 0) --state.phase_timer;
        if (state.phase_timer == 0) {
            state.round_phase = RoundPhase::RoundEnd;
            state.phase_timer = 75;
            if (state.perfect_round) {
                state.audio_events |= kVoxPerfect;
            } else if (state.round_over == 1) {
                state.audio_events |= kVoxYouWin;
            } else if (state.round_over == 2) {
                state.audio_events |= kVoxYouLose;
            }
        }
        // Classic SF2 slow-motion K.O.: step physics 1 out of every 3 frames!
        if ((state.frame % 3) != 0) {
            return;
        }
        update_fighter(state, 0);
        update_fighter(state, 1);
        resolve_pushboxes_and_camera(state);
        update_projectiles(state);
        return;
    }

    if (state.round_phase == RoundPhase::RoundEnd) {
        if (state.phase_timer > 0) --state.phase_timer;
        update_fighter(state, 0);
        update_fighter(state, 1);
        if (state.phase_timer == 0) {
            if (state.rounds_won[0] >= 2 || state.rounds_won[1] >= 2) {
                state.round_phase = RoundPhase::MatchOver;
            } else {
                ++state.round_number;
                reset_round_positions(state, false);
            }
        }
        return;
    }

    if (state.round_phase == RoundPhase::MatchOver) {
        update_fighter(state, 0);
        update_fighter(state, 1);
        return;
    }

    // Active Fight phase
    if (state.hitstop_frames > 0) {
        --state.hitstop_frames;
        return;
    }

    if (state.round_timer_frames > 0) {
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
    const uint16_t active_start = effective_startup(f, move);
    const uint16_t active_end = static_cast<uint16_t>(active_start + move.active_frames);
    if (f.action_frame < active_start || f.action_frame >= active_end) {
        return false;
    }
    int16_t box_w = move.hitbox.w;
    if (move.motion == MotionType::None && !move.air_only) {
        if (f.move_strength == 0 && box_w > 24) {
            box_w = static_cast<int16_t>(box_w - 6);
        } else if (f.move_strength == 2 && !f.close_normal) {
            box_w = static_cast<int16_t>(box_w + 10);
        }
        // Dhalsim stretching Yoga limbs on Far Medium / Far Heavy normals!
        if (f.character == CharacterId::Dhalsim && !f.close_normal) {
            if (f.move_strength == 1) box_w = static_cast<int16_t>(box_w + 28);
            else if (f.move_strength == 2) box_w = static_cast<int16_t>(box_w + 48);
        }
    }
    out_box = make_box_relative(
        f.x, f.y, f.facing,
        move.hitbox.off_x,
        move.hitbox.off_y,
        box_w,
        move.hitbox.h
    );
    return true;
}

Rect sim_get_projectile_box(const ProjectileState& p) {
    return Rect{p.x, p.y, to_fixed(p.w), to_fixed(p.h)};
}

}  // namespace sf2::core
