#include "net/rollback.h"

#include "core/simulation.h"

#include <cstring>

namespace sf2::net {

void rollback_init(RollbackSession& session, const sf2::core::GameState& initial_state) {
    session = RollbackSession{};
    std::memcpy(&session.current, &initial_state, sizeof(sf2::core::GameState));
}

void rollback_advance_local(
    RollbackSession& session,
    sf2::core::InputFrame local_input,
    uint8_t local_player_idx
) {
    const uint32_t f = session.current.frame;
    const uint32_t slot = f % kMaxRollbackFrames;

    // Save pre-step snapshot via memcpy
    std::memcpy(&session.snapshots[slot], &session.current, sizeof(sf2::core::GameState));
    session.frame_tags[slot] = f;
    session.local_inputs[slot] = local_input;

    if (!session.remote_confirmed[slot] || session.frame_tags[slot] != f) {
        session.remote_inputs[slot] = session.last_confirmed_remote;
        session.remote_confirmed[slot] = false;
    }

    const sf2::core::InputFrame p1 = (local_player_idx == 0) ? local_input : session.remote_inputs[slot];
    const sf2::core::InputFrame p2 = (local_player_idx == 0) ? session.remote_inputs[slot] : local_input;
    sf2::core::sim_step(session.current, p1, p2);
}

bool rollback_receive_remote(
    RollbackSession& session,
    uint32_t target_frame,
    sf2::core::InputFrame remote_input,
    uint8_t local_player_idx
) {
    session.last_confirmed_remote = remote_input;

    const uint32_t head_frame = session.current.frame;
    if (target_frame >= head_frame || (head_frame - target_frame) > kMaxRollbackFrames) {
        return false;
    }

    const uint32_t slot = target_frame % kMaxRollbackFrames;
    if (session.frame_tags[slot] != target_frame) {
        return false;
    }

    const bool mismatch = (session.remote_inputs[slot].buttons != remote_input.buttons);
    session.remote_inputs[slot] = remote_input;
    session.remote_confirmed[slot] = true;

    if (!mismatch) {
        return false;
    }

    // Misprediction detected: restore state via memcpy and resimulate deterministically!
    ++session.rollback_count;
    std::memcpy(&session.current, &session.snapshots[slot], sizeof(sf2::core::GameState));

    for (uint32_t f = target_frame; f < head_frame; ++f) {
        const uint32_t s = f % kMaxRollbackFrames;
        std::memcpy(&session.snapshots[s], &session.current, sizeof(sf2::core::GameState));
        if (!session.remote_confirmed[s]) {
            session.remote_inputs[s] = remote_input;
        }
        const sf2::core::InputFrame p1 = (local_player_idx == 0) ? session.local_inputs[s] : session.remote_inputs[s];
        const sf2::core::InputFrame p2 = (local_player_idx == 0) ? session.remote_inputs[s] : session.local_inputs[s];
        sf2::core::sim_step(session.current, p1, p2);
    }

    return true;
}

}  // namespace sf2::net
