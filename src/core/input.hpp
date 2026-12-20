#pragma once

#include "core/types.hpp"
#include <array>

namespace mythic {

enum ButtonBits : u16 {
    BTN_NONE    = 0,
    BTN_UP      = 1 << 0,
    BTN_DOWN    = 1 << 1,
    BTN_LEFT    = 1 << 2,
    BTN_RIGHT   = 1 << 3,
    BTN_LIGHT   = 1 << 4,
    BTN_MEDIUM  = 1 << 5,
    BTN_HEAVY   = 1 << 6,
    BTN_SPECIAL = 1 << 7,
    BTN_THROW   = 1 << 8,
    BTN_BLOCK   = 1 << 9,
};

enum class MotionCommand : u8 {
    None = 0,
    QCF_236,  // Quarter-circle forward
    QCB_214,  // Quarter-circle back
    DP_623,   // Dragon punch forward
    RDP_421,  // Reverse dragon punch
    DD_22,    // Down-down
};

struct InputFrame {
    u32 frame = 0;
    u16 buttons = 0;

    [[nodiscard]] constexpr bool has(ButtonBits b) const {
        return (buttons & static_cast<u16>(b)) != 0;
    }

    /// Returns fighting-game numpad direction (1..9, 5 = neutral) adjusted for facing (+1 right, -1 left).
    [[nodiscard]] u8 toNumpadDir(i32 facing) const;
};

struct InputPair {
    InputFrame p1{};
    InputFrame p2{};
};

/// Frame-indexed input ring buffer with command parser and configurable input buffer window.
class InputBuffer {
public:
    static constexpr size_t kCapacity = 64;
    static constexpr u32 kDefaultBufferWindow = 8;

    void clear();
    void push(const InputFrame& input);

    [[nodiscard]] InputFrame atFrame(u32 frame) const;
    [[nodiscard]] InputFrame latest() const;
    [[nodiscard]] bool wasPressed(ButtonBits btn, u32 currentFrame, u32 window = kDefaultBufferWindow) const;
    [[nodiscard]] bool isHeld(ButtonBits btn, u32 currentFrame) const;

    /// Detects motion commands (236, 214, 623, 421, 22) within recent frames, facing-aware.
    [[nodiscard]] bool detectMotion(MotionCommand cmd, i32 facing, u32 currentFrame, u32 window = 14) const;

    /// Detects a double-tap of the facing-relative forward/back direction (66 / 44).
    [[nodiscard]] bool detectDoubleTapForward(i32 facing, u32 currentFrame, u32 window = 12) const;
    [[nodiscard]] bool detectDoubleTapBack(i32 facing, u32 currentFrame, u32 window = 12) const;

private:
    std::array<InputFrame, kCapacity> ring_{};
    u32 latestFrame_ = 0;
    bool hasData_ = false;
};

}  // namespace mythic
