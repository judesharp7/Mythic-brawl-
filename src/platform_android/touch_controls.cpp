#include "platform_android/touch_controls.hpp"
#include <cmath>

namespace mythic {

TouchControlMapper::TouchControlMapper() {
    buttons_[0] = TouchButtonLayout{0.73f, 0.78f, 0.055f, BTN_LIGHT,   "L"};
    buttons_[1] = TouchButtonLayout{0.83f, 0.71f, 0.055f, BTN_MEDIUM,  "M"};
    buttons_[2] = TouchButtonLayout{0.92f, 0.62f, 0.055f, BTN_HEAVY,   "H"};
    buttons_[3] = TouchButtonLayout{0.82f, 0.85f, 0.055f, BTN_SPECIAL, "S"};
    buttons_[4] = TouchButtonLayout{0.92f, 0.79f, 0.050f, BTN_THROW,   "T"};
    buttons_[5] = TouchButtonLayout{0.72f, 0.92f, 0.050f, BTN_BLOCK,   "B"};
}

void TouchControlMapper::setTouch(i32 pointerId, float normX, float normY, bool down) {
    if (!down) {
        for (auto& t : touches_) {
            if (t.active && t.pointerId == pointerId) {
                t.active = false;
                t.pointerId = -1;
            }
        }
        return;
    }

    for (auto& t : touches_) {
        if (t.active && t.pointerId == pointerId) {
            t.x = normX;
            t.y = normY;
            return;
        }
    }

    for (auto& t : touches_) {
        if (!t.active) {
            t.active = true;
            t.pointerId = pointerId;
            t.x = normX;
            t.y = normY;
            return;
        }
    }
}

void TouchControlMapper::clearAllTouches() {
    for (auto& t : touches_) {
        t.active = false;
        t.pointerId = -1;
    }
}

void TouchControlMapper::setGamepadAxis(float axisX, float axisY) {
    u16 bits = 0;
    constexpr float kDeadzone = 0.35f;
    if (axisX < -kDeadzone) bits |= BTN_LEFT;
    if (axisX > kDeadzone)  bits |= BTN_RIGHT;
    if (axisY < -kDeadzone) bits |= BTN_UP;
    if (axisY > kDeadzone)  bits |= BTN_DOWN;
    gamepadAxisBits_ = bits;
}

u16 TouchControlMapper::sampleButtons() const {
    u16 bits = static_cast<u16>(gamepadBits_ | gamepadAxisBits_);

    for (const auto& t : touches_) {
        if (!t.active) continue;

        // Left half: virtual stick
        if (t.x < 0.45f) {
            const float dx = t.x - stickCenterX_;
            const float dy = t.y - stickCenterY_;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > stickRadius_ * 0.22f && dist < stickRadius_ * 2.2f) {
                if (dx < -stickRadius_ * 0.24f) bits |= BTN_LEFT;
                if (dx >  stickRadius_ * 0.24f) bits |= BTN_RIGHT;
                if (dy < -stickRadius_ * 0.24f) bits |= BTN_UP;
                if (dy >  stickRadius_ * 0.24f) bits |= BTN_DOWN;
            }
            continue;
        }

        // Right half: action buttons
        for (const auto& b : buttons_) {
            const float dx = t.x - b.cx;
            const float dy = t.y - b.cy;
            // Slightly generous hit radius for touch comfort
            const float r = b.radius * 1.35f;
            if (dx * dx + dy * dy <= r * r) {
                bits |= static_cast<u16>(b.bit);
            }
        }
    }

    return bits;
}

}  // namespace mythic
