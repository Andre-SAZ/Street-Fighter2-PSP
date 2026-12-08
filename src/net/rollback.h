#pragma once

#include "core/game_state.h"
#include "core/input.h"

#include <cstdint>

namespace sf2::net {

inline constexpr uint32_t kMaxRollbackFrames = 8;

// Fixed-size, heap-free GGPO-style rollback manager (~3 KB RAM total).
// Ready to plug into PSP sceNetAdhoc or UDP sockets by exchanging 2-byte InputFrames.
struct RollbackSession {
    sf2::core::GameState current = {};
    sf2::core::GameState snapshots[kMaxRollbackFrames] = {};

    sf2::core::InputFrame local_inputs[kMaxRollbackFrames] = {};
    sf2::core::InputFrame remote_inputs[kMaxRollbackFrames] = {};
    bool remote_confirmed[kMaxRollbackFrames] = {};
    uint32_t frame_tags[kMaxRollbackFrames] = {};

    sf2::core::InputFrame last_confirmed_remote = {};
    uint32_t rollback_count = 0;
};

void rollback_init(RollbackSession& session, const sf2::core::GameState& initial_state);

// Advances simulation 1 frame locally using predicted remote input (zero stalls).
void rollback_advance_local(
    RollbackSession& session,
    sf2::core::InputFrame local_input,
    uint8_t local_player_idx
);

// Applies a late-arriving remote InputFrame; if prediction mismatched, restores snapshot
// via memcpy and deterministically resimulates forward to current.frame.
bool rollback_receive_remote(
    RollbackSession& session,
    uint32_t target_frame,
    sf2::core::InputFrame remote_input,
    uint8_t local_player_idx
);

}  // namespace sf2::net
