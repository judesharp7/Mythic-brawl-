#pragma once

#include "core/sim.hpp"
#include "game/roster.hpp"
#include <array>

namespace mythic {

struct FighterRenderInfo {
    CharacterId charId = CharacterId::Amadioha;
    float x = 0.0f;  // Meters
    float y = 0.0f;
    float facing = 1.0f;
    float hpRatio = 1.0f;
    float meterRatio = 0.0f;  // 0..3.0 (3 bars)
    float mechanicRatio = 0.0f;
    FighterStateId state = FighterStateId::Idle;
    i32 comboCount = 0;
    bool hasActiveHitbox = false;
    Recti hurtbox{};
    Recti hitbox{};
    std::array<float, 3> primaryColor{0.8f, 0.2f, 0.2f};
    std::array<float, 3> accentColor{1.0f, 1.0f, 1.0f};
};

struct ProjectileRenderInfo {
    bool active = false;
    Recti bounds{};
    std::array<float, 3> color{1.0f, 1.0f, 1.0f};
};

struct RenderSnapshot {
    u32 frame = 0;
    i32 timerSeconds = 99;
    bool clashFlash = false;
    bool hitstopActive = false;
    RoundPhase phase = RoundPhase::Intro;
    std::array<u8, 2> roundWins{0, 0};
    std::array<FighterRenderInfo, 2> fighters{};
    std::array<ProjectileRenderInfo, kMaxProjectiles> projectiles{};
    StageDef stage{};
};

[[nodiscard]] RenderSnapshot extractRenderSnapshot(const Simulation& sim);

}  // namespace mythic
