#include "ai/cpu_ai.h"
#include "core/fighter_def.h"
#include "core/fixed.h"
#include "core/game_state.h"
#include "core/input.h"
#include "core/move_table.h"
#include "core/simulation.h"
#include "net/rollback.h"
#include "world/avatar.h"
#include "world/master_db.h"
#include "world/tilemap.h"
#include "world/world_save.h"

#include <cstdio>
#include <cstring>

using namespace sf2::core;

namespace {

int g_failures = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        if (!(cond)) {                                                        \
            std::printf("[FAIL] %s (line %d)\n", (msg), __LINE__);            \
            ++g_failures;                                                     \
        }                                                                     \
    } while (0)

void test_memcpy_determinism() {
    GameState a;
    sim_init(a);

    // Step 20 frames with movement
    for (int i = 0; i < 20; ++i) {
        sim_step(a, InputFrame{kDirRight}, InputFrame{kDirLeft});
    }

    // Snapshot via raw memcpy (simulating rollback save)
    GameState snapshot;
    std::memcpy(&snapshot, &a, sizeof(GameState));

    // Advance 'a' by 30 frames with attack + jump
    for (int i = 0; i < 30; ++i) {
        InputFrame p1 = (i == 5) ? InputFrame{kBtnLP} : InputFrame{kDirRight};
        InputFrame p2 = (i == 2) ? InputFrame{kDirUp} : InputFrame{kDirLeft};
        sim_step(a, p1, p2);
    }

    // Restore from snapshot and replay exact same 30 frames
    GameState replayed;
    std::memcpy(&replayed, &snapshot, sizeof(GameState));
    for (int i = 0; i < 30; ++i) {
        InputFrame p1 = (i == 5) ? InputFrame{kBtnLP} : InputFrame{kDirRight};
        InputFrame p2 = (i == 2) ? InputFrame{kDirUp} : InputFrame{kDirLeft};
        sim_step(replayed, p1, p2);
    }

    CHECK(std::memcmp(&a, &replayed, sizeof(GameState)) == 0,
          "memcpy save/restore + replay must be bit-for-bit identical");
}

void test_hadouken_input_buffer_and_hit() {
    GameState state;
    sim_init(state);

    // Input QCF (↓, ↘, → + LP) over 3 frames
    sim_step(state, InputFrame{kDirDown}, InputFrame{});
    sim_step(state, InputFrame{kDirDown | kDirRight}, InputFrame{});
    sim_step(state, InputFrame{kDirRight | kBtnLP}, InputFrame{});

    CHECK(state.fighters[0].action == FighterAction::Attack,
          "P1 should enter Attack on QCF + LP");
    CHECK(state.fighters[0].current_move == MoveId::Hadouken,
          "QCF + LP must trigger MoveId::Hadouken");

    // Advance until projectile spawns and hits P2
    bool spawned = false;
    for (int i = 0; i < 80; ++i) {
        sim_step(state, InputFrame{}, InputFrame{});
        if (state.projectiles[0].active) {
            spawned = true;
        }
    }

    CHECK(spawned, "Hadouken projectile must spawn");
    CHECK(state.fighters[1].health < kMaxHealth,
          "Hadouken must deal damage to idle P2");
}

void test_standing_and_crouching_block() {
    GameState state;
    sim_init(state);

    // Move fighters close enough for melee
    state.fighters[0].x = to_fixed(220);
    state.fighters[1].x = to_fixed(260);

    // P1 does StandPunch (Mid), P2 holds Back (Right, since facing -1)
    sim_step(state, InputFrame{kBtnLP}, InputFrame{kDirRight});
    for (int i = 0; i < 12; ++i) {
        sim_step(state, InputFrame{}, InputFrame{kDirRight});
    }

    CHECK(state.fighters[1].health == kMaxHealth,
          "Standing block must prevent damage from normal StandPunch");
    CHECK(state.fighters[1].action == FighterAction::Blockstun,
          "Defender must enter Blockstun when blocking");

    // Reset and test CrouchKick (Low) vs standing block -> must HIT!
    sim_init(state);
    state.fighters[0].x = to_fixed(220);
    state.fighters[1].x = to_fixed(260);

    sim_step(state, InputFrame{kDirDown | kBtnLK}, InputFrame{kDirRight});
    for (int i = 0; i < 12; ++i) {
        sim_step(state, InputFrame{kDirDown}, InputFrame{kDirRight});
    }

    CHECK(state.fighters[1].health < kMaxHealth,
          "CrouchKick (Low) must hit a standing blocker");
}

