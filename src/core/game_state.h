#pragma once

#include "core/fighter_def.h"
#include "core/fixed.h"
#include "core/input.h"
#include "core/move_data.h"

#include <cstdint>
#include <type_traits>

namespace sf2::core {

// Native PSP 480x272 viewport over a classic scrolling 768px-wide SF2 arena.
inline constexpr int32_t kViewportWidth = 480;
inline constexpr int32_t kViewportHeight = 272;
inline constexpr int32_t kStageWidth = 768;
inline constexpr int32_t kStageHeight = 272;
inline constexpr Fixed kStageLeftWall = to_fixed(24);
inline constexpr Fixed kStageRightWall = to_fixed(kStageWidth - 24);
inline constexpr Fixed kMaxFighterSeparation = to_fixed(432);
inline constexpr Fixed kGroundY = to_fixed(236);

inline constexpr int16_t kMaxHealth = 1000;
inline constexpr uint16_t kRoundTimerFrames = 99 * 60;
inline constexpr uint8_t kMaxProjectiles = 4;
inline constexpr uint8_t kChargeRequiredFrames = 40;
inline constexpr uint8_t kChargeReleaseWindow = 12;

enum AudioEventBit : uint32_t {
    kSfxWhiff     = 1u << 0,
    kSfxHit       = 1u << 1,  // Heavy hit (default)
    kSfxBlock     = 1u << 2,
    kSfxHadouken  = 1u << 3,
    kSfxKo        = 1u << 4,
    kSfxHitLight  = 1u << 5,
    kSfxSpecial   = 1u << 6,
    kSfxKnockdown = 1u << 7,
    kSfxDizzy     = 1u << 8,
    kSfxFight     = 1u << 9,
    kSfxHitMed    = 1u << 10,
    kVoxShoryuken = 1u << 11,
    kVoxTatsumaki = 1u << 12,
    kVoxSonicBoom = 1u << 13,
    kVoxYogaFire  = 1u << 14,
    kVoxTiger     = 1u << 15,
    kVoxYouWin     = 1u << 16,
    kVoxYouLose    = 1u << 17,
    kVoxPerfect    = 1u << 18,
    kVoxRound2     = 1u << 19,
    kVoxFinalRound = 1u << 20,
    kVoxKoFemale   = 1u << 21,
    kVoxChunLi     = 1u << 22,
};

enum class RoundPhase : uint8_t {
    Intro = 0,     // "ROUND X — FIGHT!"
    Fight,         // Active combat
    KoSlowMo,      // Dramatic SF2 slow-motion K.O.
    RoundEnd,      // Brief pause before next round
    MatchOver      // Winner reached 2 rounds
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
    Knockdown,
    Dizzy
};

struct FighterState {
    CharacterId character = CharacterId::Ryu;
    Fixed x = 0;
    Fixed y = 0;
    Fixed vx = 0;
    Fixed vy = 0;

    int8_t facing = 1;  // +1 = right, -1 = left
    int16_t health = kMaxHealth;
    int16_t max_health = kMaxHealth;

    FighterAction action = FighterAction::Idle;
    uint16_t action_frame = 0;

    MoveId current_move = MoveId::None;
    uint8_t move_strength = 1;  // 0 = Light, 1 = Medium, 2 = Heavy
    bool move_hit_connected = false;
    bool crouching = false;
    bool close_normal = false;
    bool redizzy_locked = false;
    uint8_t stun_frames = 0;
    uint8_t knockdown_frames = 0;
    uint8_t wakeup_invuln = 0;

    // Classic SF2 Dizzy (invisible stun meter)
    uint16_t dizzy_meter = 0;
    uint8_t dizzy_frames = 0;

    // Deterministic Charge (Guile) & Mash (Chun-Li / Honda / Blanka) counters
    uint8_t back_charge = 0;
    uint8_t back_charge_window = 0;
    uint8_t down_charge = 0;
    uint8_t down_charge_window = 0;
    uint8_t kick_mash_count = 0;
    uint8_t kick_mash_timer = 0;
    uint8_t punch_mash_count = 0;
    uint8_t punch_mash_timer = 0;

    InputBuffer input_buffer = {};
    bool custom_loadout = false;
    MoveId move_slots[kMaxMoveSlots] = {};
    MotionType move_motions[kMaxMoveSlots] = {};
    uint16_t move_buttons[kMaxMoveSlots] = {};
};

struct ProjectileState {
    bool active = false;
    uint8_t owner = 0;  // 0 = P1, 1 = P2
    MoveId move_id = MoveId::Hadouken;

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
    uint32_t audio_events = 0;  // Cleared every sim_step; read by platform audio layer
    uint8_t hitstop_frames = 0;

    // Best-of-3 match tracking
    uint8_t round_number = 1;
    uint8_t rounds_won[2] = {0, 0};
    RoundPhase round_phase = RoundPhase::Fight;
    uint16_t phase_timer = 0;
    uint8_t round_over = 0;  // 0 = ongoing, 1 = P1 wins round/match, 2 = P2 wins, 3 = draw
    bool perfect_round = false;

    uint32_t score[2] = {0, 0};
    uint8_t combo_count[2] = {0, 0};

    // Impact Hit/Block spark visual state (pure POD, memcpy-safe)
    Fixed spark_x = 0;
    Fixed spark_y = 0;
    uint8_t spark_type = 0;   // 0 = none, 1 = hit spark, 2 = block spark
    uint8_t spark_timer = 0;

    Fixed camera_x = 0;      // Left edge of 480px viewport in world coordinates

    FighterState fighters[2] = {};
    ProjectileState projectiles[kMaxProjectiles] = {};
};

static_assert(std::is_trivially_copyable_v<FighterState>, "FighterState must be trivially copyable");
static_assert(std::is_trivially_copyable_v<ProjectileState>, "ProjectileState must be trivially copyable");
static_assert(std::is_trivially_copyable_v<GameState>, "GameState must be trivially copyable for memcpy rollback");

}  // namespace sf2::core
