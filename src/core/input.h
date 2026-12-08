#pragma once

#include <cstdint>
#include <type_traits>

namespace sf2::core {

enum InputBit : uint16_t {
    kDirUp    = 1u << 0,
    kDirDown  = 1u << 1,
    kDirLeft  = 1u << 2,
    kDirRight = 1u << 3,

    kBtnLP    = 1u << 4,
    kBtnMP    = 1u << 5,
    kBtnHP    = 1u << 6,
    kBtnLK    = 1u << 7,
    kBtnMK    = 1u << 8,
    kBtnHK    = 1u << 9,
};

inline constexpr uint16_t kAnyPunchMask = kBtnLP | kBtnMP | kBtnHP;
inline constexpr uint16_t kAnyKickMask  = kBtnLK | kBtnMK | kBtnHK;

struct InputFrame {
    uint16_t buttons = 0;

    constexpr bool has(uint16_t mask) const {
        return (buttons & mask) != 0;
    }
};

// Converts directional bits + facing (+1 right, -1 left) to standard fighting-game
// numpad notation (1..9, where 5 = neutral, 6 = forward, 4 = back, 2 = down, 3 = down-forward).
constexpr uint8_t to_numpad_dir(InputFrame frame, int8_t facing) {
    const bool left  = frame.has(kDirLeft);
    const bool right = frame.has(kDirRight);
    const bool up    = frame.has(kDirUp);
    const bool down  = frame.has(kDirDown);

    int h = 0;
    if (right && !left) {
        h = (facing >= 0) ? 1 : -1;
    } else if (left && !right) {
        h = (facing >= 0) ? -1 : 1;
    }

    int v = 0;
    if (up && !down) {
        v = 1;
    } else if (down && !up) {
        v = -1;
    }

    // Numpad layout:
    // 7 8 9
    // 4 5 6
    // 1 2 3
    return static_cast<uint8_t>(5 + h + v * 3);
}

inline constexpr uint8_t kInputBufferSize = 10;

// Fixed-size POD ring buffer (no pointers, memcpy-safe for rollback).
struct InputBuffer {
    InputFrame frames[kInputBufferSize] = {};
    uint8_t head = 0;   // Index of the most recently pushed frame
    uint8_t count = 0;  // Number of valid frames stored (up to kInputBufferSize)

    void clear() {
        for (uint8_t i = 0; i < kInputBufferSize; ++i) {
            frames[i] = InputFrame{};
        }
        head = 0;
        count = 0;
    }

    void push(InputFrame frame) {
        if (count == 0) {
            head = 0;
            count = 1;
        } else {
            head = static_cast<uint8_t>((head + 1) % kInputBufferSize);
            if (count < kInputBufferSize) {
                ++count;
            }
        }
        frames[head] = frame;
    }

    // age = 0 is the newest frame, age = 1 is previous frame, etc.
    InputFrame get(uint8_t age) const {
        if (age >= count) {
            return InputFrame{};
        }
        const uint8_t idx = static_cast<uint8_t>((head + kInputBufferSize - age) % kInputBufferSize);
        return frames[idx];
    }

    bool button_just_pressed(uint16_t mask) const {
        if (count == 0) {
            return false;
        }
        const bool now = get(0).has(mask);
        const bool prev = (count > 1) ? get(1).has(mask) : false;
        return now && !prev;
    }

    // Generous Quarter-Circle Forward (↓ ↘ →) detector tailored for PSP D-Pad ergonomics.
    // Matches chronological sequence 2 -> (3 optional if fast transition) -> 6 within the 10-frame buffer,
    // with the final forward input occurring within the last 3 frames.
    bool check_qcf(int8_t facing) const {
        if (count < 2) {
            return false;
        }

        // Scan oldest -> newest
        int stage = 0;  // 0: looking for down (2 or 1), 1: saw down (accepts 3), 2: saw forward (6 or 9)
        uint8_t forward_age = kInputBufferSize;

        for (int age = static_cast<int>(count) - 1; age >= 0; --age) {
            const uint8_t dir = to_numpad_dir(get(static_cast<uint8_t>(age)), facing);
            if (stage == 0) {
                if (dir == 2 || dir == 1) {
                    stage = 1;
                }
            } else if (stage == 1) {
                if (dir == 3) {
                    stage = 2;
                } else if (dir == 6 || dir == 9) {
                    // Lenient PSP D-Pad shortcut: 2 -> 6 directly
                    stage = 3;
                    forward_age = static_cast<uint8_t>(age);
                }
            } else if (stage == 2) {
                if (dir == 6 || dir == 9) {
                    stage = 3;
                    forward_age = static_cast<uint8_t>(age);
                }
            } else if (stage == 3) {
                if (dir == 6 || dir == 9) {
                    forward_age = static_cast<uint8_t>(age);
                }
            }
        }

        return (stage == 3) && (forward_age <= 3);
    }

    // Generous Quarter-Circle Back (↓ ↙ ←) detector for Tatsumaki on PSP D-Pad.
    bool check_qcb(int8_t facing) const {
        if (count < 2) {
            return false;
        }
        int stage = 0;
        uint8_t back_age = kInputBufferSize;
        for (int age = static_cast<int>(count) - 1; age >= 0; --age) {
            const uint8_t dir = to_numpad_dir(get(static_cast<uint8_t>(age)), facing);
            if (stage == 0) {
                if (dir == 2 || dir == 3) {
                    stage = 1;
                }
            } else if (stage == 1) {
                if (dir == 1) {
                    stage = 2;
                } else if (dir == 4 || dir == 7) {
                    stage = 3;
                    back_age = static_cast<uint8_t>(age);
                }
            } else if (stage == 2) {
                if (dir == 4 || dir == 7) {
                    stage = 3;
                    back_age = static_cast<uint8_t>(age);
                }
            } else if (stage == 3) {
                if (dir == 4 || dir == 7) {
                    back_age = static_cast<uint8_t>(age);
                }
            }
        }
        return (stage == 3) && (back_age <= 3);
    }

    // Generous Dragon Punch (→ ↓ ↘) detector for Shoryuken on PSP D-Pad.
    // Matches 6 -> 2 -> 3 (or 6 -> 2 -> 6 shortcut) within the 10-frame buffer.
    bool check_dp(int8_t facing) const {
        if (count < 3) {
            return false;
        }
        int stage = 0;
        uint8_t end_age = kInputBufferSize;
        for (int age = static_cast<int>(count) - 1; age >= 0; --age) {
            const uint8_t dir = to_numpad_dir(get(static_cast<uint8_t>(age)), facing);
            if (stage == 0) {
                if (dir == 6 || dir == 3) {
                    stage = 1;
                }
            } else if (stage == 1) {
                if (dir == 2 || dir == 1) {
                    stage = 2;
                }
            } else if (stage == 2) {
                if (dir == 3 || dir == 6) {
                    stage = 3;
                    end_age = static_cast<uint8_t>(age);
                }
            } else if (stage == 3) {
                if (dir == 3 || dir == 6) {
                    end_age = static_cast<uint8_t>(age);
                }
            }
        }
        return (stage == 3) && (end_age <= 3);
    }
};

static_assert(std::is_trivially_copyable_v<InputBuffer>, "InputBuffer must be trivially copyable");

}  // namespace sf2::core