void test_auto_facing_crossup() {
    GameState state;
    sim_init(state);
    state.fighters[0].x = to_fixed(480);
    state.fighters[1].x = to_fixed(280);

    sim_step(state, InputFrame{}, InputFrame{});

    CHECK(state.fighters[0].facing == -1, "P1 must auto-face left when right of P2");
    CHECK(state.fighters[1].facing == 1, "P2 must auto-face right when left of P1");
}

void test_shoryuken_tatsumaki_throw_and_camera() {
    GameState state;
    sim_init(state);

    // 1. Shoryuken (→, ↓, ↘ + LP)
    sim_step(state, InputFrame{kDirRight}, InputFrame{});
    sim_step(state, InputFrame{kDirDown}, InputFrame{});
    sim_step(state, InputFrame{kDirDown | kDirRight | kBtnLP}, InputFrame{});
    CHECK(state.fighters[0].current_move == MoveId::Shoryuken,
          "DP + LP must trigger MoveId::Shoryuken");

    // 2. Tatsumaki (↓, ↙, ← + LK)
    sim_init(state);
    sim_step(state, InputFrame{kDirDown}, InputFrame{});
    sim_step(state, InputFrame{kDirDown | kDirLeft}, InputFrame{});
    sim_step(state, InputFrame{kDirLeft | kBtnLK}, InputFrame{});
    CHECK(state.fighters[0].current_move == MoveId::Tatsumaki,
          "QCB + LK must trigger MoveId::Tatsumaki");

    // 3. Unblockable Close Throw vs blocking defender
    sim_init(state);
    state.fighters[0].x = to_fixed(360);
    state.fighters[1].x = to_fixed(396);
    sim_step(state, InputFrame{kDirRight | kBtnHP}, InputFrame{kDirRight});
    for (int i = 0; i < 8; ++i) {
        sim_step(state, InputFrame{}, InputFrame{kDirRight});
    }
    CHECK(state.fighters[1].health < kMaxHealth,
          "Close Throw must beat standing block");
    CHECK(state.fighters[1].action == FighterAction::Knockdown,
          "Close Throw must cause Knockdown");

    // 4. Scrolling camera follows fighters right
    const Fixed start_cam = state.camera_x;
    sim_init(state);
    for (int i = 0; i < 40; ++i) {
        sim_step(state, InputFrame{kDirRight}, InputFrame{kDirRight});
    }
    CHECK(state.camera_x > start_cam, "2D camera must scroll right when fighters move right");
}

