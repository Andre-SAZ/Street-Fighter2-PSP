#pragma once

#include "core/fixed.h"
#include "core/input.h"
#include "core/move_data.h"

#include <cstdint>
#include <type_traits>

namespace sf2::core {

// Native PSP 480x272 stage dimensions (1:1 crisp logical pixels).
inline constexpr int32_t kStageWidth = 480;
inline constexpr int32_t kStageHeight = 272;
inline constexpr Fixed kStageLeftWall = to_fixed(20);
inline constexpr Fixed kStageRightWall = to_fixed(460);
inline constexpr Fixed kGroundY = to_fixed(236);

inline constexpr int16_t kMaxHealth = 1000;
inline constexpr uint16_t kRoundTimerFrames = 99 * 60;
inline constexpr uint8_t kMaxProjectiles = 4;
inline constexpr uint8_t kMaxMoveSlots = 4;

enum AudioEventBit : uint16_t {
    kSfxWhiff    = 1u << 0,
    kSfxHit      = 1u << 1,
    kSfxBlock    = 1u << 2,
    kSfxHadouken = 1u << 3,
    kSfxKo       = 1u << 4,
};

enum class FighterAction : uint8_t {
    Idle = 0,
    WalkForward,
    WalkBack,
    Crouch,
    Jump,
    Attack,
    Hitstun,
    Blockstun,
    Knockdown
};

struct FighterState {
    Fixed x = 0;
    Fixed y = 0;
    Fixed vx = 0;
    Fixed vy = 0;

    int8_t facing = 1;  // +1 = right, -1 = left
    int16_t health = kMaxHealth;

    FighterAction action = FighterAction::Idle;
    uint16_t action_frame = 0;

    MoveId current_move = MoveId::None;
    bool move_hit_connected = false;
    bool crouching = false;
    uint8_t stun_frames = 0;

    InputBuffer input_buffer = {};
    MoveId move_slots[kMaxMoveSlots] = {};
};

struct ProjectileState {
    bool active = false;
    uint8_t owner = 0;  // 0 = P1, 1 = P2

    Fixed x = 0;
    Fixed y = 0;
    Fixed vx = 0;

    int16_t w = 0;
    int16_t h = 0;

    uint16_t damage = 0;
    uint16_t chip_damage = 0;
    uint8_t hitstun = 0;
    uint8_t blockstun = 0;
    uint8_t hitstop = 0;

    Fixed hit_pushback = 0;
    Fixed block_pushback = 0;

    uint16_t lifetime = 0;
};

// Flat, pointer-free game state: safe to snapshot/restore via memcpy for rollback netcode.
struct GameState {
    uint32_t frame = 0;
    uint16_t round_timer_frames = kRoundTimerFrames;
    uint16_t audio_events = 0;  // Cleared every sim_step; read by platform audio layer
    uint8_t hitstop_frames = 0;
    uint8_t round_over = 0;  // 0 = ongoing, 1 = P1 wins, 2 = P2 wins, 3 = draw

    FighterState fighters[2] = {};
    ProjectileState projectiles[kMaxProjectiles] = {};
};

static_assert(std::is_trivially_copyable_v<FighterState>, "FighterState must be trivially copyable");
static_assert(std::is_trivially_copyable_v<ProjectileState>, "ProjectileState must be trivially copyable");
static_assert(std::is_trivially_copyable_v<GameState>, "GameState must be trivially copyable for memcpy rollback");

}  // namespace sf2::core
