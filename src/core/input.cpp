#include "core/input.hpp"

namespace mythic {

u8 InputFrame::toNumpadDir(i32 facing) const {
    const bool up = has(BTN_UP);
    const bool down = has(BTN_DOWN);
    const bool rawLeft = has(BTN_LEFT);
    const bool rawRight = has(BTN_RIGHT);

    i32 horiz = 0;
    if (rawRight && !rawLeft) horiz = 1;
    else if (rawLeft && !rawRight) horiz = -1;

    // Auto-correct horizontal direction relative to character facing
    const i32 relHoriz = (facing >= 0) ? horiz : -horiz;

    i32 vert = 0;
    if (up && !down) vert = 1;
    else if (down && !up) vert = -1;

    // Numpad layout:
    // 7 8 9
    // 4 5 6
    // 1 2 3
    if (vert == -1) {
        if (relHoriz < 0) return 1;
        if (relHoriz > 0) return 3;
        return 2;
    }
    if (vert == 1) {
        if (relHoriz < 0) return 7;
        if (relHoriz > 0) return 9;
        return 8;
    }
    if (relHoriz < 0) return 4;
    if (relHoriz > 0) return 6;
    return 5;
}

void InputBuffer::clear() {
    ring_.fill(InputFrame{});
    latestFrame_ = 0;
    hasData_ = false;
}

void InputBuffer::push(const InputFrame& input) {
    ring_[input.frame % kCapacity] = input;
    if (!hasData_ || input.frame >= latestFrame_) {
        latestFrame_ = input.frame;
        hasData_ = true;
    }
}

InputFrame InputBuffer::atFrame(u32 frame) const {
    if (!hasData_) return InputFrame{frame, 0};
    const InputFrame& stored = ring_[frame % kCapacity];
    if (stored.frame == frame) return stored;
    return InputFrame{frame, 0};
}

InputFrame InputBuffer::latest() const {
    if (!hasData_) return InputFrame{};
    return atFrame(latestFrame_);
}

bool InputBuffer::wasPressed(ButtonBits btn, u32 currentFrame, u32 window) const {
    if (!hasData_) return false;
    const u32 start = (currentFrame >= window) ? (currentFrame - window + 1) : 0;
    for (u32 f = currentFrame; f >= start; --f) {
        const bool cur = atFrame(f).has(btn);
        const bool prev = (f > 0) ? atFrame(f - 1).has(btn) : false;
        if (cur && !prev) return true;
        if (f == 0) break;
    }
    return false;
}

bool InputBuffer::isHeld(ButtonBits btn, u32 currentFrame) const {
    return atFrame(currentFrame).has(btn);
}

namespace {

bool matchDoubleTap(const InputBuffer& buffer, u8 targetDir, i32 facing,
                    u32 currentFrame, u32 window) {
    const u32 w = (window > InputBuffer::kCapacity) ? InputBuffer::kCapacity : window;
    const u32 start = (currentFrame >= w) ? (currentFrame - w + 1) : 0;

    bool sawFirstTap = false;
    u32 firstFrame = 0;
    u8 previousDir = 5;

    for (u32 f = start; f <= currentFrame; ++f) {
        const u8 dir = buffer.atFrame(f).toNumpadDir(facing);
        if (dir == targetDir && previousDir != targetDir) {
            if (!sawFirstTap) {
                sawFirstTap = true;
                firstFrame = f;
            } else {
                return (f - firstFrame) <= w;
            }
        }
        previousDir = dir;
    }
    return false;
}

bool matchSubsequence(const u8* dirs, size_t len, const u8* seq, size_t seqLen) {
    size_t s = 0;
    for (size_t i = 0; i < len && s < seqLen; ++i) {
        if (dirs[i] == seq[s]) {
            ++s;
        }
    }
    return s == seqLen;
}

}  // namespace

bool InputBuffer::detectMotion(MotionCommand cmd, i32 facing, u32 currentFrame, u32 window) const {
    if (!hasData_ || cmd == MotionCommand::None) return false;
    constexpr u32 kMaxWindow = 24;
    const u32 w = (window > kMaxWindow) ? kMaxWindow : window;
    const u32 start = (currentFrame >= w) ? (currentFrame - w + 1) : 0;

    std::array<u8, kMaxWindow> dirs{};
    size_t count = 0;
    for (u32 f = start; f <= currentFrame && count < kMaxWindow; ++f) {
        dirs[count++] = atFrame(f).toNumpadDir(facing);
    }

    switch (cmd) {
        case MotionCommand::QCF_236: {
            const u8 seq[3] = {2, 3, 6};
            return matchSubsequence(dirs.data(), count, seq, 3);
        }
        case MotionCommand::QCB_214: {
            const u8 seq[3] = {2, 1, 4};
            return matchSubsequence(dirs.data(), count, seq, 3);
        }
        case MotionCommand::DP_623: {
            const u8 seq[3] = {6, 2, 3};
            return matchSubsequence(dirs.data(), count, seq, 3);
        }
        case MotionCommand::RDP_421: {
            const u8 seq[3] = {4, 2, 1};
            return matchSubsequence(dirs.data(), count, seq, 3);
        }
        case MotionCommand::DD_22: {
            // Requires 2 -> 5/other -> 2
            const u8 seq[3] = {2, 5, 2};
            return matchSubsequence(dirs.data(), count, seq, 3);
        }
        case MotionCommand::None:
        default:
            return false;
    }
}

bool InputBuffer::detectDoubleTapForward(i32 facing, u32 currentFrame, u32 window) const {
    return matchDoubleTap(*this, 6, facing, currentFrame, window);
}

bool InputBuffer::detectDoubleTapBack(i32 facing, u32 currentFrame, u32 window) const {
    return matchDoubleTap(*this, 4, facing, currentFrame, window);
}

}  // namespace mythic
