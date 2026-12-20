#include "test_harness.hpp"
#include "core/input.hpp"
#include "platform_android/touch_controls.hpp"

using namespace mythic;

void runInputParserTests() {
    // 1) Facing-aware numpad directions
    InputFrame rightIn{1, BTN_RIGHT};
    MB_CHECK_EQ(rightIn.toNumpadDir(+1), 6);
    MB_CHECK_EQ(rightIn.toNumpadDir(-1), 4);

    InputFrame downBackRight{2, BTN_DOWN | BTN_LEFT};
    MB_CHECK_EQ(downBackRight.toNumpadDir(+1), 1);
    MB_CHECK_EQ(downBackRight.toNumpadDir(-1), 3);

    // 2) Motion parser: 236 (QCF) facing right and facing left
    InputBuffer buf;
    buf.push(InputFrame{10, BTN_DOWN});
    buf.push(InputFrame{11, BTN_DOWN | BTN_RIGHT});
    buf.push(InputFrame{12, BTN_RIGHT});
    MB_CHECK(buf.detectMotion(MotionCommand::QCF_236, +1, 14));
    MB_CHECK(!buf.detectMotion(MotionCommand::QCF_236, -1, 14));
    MB_CHECK(buf.detectMotion(MotionCommand::QCB_214, -1, 14));

    // 3) Motion parser: 623 (DP) and 22 (DD)
    buf.clear();
    buf.push(InputFrame{20, BTN_RIGHT});
    buf.push(InputFrame{21, BTN_DOWN});
    buf.push(InputFrame{22, BTN_DOWN | BTN_RIGHT});
    MB_CHECK(buf.detectMotion(MotionCommand::DP_623, +1, 24));

    buf.clear();
    buf.push(InputFrame{30, BTN_DOWN});
    buf.push(InputFrame{31, BTN_NONE});
    buf.push(InputFrame{32, BTN_DOWN});
    MB_CHECK(buf.detectMotion(MotionCommand::DD_22, +1, 33));

    // 4) 8-frame input buffer for button press
    buf.clear();
    buf.push(InputFrame{40, BTN_NONE});
    buf.push(InputFrame{41, BTN_LIGHT});
    buf.push(InputFrame{42, BTN_LIGHT});
    MB_CHECK(buf.wasPressed(BTN_LIGHT, 41, 8));
    MB_CHECK(buf.wasPressed(BTN_LIGHT, 48, 8));
    MB_CHECK(!buf.wasPressed(BTN_LIGHT, 50, 8));

    // 5) Touch controls & gamepad axis mapping
    TouchControlMapper mapper;
    // Left stick right + Light button touch
    mapper.setTouch(0, mapper.stickCenterX() + 0.08f, mapper.stickCenterY(), true);
    const auto& lightLayout = mapper.buttonLayouts()[0];
    mapper.setTouch(1, lightLayout.cx, lightLayout.cy, true);
    const auto& blockLayout = mapper.buttonLayouts()[5];
    mapper.setTouch(2, blockLayout.cx, blockLayout.cy, true);
    const u16 sampled = mapper.sampleButtons();
    MB_CHECK((sampled & BTN_RIGHT) != 0);
    MB_CHECK((sampled & BTN_LIGHT) != 0);
    MB_CHECK((sampled & BTN_BLOCK) != 0);

    mapper.clearAllTouches();
    mapper.setGamepadAxis(-0.8f, 0.9f);
    const u16 padSampled = mapper.sampleButtons();
    MB_CHECK((padSampled & BTN_LEFT) != 0);
    MB_CHECK((padSampled & BTN_DOWN) != 0);

    // 5) Double-tap forward/back detection for dash/backdash (facing-aware).
    buf.clear();
    buf.push(InputFrame{60, BTN_RIGHT});
    buf.push(InputFrame{61, BTN_NONE});
    buf.push(InputFrame{62, BTN_RIGHT});
    MB_CHECK(buf.detectDoubleTapForward(+1, 62));
    MB_CHECK(!buf.detectDoubleTapBack(+1, 62));

    buf.clear();
    buf.push(InputFrame{70, BTN_LEFT});
    buf.push(InputFrame{71, BTN_NONE});
    buf.push(InputFrame{72, BTN_LEFT});
    MB_CHECK(buf.detectDoubleTapBack(+1, 72));
    MB_CHECK(!buf.detectDoubleTapForward(+1, 72));
}