void test_charge_mash_and_cpu_ai() {
    // 1. Guile Charge Back -> Forward + Punch = Sonic Boom
    GameState state;
    sim_init_match(state, CharacterId::Guile, CharacterId::Ryu, true);
    for (int i = 0; i < kChargeRequiredFrames + 2; ++i) {
        sim_step(state, InputFrame{kDirLeft}, InputFrame{});
    }
    sim_step(state, InputFrame{kDirRight | kBtnMP}, InputFrame{});
    CHECK(state.fighters[0].current_move == MoveId::SonicBoom,
          "Guile Back Charge -> Fwd+MP must trigger MoveId::SonicBoom");

    // 2. Guile Charge Down -> Up + Kick = Flash Kick
    sim_init_match(state, CharacterId::Guile, CharacterId::Ryu, true);
    for (int i = 0; i < kChargeRequiredFrames + 2; ++i) {
        sim_step(state, InputFrame{kDirDown}, InputFrame{});
    }
    sim_step(state, InputFrame{kDirUp | kBtnHK}, InputFrame{});
    CHECK(state.fighters[0].current_move == MoveId::FlashKick,
          "Guile Down Charge -> Up+HK must trigger MoveId::FlashKick");

    // 3. Chun-Li rapid Kick mash = Lightning Legs
    sim_init_match(state, CharacterId::ChunLi, CharacterId::Ryu, true);
    sim_step(state, InputFrame{kBtnLK}, InputFrame{});
    sim_step(state, InputFrame{}, InputFrame{});
    sim_step(state, InputFrame{kBtnLK}, InputFrame{});
    sim_step(state, InputFrame{}, InputFrame{});
    // Wait for first StandKick to finish or cancel; test fresh mash trigger
    sim_init_match(state, CharacterId::ChunLi, CharacterId::Ryu, true);
    state.fighters[0].kick_mash_count = 2;
    state.fighters[0].kick_mash_timer = 20;
    sim_step(state, InputFrame{kBtnLK}, InputFrame{});
    CHECK(state.fighters[0].current_move == MoveId::LightningLegs,
          "Chun-Li 3rd rapid kick must trigger MoveId::LightningLegs");

    // 4. Deterministic CPU AI produces identical match state on replay
    GameState a, b;
    sim_init_match(a, CharacterId::Ryu, CharacterId::Guile, true);
    sim_init_match(b, CharacterId::Ryu, CharacterId::Guile, true);
    for (int i = 0; i < 120; ++i) {
        sim_step(a, sf2::ai::cpu_ai_decide(a, 0), sf2::ai::cpu_ai_decide(a, 1));
        sim_step(b, sf2::ai::cpu_ai_decide(b, 0), sf2::ai::cpu_ai_decide(b, 1));
    }
    CHECK(std::memcmp(&a, &b, sizeof(GameState)) == 0,
          "CPU vs CPU simulation must be 100% deterministic");
}

void test_rollback_netcode_and_dizzy() {
    // 1. Authoritative zero-latency simulation over 12 frames
    GameState truth;
    sim_init_match(truth, CharacterId::Ryu, CharacterId::Ken, true);

    InputFrame p1_seq[12] = {};
    InputFrame p2_seq[12] = {};
    for (int f = 0; f < 12; ++f) {
        p1_seq[f] = InputFrame{kDirRight};
        p2_seq[f] = (f >= 4) ? InputFrame{kDirLeft | kBtnLP} : InputFrame{kDirLeft};
    }

    // Run rollback session where P2 inputs arrive 4 frames late (mispredicted!)
    sf2::net::RollbackSession sess;
    sf2::net::rollback_init(sess, truth);

    for (uint32_t f = 0; f < 12; ++f) {
        sim_step(truth, p1_seq[f], p2_seq[f]);
        sf2::net::rollback_advance_local(sess, p1_seq[f], 0);
        if (f >= 4) {
            sf2::net::rollback_receive_remote(sess, f - 4, p2_seq[f - 4], 0);
        }
    }
    for (uint32_t f = 8; f < 12; ++f) {
        sf2::net::rollback_receive_remote(sess, f, p2_seq[f], 0);
    }

    CHECK(sess.rollback_count > 0, "Rollback session must detect misprediction and rollback");
    CHECK(std::memcmp(&truth, &sess.current, sizeof(GameState)) == 0,
          "Rollback resimulation must match authoritative GameState bit-for-bit!");

    // 2. Verify 6-button Light vs Heavy damage scaling & Hit Spark spawn
    GameState s_lp, s_hp;
    sim_init(s_lp);
    sim_init(s_hp);
    s_lp.fighters[0].x = to_fixed(350);
    s_lp.fighters[1].x = to_fixed(390);
    s_hp.fighters[0].x = to_fixed(350);
    s_hp.fighters[1].x = to_fixed(390);
    sim_step(s_lp, InputFrame{kBtnLP}, InputFrame{});
    sim_step(s_hp, InputFrame{kBtnHP}, InputFrame{});
    for (int i = 0; i < 8; ++i) {
        sim_step(s_lp, InputFrame{}, InputFrame{});
        sim_step(s_hp, InputFrame{}, InputFrame{});
    }
    CHECK(s_hp.fighters[1].health < s_lp.fighters[1].health,
          "Heavy Punch (HP) must deal more damage than Light Punch (LP)");
    CHECK(s_hp.spark_type == 1 && s_hp.spark_timer > 0,
          "Melee hit must spawn a Hit Spark (spark_type == 1)");
}

