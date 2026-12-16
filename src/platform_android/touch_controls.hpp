#pragma once

#include "core/input.hpp"
#include "core/types.hpp"
#include <array>

namespace mythic {

struct TouchPoint {
    i32 pointerId = -1;
    float x = 0.0f;  // Normalized screen coords [0..1]
    float y = 0.0f;  // Normalized screen coords [0..1], top-down
    bool active = false;
};

struct TouchButtonLayout {
    float cx = 0.0f;
    float cy = 0.0f;
    float radius = 0.06f;
    ButtonBits bit = BTN_NONE;
    const char* label = "";
};

/// Platform-neutral touch + gamepad input mapper for Android landscape play.
class TouchControlMapper {
public:
    static constexpr size_t kMaxPointers = 8;
    static constexpr size_t kNumActionButtons = 6;

    TouchControlMapper();

    void setTouch(i32 pointerId, float normX, float normY, bool down);
    void clearAllTouches();

    void setGamepadButtons(u16 bits) { gamepadBits_ = bits; }
    void setGamepadAxis(float axisX, float axisY);

    [[nodiscard]] u16 sampleButtons() const;
    [[nodiscard]] const std::array<TouchButtonLayout, kNumActionButtons>& buttonLayouts() const {
        return buttons_;
    }
    [[nodiscard]] float stickCenterX() const { return stickCenterX_; }
    [[nodiscard]] float stickCenterY() const { return stickCenterY_; }
    [[nodiscard]] float stickRadius() const { return stickRadius_; }

private:
    std::array<TouchPoint, kMaxPointers> touches_{};
    std::array<TouchButtonLayout, kNumActionButtons> buttons_{};
    float stickCenterX_ = 0.14f;
    float stickCenterY_ = 0.74f;
    float stickRadius_  = 0.11f;
    u16 gamepadBits_ = 0;
    u16 gamepadAxisBits_ = 0;
};

}  // namespace mythic
