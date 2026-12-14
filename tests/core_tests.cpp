#include "ai/cpu_ai.h"
#include "core/fighter_def.h"
#include "core/fixed.h"
#include "core/game_state.h"
#include "core/input.h"
#include "core/move_table.h"
#include "core/simulation.h"
#include "net/rollback.h"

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
    // 1. Per-character throw range: Zangief grabs at 60px, Ryu whiffs.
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
    for (int i = 0; i < 10; ++i) {
        const InputFrame in = (i == 0) ? InputFrame{static_cast<uint16_t>(kDirRight | kBtnHP)} : InputFrame{};
        sim_step(z, in, InputFrame{});
        sim_step(r, in, InputFrame{});
    }
    CHECK(z.fighters[1].action == FighterAction::Knockdown,
          "Zangief throw (64px) must grab at 60px separation");
    CHECK(r.fighters[1].action != FighterAction::Knockdown || r.fighters[1].health == kMaxHealth ||
          r.fighters[1].health > z.fighters[1].health,
          "Ryu throw (50px) must not out-range Zangief");

    // 2. Time Over judgement: higher HP wins, equal HP = draw.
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

}  // namespace

int main() {
    test_block5_mechanics();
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