void test_block5_mechanics() {
    // 1. Strict per-character throw range: Zangief (64px) grabs at 60px, Ryu (50px) does StandPunch and whiffs/no knockdown.
    GameState z;
    sim_init_match(z, CharacterId::Zangief, CharacterId::Ryu, true);
    z.round_phase = RoundPhase::Fight;
    z.fighters[0].x = to_fixed(300);
    z.fighters[1].x = to_fixed(360);
    GameState r;
    sim_init_match(r, CharacterId::Ryu, CharacterId::Ryu, true);
    r.round_phase = RoundPhase::Fight;
    r.fighters[0].x = to_fixed(300);
    r.fighters[1].x = to_fixed(360);
    sim_step(z, InputFrame{static_cast<uint16_t>(kDirRight | kBtnHP)}, InputFrame{});
    sim_step(r, InputFrame{static_cast<uint16_t>(kDirRight | kBtnHP)}, InputFrame{});
    CHECK(z.fighters[0].current_move == MoveId::Throw,
          "Zangief throw (64px) must trigger MoveId::Throw at 60px separation");
    CHECK(r.fighters[0].current_move != MoveId::Throw,
          "Ryu throw (50px) must NOT trigger MoveId::Throw at 60px separation");

    // 2. 6-Button CrouchMK (no knockdown + special-cancellable) vs CrouchHK (sweep knockdown).
    GameState mk, hk;
    sim_init_match(mk, CharacterId::Ryu, CharacterId::Ken, true);
    sim_init_match(hk, CharacterId::Ryu, CharacterId::Ken, true);
    mk.fighters[0].x = to_fixed(300);
    mk.fighters[1].x = to_fixed(350);
    hk.fighters[0].x = to_fixed(300);
    hk.fighters[1].x = to_fixed(350);
    sim_step(mk, InputFrame{static_cast<uint16_t>(kDirDown | kBtnMK)}, InputFrame{});
    sim_step(hk, InputFrame{static_cast<uint16_t>(kDirDown | kBtnHK)}, InputFrame{});
    bool mk_connected = false;
    for (int i = 0; i < 16; ++i) {
        if (!mk_connected && mk.fighters[0].move_hit_connected && mk.hitstop_frames == 0) {
            mk_connected = true;
            // Buffer QCF + LP right after CrouchMK connects to special-cancel into Hadouken!
            sim_step(mk, InputFrame{kDirDown}, InputFrame{});
            sim_step(mk, InputFrame{static_cast<uint16_t>(kDirDown | kDirRight)}, InputFrame{});
            sim_step(mk, InputFrame{static_cast<uint16_t>(kDirRight | kBtnLP)}, InputFrame{});
        } else {
            sim_step(mk, InputFrame{}, InputFrame{});
        }
        sim_step(hk, InputFrame{}, InputFrame{});
    }
    CHECK(mk.fighters[1].action != FighterAction::Knockdown && mk.fighters[1].health < kMaxHealth,
          "CrouchMK must deal damage without sweeping into Knockdown");
    CHECK(mk.fighters[0].current_move == MoveId::Hadouken,
          "CrouchMK must special-cancel into Hadouken on hit");
    CHECK(hk.fighters[1].action == FighterAction::Knockdown,
          "CrouchHK sweep must cause FighterAction::Knockdown");

    // 3. Dhalsim Far HP stretching Yoga limb vs Ryu Far HP at 105px separation.
    GameState dh, ry;
    sim_init_match(dh, CharacterId::Dhalsim, CharacterId::Guile, true);
    sim_init_match(ry, CharacterId::Ryu, CharacterId::Guile, true);
    const int16_t guile_start_hp = ry.fighters[1].health;
    dh.fighters[0].x = to_fixed(280);
    dh.fighters[1].x = to_fixed(385);
    ry.fighters[0].x = to_fixed(280);
    ry.fighters[1].x = to_fixed(385);
    sim_step(dh, InputFrame{kBtnHP}, InputFrame{});
    sim_step(ry, InputFrame{kBtnHP}, InputFrame{});
    for (int i = 0; i < 16; ++i) {
        sim_step(dh, InputFrame{}, InputFrame{});
        sim_step(ry, InputFrame{}, InputFrame{});
    }
    CHECK(dh.fighters[1].health < guile_start_hp,
          "Dhalsim Far HP must stretch and hit opponent at 105px");
    CHECK(ry.fighters[1].health == guile_start_hp,
          "Ryu Far HP must whiff at 105px");

    // 4. Aerial Cross-Up Guard: airborne attacker crossing behind defender.x requires opposite block direction.
    GameState cu_fail, cu_block;
    sim_init_match(cu_fail, CharacterId::Ryu, CharacterId::Ken, true);
    sim_init_match(cu_block, CharacterId::Ryu, CharacterId::Ken, true);
    // P2 is at x=340 facing Left (-1), while airborne P1 has crossed behind to x=352!
    GameState* gs_list[2] = {&cu_fail, &cu_block};
    for (int k = 0; k < 2; ++k) {
        GameState* gs = gs_list[k];
        gs->fighters[0].x = to_fixed(352);
        gs->fighters[0].y = kGroundY - to_fixed(24);
        gs->fighters[0].vy = to_fixed(2);
        gs->fighters[0].facing = -1;
        gs->fighters[0].action = FighterAction::Jump;
        gs->fighters[1].x = to_fixed(340);
        gs->fighters[1].facing = -1;
    }
    // P2 holding Right (old "back") gets crossed up; P2 holding Left (away from P1 at x=352) blocks!
    sim_step(cu_fail, InputFrame{kBtnMK}, InputFrame{kDirRight});
    sim_step(cu_block, InputFrame{kBtnMK}, InputFrame{kDirLeft});
    for (int i = 0; i < 10; ++i) {
        sim_step(cu_fail, InputFrame{}, InputFrame{kDirRight});
        sim_step(cu_block, InputFrame{}, InputFrame{kDirLeft});
    }
    CHECK(cu_fail.fighters[1].health < kMaxHealth,
          "Aerial cross-up behind defender must break old guard direction");
    CHECK(cu_block.fighters[1].health == kMaxHealth && cu_block.fighters[1].action == FighterAction::Blockstun,
          "Holding away from crossed-up attacker's true X position must block");

    // 5. Redizzy protection: hitting a Dizzy fighter locks dizzy meter accumulation until neutral recovery.
    GameState dz;
    sim_init_match(dz, CharacterId::Ryu, CharacterId::Ken, true);
    dz.fighters[0].x = to_fixed(300);
    dz.fighters[1].x = to_fixed(338);
    dz.fighters[1].action = FighterAction::Dizzy;
    dz.fighters[1].dizzy_frames = 120;
    sim_step(dz, InputFrame{kBtnLP}, InputFrame{});
    for (int i = 0; i < 8; ++i) {
        sim_step(dz, InputFrame{}, InputFrame{});
    }
    CHECK(dz.fighters[1].redizzy_locked && dz.fighters[1].dizzy_meter == 0,
          "Waking opponent from Dizzy with an attack must engage redizzy_locked");

    // 6. Time Over judgement: higher HP wins, equal HP = draw.
    GameState t;
    sim_init(t);
    t.round_phase = RoundPhase::Fight;
    t.fighters[1].health = kMaxHealth - 10;
    t.round_timer_frames = 0;
    sim_step(t, InputFrame{}, InputFrame{});
    CHECK(t.round_over == 1, "Time Over must award round to higher-HP P1");

    sim_init(t);
    t.round_phase = RoundPhase::Fight;
    t.round_timer_frames = 0;
    sim_step(t, InputFrame{}, InputFrame{});
    CHECK(t.round_over == 3, "Time Over with equal HP must be a Draw");
}

