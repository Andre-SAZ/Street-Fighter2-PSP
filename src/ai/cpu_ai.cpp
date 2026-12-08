#include "ai/cpu_ai.h"

#include "core/fixed.h"
#include "core/move_table.h"

namespace sf2::ai {

namespace {

uint32_t det_hash(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

uint16_t dir_forward(int8_t facing) {
    return (facing >= 0) ? sf2::core::kDirRight : sf2::core::kDirLeft;
}

uint16_t dir_back(int8_t facing) {
    return (facing >= 0) ? sf2::core::kDirLeft : sf2::core::kDirRight;
}

}  // namespace

sf2::core::InputFrame cpu_ai_decide(
    const sf2::core::GameState& state,
    uint8_t cpu_idx,
    uint8_t difficulty
) {
    sf2::core::InputFrame out{};
    if (state.round_phase != sf2::core::RoundPhase::Fight) {
        return out;
    }

    const sf2::core::FighterState& self = state.fighters[cpu_idx];
    const sf2::core::FighterState& opp = state.fighters[1 - cpu_idx];
    const int32_t dist = sf2::core::to_px((opp.x >= self.x) ? (opp.x - self.x) : (self.x - opp.x));
    const uint16_t fwd = dir_forward(self.facing);
    const uint16_t back = dir_back(self.facing);
    const uint32_t r = det_hash(state.frame * 31u + cpu_idx * 997u);

    // 1. React to incoming opponent projectile (block or jump over)
    for (uint8_t i = 0; i < sf2::core::kMaxProjectiles; ++i) {
        const sf2::core::ProjectileState& p = state.projectiles[i];
        if (!p.active || p.owner == cpu_idx) continue;
        const int32_t pdist = sf2::core::to_px((p.x >= self.x) ? (p.x - self.x) : (self.x - p.x));
        if (pdist < 95) {
            out.buttons |= back;
            return out;
        }
    }

    // 2. React to opponent melee attack at close range (guard scales with difficulty 0..7★)
    if (opp.action == sf2::core::FighterAction::Attack && dist < 105) {
        const uint32_t guard_threshold = static_cast<uint32_t>(2 + difficulty);
        if ((det_hash(state.frame / 12u + cpu_idx) % 10u) < guard_threshold) {
            out.buttons |= back;
            const sf2::core::MoveDef& m = sf2::core::get_move_def(opp.current_move);
            if (m.hit_height == sf2::core::HitHeight::Low) {
                out.buttons |= sf2::core::kDirDown;
            }
            return out;
        }
    }

    // 3. Anti-air if opponent jumps in close
    if (opp.action == sf2::core::FighterAction::Jump && dist < 110) {
        if (self.character == sf2::core::CharacterId::Guile && self.down_charge_window > 0) {
            out.buttons |= sf2::core::kDirUp | sf2::core::kBtnHK;
            return out;
        }
        if ((state.frame % 14u) == 0) {
            out.buttons |= sf2::core::kBtnHK;
            return out;
        }
    }

    // 4. Character-specific zoning / charge behavior at mid-far range
    if (dist > 145) {
        const bool is_charge_char =
            self.character == sf2::core::CharacterId::Guile ||
            self.character == sf2::core::CharacterId::Honda ||
            self.character == sf2::core::CharacterId::Blanka ||
            self.character == sf2::core::CharacterId::Balrog ||
            self.character == sf2::core::CharacterId::Bison;

        if (is_charge_char) {
            if (self.back_charge >= sf2::core::kChargeRequiredFrames && (r % 16u) == 0) {
                out.buttons |= fwd | sf2::core::kBtnMP;
            } else {
                out.buttons |= back | sf2::core::kDirDown;
            }
            return out;
        }

        // Projectile zoners: Ryu / Ken / Chun-Li / Dhalsim / Sagat
        if (self.character != sf2::core::CharacterId::Zangief &&
            self.character != sf2::core::CharacterId::Vega) {
            const uint32_t cycle = state.frame % 90u;
            if (cycle == 40u) {
                out.buttons |= sf2::core::kDirDown;
                return out;
            }
            if (cycle == 41u) {
                out.buttons |= sf2::core::kDirDown | fwd;
                return out;
            }
            if (cycle == 42u) {
                out.buttons |= fwd | sf2::core::kBtnMP;
                return out;
            }
        }

        // Advance toward opponent
        out.buttons |= fwd;
        return out;
    }

    // 5. Mid range (75..145 px): footsies walk & pokes
    if (dist > 75) {
        const uint32_t phase = (state.frame / 18u) % 4u;
        if (phase == 0 || phase == 2) {
            out.buttons |= fwd;
        } else if (phase == 3) {
            out.buttons |= back;
        }
        if ((state.frame % 23u) == 0) {
            if ((r % 3u) == 0) {
                out.buttons |= sf2::core::kDirDown | sf2::core::kBtnHK;  // low sweep
            } else {
                out.buttons |= sf2::core::kBtnMK;  // standing kick poke
            }
        }
        return out;
    }

    // 6. Close range (<= 75 px): punches, sweeps, throws, or Chun-Li Lightning Legs
    if (self.character == sf2::core::CharacterId::ChunLi && (state.frame % 4u) == 0 && (state.frame % 40u) < 16u) {
        out.buttons |= sf2::core::kBtnLK;
        return out;
    }

    if ((state.frame % 17u) == 0) {
        const uint32_t pick = r % 4u;
        if (pick == 0) {
            out.buttons |= fwd | sf2::core::kBtnHP;  // Close throw
        } else if (pick == 1) {
            out.buttons |= sf2::core::kDirDown | sf2::core::kBtnHK;  // Low sweep
        } else if (pick == 2) {
            out.buttons |= sf2::core::kBtnMP;  // Stand punch
        } else {
            out.buttons |= sf2::core::kDirDown | sf2::core::kBtnLP;  // Crouch jab
        }
        return out;
    }

    // Brief defensive spacing between attacks
    if ((state.frame % 30u) < 10u) {
        out.buttons |= back;
    }
    return out;
}

}  // namespace sf2::ai
