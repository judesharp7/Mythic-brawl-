#pragma once

#include "core/sim.hpp"

namespace mythic {

[[nodiscard]] inline InputFrame computeSparringAiInput(const MatchState& state) {
    InputFrame out{state.frame, 0};
    const auto& player = state.players[0];
    const auto& opponent = state.players[1];
    const i32 distance = player.posX - opponent.posX;
    const i32 absoluteDistance = (distance >= 0) ? distance : -distance;

    if (absoluteDistance > 1100) {
        out.buttons |= (distance < 0) ? BTN_LEFT : BTN_RIGHT;
    } else if ((state.frame % 90U) == 10U) {
        out.buttons |= BTN_LIGHT;
    } else if ((state.frame % 150U) == 40U) {
        out.buttons |= BTN_MEDIUM;
    } else if ((state.frame % 180U) >= 120U && (state.frame % 180U) <= 145U) {
        out.buttons |= (opponent.facing > 0) ? BTN_LEFT : BTN_RIGHT;
    }
    return out;
}

}  // namespace mythic