void test_custom_avatar_loadout_and_round_persistence() {
    GameState av;
    sim_init_match(av, CharacterId::Ryu, CharacterId::Ken, true);

    // Equip 4 cross-master specials with distinct per-slot command bindings:
    // Slot 0: SonicBoom mapped to QCF + Punch (no charge needed on this slot!)
    // Slot 1: YogaFire mapped to QCB + Punch (no collision with Slot 0 QCF!)
    // Slot 2: FlashKick mapped to DP + Kick (precedence-sorted ahead of QCF!)
    // Slot 3: LightningLegs on MashKick + Kick
    const MoveId specials[4] = {
        MoveId::SonicBoom,
        MoveId::YogaFire,
        MoveId::FlashKick,
        MoveId::LightningLegs
    };
    const MotionType motions[4] = {
        MotionType::QuarterCircleForward,
        MotionType::QuarterCircleBack,
        MotionType::DragonPunch,
        MotionType::MashKick
    };
    const uint16_t buttons[4] = {
        kAnyPunchMask,
        kAnyPunchMask,
        kAnyKickMask,
        kAnyKickMask
    };
    sim_configure_custom_fighter(av, 0, CharacterId::ChunLi, 1150, specials, motions, buttons);

    CHECK(av.fighters[0].custom_loadout, "Avatar must be marked custom_loadout");
    CHECK(av.fighters[0].max_health == 1150 && av.fighters[0].health == 1150,
          "Avatar custom max_health must apply");

    // 1. Trigger Slot 0 (SonicBoom via QCF + LP instead of Charge!)
    sim_step(av, InputFrame{kDirDown}, InputFrame{});
    sim_step(av, InputFrame{kDirDown | kDirRight}, InputFrame{});
    sim_step(av, InputFrame{kDirRight | kBtnLP}, InputFrame{});
    CHECK(av.fighters[0].current_move == MoveId::SonicBoom,
          "Avatar QCF + LP must trigger SonicBoom via slot motion override");

    // Wait for SonicBoom recovery + projectile expiry, then trigger Slot 1 (YogaFire via QCB + LP!)
    for (int i = 0; i < 40; ++i) sim_step(av, InputFrame{}, InputFrame{});
    av.projectiles[0].active = false;

    sim_step(av, InputFrame{kDirDown}, InputFrame{});
    sim_step(av, InputFrame{kDirDown | kDirLeft}, InputFrame{});
    sim_step(av, InputFrame{kDirLeft | kBtnLP}, InputFrame{});
    CHECK(av.fighters[0].current_move == MoveId::YogaFire,
          "Avatar QCB + LP must trigger YogaFire without colliding with QCF slot");

    // 2. Win Round 1 via Time Over and advance into Round 2 — custom loadout & HP MUST survive reset!
    for (int i = 0; i < 45; ++i) sim_step(av, InputFrame{}, InputFrame{});
    av.fighters[1].health = 200;
    av.round_timer_frames = 0;
    sim_step(av, InputFrame{}, InputFrame{});
    CHECK(av.round_phase == RoundPhase::RoundEnd && av.rounds_won[0] == 1,
          "Avatar must win Round 1 on Time Over");

    for (int i = 0; i < 180; ++i) {
        sim_step(av, InputFrame{}, InputFrame{});
    }
    CHECK(av.round_number == 2 && av.round_phase == RoundPhase::Fight,
          "Match must advance cleanly into Round 2 Fight phase");
    CHECK(av.fighters[0].custom_loadout && av.fighters[0].max_health == 1150 && av.fighters[0].health == 1150,
          "Avatar custom max_health and flag must survive Round 2 reset");

    // Verify overridden DP + HK triggers FlashKick in Round 2!
    sim_step(av, InputFrame{kDirRight}, InputFrame{});
    sim_step(av, InputFrame{kDirDown}, InputFrame{});
    sim_step(av, InputFrame{kDirDown | kDirRight | kBtnHK}, InputFrame{});
    CHECK(av.fighters[0].current_move == MoveId::FlashKick,
          "Avatar overridden DP + HK FlashKick must still work in Round 2");
}

