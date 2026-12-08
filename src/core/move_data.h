#pragma once

#include "core/fixed.h"

#include <cstdint>

namespace sf2::core {

// Exact SF2 Turbo SNES roster order (12 World Warriors & Bosses)
enum class CharacterId : uint8_t {
    Ryu = 0,
    Honda,
    Blanka,
    Guile,
    Ken,
    ChunLi,
    Zangief,
    Dhalsim,
    Balrog,
    Sagat,
    Vega,
    Bison,
    Count
};

enum class MoveId : uint8_t {
    None = 0,
    StandPunch,
    StandKick,
    CrouchPunch,
    CrouchKick,
    JumpPunch,
    JumpKick,
    Hadouken,
    Shoryuken,
    Tatsumaki,
    SonicBoom,
    FlashKick,
    Kikoken,
    LightningLegs,
    SumoHeadbutt,
    RollingAttack,
    SpinningPiledriver,
    YogaFire,
    DashStraight,
    TigerShot,
    FlyingBarcelona,
    PsychoCrusher,
    Throw,
    Count
};

enum class HitHeight : uint8_t {
    Mid = 0,  // Blockable standing or crouching
    Low,      // Must block crouching
    High      // Must block standing (overhead / jump-ins)
};

enum class MotionType : uint8_t {
    None = 0,
    QuarterCircleForward,
    QuarterCircleBack,
    DragonPunch,
    ChargeBackForward,
    ChargeDownUp,
    MashKick,
    MashPunch,
    CloseThrow
};

struct BoxDef {
    int16_t off_x = 0;
    int16_t off_y = 0;
    int16_t w = 0;
    int16_t h = 0;
};

struct MoveDef {
    MoveId id = MoveId::None;

    uint8_t startup_frames = 0;
    uint8_t active_frames = 0;
    uint8_t recovery_frames = 0;

    uint16_t damage = 0;
    uint16_t chip_damage = 0;
    uint8_t hitstun = 0;
    uint8_t blockstun = 0;
    uint8_t hitstop = 0;

    Fixed hit_pushback = 0;
    Fixed block_pushback = 0;

    HitHeight hit_height = HitHeight::Mid;
    bool cancellable_into_special = false;
    bool air_only = false;
    bool causes_knockdown = false;
    bool unblockable = false;
    uint8_t invincible_frames = 0;

    Fixed launch_vx = 0;
    Fixed launch_vy = 0;

    BoxDef hitbox = {};

    bool spawns_projectile = false;
    uint8_t projectile_spawn_frame = 0;
    Fixed projectile_speed = 0;
    BoxDef projectile_box = {};

    MotionType motion = MotionType::None;
    uint16_t button_mask = 0;
    bool requires_crouch = false;

    constexpr uint16_t total_frames() const {
        return static_cast<uint16_t>(startup_frames) +
               static_cast<uint16_t>(active_frames) +
               static_cast<uint16_t>(recovery_frames);
    }
};

}  // namespace sf2::core