void test_world_tour_masters_tilemap_and_save() {
    // 1. 16 Roster Masters (12 active SF2T + 4 locked New Challengers) + 1 secret Akuma slot
    int active_count = 0;
    int locked_count = 0;
    for (uint8_t i = 0; i < sf2::world::kTotalMasterSlots; ++i) {
        const auto& m = sf2::world::get_master_def(static_cast<sf2::world::MasterId>(i));
        if (m.implemented) ++active_count;
        else               ++locked_count;
    }
    CHECK(sf2::world::kCoreRosterMasterCount == 16 && sf2::world::kTotalMasterSlots == 17,
          "Master table must define 16 core slots + 1 secret slot");
    CHECK(active_count == 12 && locked_count == 5,
          "12 SF2 Turbo masters must be active and 4 New Challengers + Akuma locked");

    // 2. All 12 Maps (4 Exteriors + 8 Enterable Interiors): walkable spawns, door warps, NPCs, camera
    for (uint16_t m = 0; m < sf2::world::kTotalMaps; ++m) {
        const auto& meta = sf2::world::map_get_meta(m);
        CHECK(!sf2::world::tilemap_rect_collides(m, meta.spawn_x, meta.spawn_y, 5, 5),
              "Every World Tour map spawn point (exterior & interior) must be walkable");
        for (uint8_t w = 0; w < meta.warp_count; ++w) {
            const auto& warp = meta.warps[w];
            CHECK(!sf2::world::tile_is_solid(sf2::world::tilemap_get(m, warp.tile_col, warp.tile_row)),
                  "Every Door/Exit warp trigger tile must be walkable");
            CHECK(!sf2::world::tilemap_rect_collides(warp.target_map, warp.target_x, warp.target_y, 5, 5),
                  "Every Door/Exit warp destination must be walkable");
        }
    }
    // Verify key NPC coordinates across exteriors & interiors are walkable
    const struct { uint16_t map_id; int16_t x; int16_t y; } kNpcChecks[] = {
        {0, 216, 360},
        {1, 456, 328}, {1, 152, 328},
        {2, 152, 88},  {2, 152, 344},
        {3, 120, 328}, {3, 488, 328}, {3, 184, 216},
        {4, 160, 88},  {5, 160, 88},  {6, 160, 88},  {7, 160, 88},
        {8, 160, 88},  {9, 160, 88},  {10, 160, 88}, {11, 160, 80},
    };
    for (const auto& nc : kNpcChecks) {
        CHECK(!sf2::world::tilemap_rect_collides(nc.map_id, nc.x, nc.y, 5, 5),
              "Every World Tour NPC spawn coordinate must be walkable");
    }

    int16_t px = 200;
    int16_t py = 168;
    // Walk straight north until hitting Suzaku Dojo wall — must stop cleanly without penetrating solid tile
    for (int i = 0; i < 120; ++i) {
        sf2::world::tilemap_move_and_slide(0, px, py, 0, -2, 6, 6);
    }
    CHECK(!sf2::world::tilemap_rect_collides(0, px, py, 6, 6) && py > 16,
          "Axis-separated tilemap collision must halt cleanly against solid wall");

    int16_t cam_x = 0, cam_y = 0;
    sf2::world::tilemap_update_camera(10, 10, cam_x, cam_y);
    CHECK(cam_x == 0 && cam_y == 0, "Top-left camera must clamp at (0,0)");
    sf2::world::tilemap_update_camera(630, 410, cam_x, cam_y);
    CHECK(cam_x == sf2::world::kMapPixelWidth - kViewportWidth &&
          cam_y == sf2::world::kMapPixelHeight - kViewportHeight,
          "Bottom-right camera must clamp cleanly to map dimensions (640x416 - 480x272)");

    // 3. Character Creation + AvatarProfile -> GameState + flat WorldTourSave v2 persistence
    sf2::world::WorldTourSave save_out{};
    sf2::world::world_save_init_default(save_out);
    CHECK(save_out.avatar_created == 0 && save_out.story_chapter == 1 && save_out.unlocked_districts_mask == 1,
          "New WorldTourSave must start at Character Creation, Chapter 1, District 0 only");

    sf2::world::avatar_set_name(save_out.avatar, "dragon");
    save_out.avatar.base_style = CharacterId::Guile;
    save_out.avatar.build_type = 2;  // TITAN (+100 HP)
    save_out.avatar.palette_id = 3;
    save_out.avatar.skin_tone = 2;
    save_out.avatar.hair_color = 4;
    sf2::world::avatar_apply_creation_defaults(save_out.avatar);
    CHECK(std::strcmp(save_out.avatar.name, "DRAGON") == 0 &&
          save_out.avatar.bonus_hp == 100 &&
          save_out.avatar.equipped_specials[0] == MoveId::SonicBoom,
          "Character creation defaults must uppercase name, apply build HP, and equip style starter move");

    save_out.avatar_created = 1;
    save_out.map_id = 2;
    save_out.story_chapter = 3;
    save_out.story_step = 1;
    save_out.unlocked_districts_mask = 0x07u;
    save_out.masters_defeated_mask = 0x001Fu;
    save_out.player_x = 312;
    save_out.player_y = 240;
    sf2::world::avatar_unlock_move(save_out.avatar, MoveId::LightningLegs);
    save_out.avatar.equipped_specials[3] = MoveId::LightningLegs;
    save_out.master_affinity[static_cast<uint8_t>(sf2::world::MasterId::ChunLi)] = 4;

    const char* tmp_path = "/tmp/sf2_wt_test.sav";
    CHECK(sf2::world::world_save_write(save_out, tmp_path), "WorldTourSave binary write must succeed");

    sf2::world::WorldTourSave save_in{};
    CHECK(sf2::world::world_save_read(save_in, tmp_path), "WorldTourSave binary read + checksum must pass");
    std::remove(tmp_path);

    CHECK(save_in.avatar_created == 1 &&
          save_in.map_id == 2 &&
          save_in.story_chapter == 3 &&
          save_in.story_step == 1 &&
          save_in.unlocked_districts_mask == 0x07u &&
          save_in.masters_defeated_mask == 0x001Fu &&
          save_in.player_x == 312 && save_in.player_y == 240 &&
          std::strcmp(save_in.avatar.name, "DRAGON") == 0 &&
          save_in.avatar.skin_tone == 2 && save_in.avatar.hair_color == 4 &&
          save_in.avatar.palette_id == 3 &&
          save_in.avatar.equipped_specials[3] == MoveId::LightningLegs &&
          save_in.master_affinity[static_cast<uint8_t>(sf2::world::MasterId::ChunLi)] == 4,
          "Deserialized WorldTourSave v2 must match saved fields bit-for-bit");
}

}  // namespace

int main() {
    test_block5_mechanics();
    test_custom_avatar_loadout_and_round_persistence();
    test_world_tour_masters_tilemap_and_save();
    test_memcpy_determinism();
    test_hadouken_input_buffer_and_hit();
    test_standing_and_crouching_block();
    test_auto_facing_crossup();
    test_shoryuken_tatsumaki_throw_and_camera();
    test_charge_mash_and_cpu_ai();
    test_rollback_netcode_and_dizzy();

    if (g_failures == 0) {
        std::printf("ALL CORE TESTS PASSED (sizeof(GameState) = %zu bytes)\n", sizeof(GameState));
        return 0;
    }
    std::printf("%d TEST(S) FAILED\n", g_failures);
    return 1;
}
