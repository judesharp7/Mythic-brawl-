#pragma once

#include "core/frame_data.hpp"
#include "core/input.hpp"
#include "core/types.hpp"
#include <array>

namespace mythic {

struct PlayerState {
    CharacterId charId = CharacterId::Amadioha;
    i32 posX = 0;
    i32 posY = 0;
    i32 velX = 0;
    i32 velY = 0;
    i32 facing = 1;  // +1 facing right, -1 facing left

    FighterStateId state = FighterStateId::Idle;
    i32 stateFrame = 0;
    i32 stunRemaining = 0;
    bool moveHitConnected = false;  // Ensures single-hit per swing unless multi-hit
    bool attackHitConfirm = false;  // True if current move hit or was blocked

    i32 hp = kMaxHealth;
    i32 meter = 0;        // 0..300
    i32 comboCount = 0;
    i32 comboDamage = 0;

    // Character-specific mechanic state (all deterministic integers)
    i32 mechanicValue = 0;     // Amadioha: Verdict 0..100; Shango: Heat 0..100; Ikenga: Momentum 0..5
    i32 mechanicTimer = 0;     // Ala: Sacred Ground frames; Ogun: Temper frames; Shango: decay timer
    i32 mechanicMode = 0;      // Ogun: 0=None,1=Edge,2=Guard,3=Weight; Oya: 0=Calm,1=Tempest
    i32 specialZoneX = 0;      // Ala: Sacred Ground center X
    bool recentCounterRisk = false;  // Amadioha oath tracking

    [[nodiscard]] Recti hurtbox(const CharacterDef& def) const;
    [[nodiscard]] bool activeHitbox(const CharacterDef& def, Recti& outBox, MoveDef& outMove) const;
};

enum class RoundPhase : u8 {
    Intro = 0,
    Fighting,
    RoundEnd,
    MatchOver
};

struct ProjectileState {
    bool active = false;
    u8 ownerIndex = 0;
    FighterStateId sourceMove = FighterStateId::Special1;
    i32 facing = 1;
    i32 posX = 0;
    i32 posY = 0;
    i32 velX = 0;
    i32 halfW = 180;
    i32 halfH = 140;
    i32 lifetimeFrames = 0;
};

struct MatchState {
    u32 frame = 0;
    u32 roundNumber = 1;
    i32 roundTimerFrames = kRoundFrames;
    i32 hitstopFrames = 0;
    i32 phaseTimerFrames = 45;  // Intro/RoundEnd countdown
    i32 clashCooldownFrames = 0;
    RoundPhase phase = RoundPhase::Intro;
    StageId stage = StageId::SacredOathGround;

    std::array<PlayerState, 2> players{};
    std::array<ProjectileState, kMaxProjectiles> projectiles{};
    std::array<u8, 2> roundWins{0, 0};
    i32 winnerIndex = -1;  // -1 none/draw, 0 P1, 1 P2
    u32 lastClashFrame = 0;
    DeterministicRng rng{};

    [[nodiscard]] u64 computeChecksum() const;
};

/// Pure deterministic 60 Hz fighting-game simulation.
class Simulation {
public:
    void initMatch(CharacterId p1Char, CharacterId p2Char, StageId stage, u32 seed);
    void resetRound();

    /// Advance exactly 1 simulation frame (1/60s).
    void step(const InputPair& inputs);

    [[nodiscard]] const MatchState& state() const { return state_; }
    [[nodiscard]] MatchState& mutableState() { return state_; }

    /// Restore full state (for rollback).
    void restoreState(const MatchState& snapshot);

    [[nodiscard]] const CharacterDef& characterDef(size_t playerIdx) const;

private:
    MatchState state_{};
    std::array<InputBuffer, 2> inputBuffers_{};

    void updateFacing();
    void handlePlayerInput(size_t idx, const CharacterDef& def);
    bool tryStartAttack(size_t idx, const CharacterDef& def, bool allowCancel);
    void stepPlayerPhysicsAndState(size_t idx, const CharacterDef& def);
    void resolvePushboxes();
    void advanceProjectiles();
    void resolveCombat();
    void applyDamageAndHit(size_t attackerIdx, size_t defenderIdx, const MoveDef& move,
                           bool blocked, bool counterHit, i32 attackFacing = 0);
    [[nodiscard]] bool isAttackBlocked(size_t defenderIdx, const MoveDef& move) const;
    void checkRoundEnd();
};

/// Fixed 60 Hz timestep accumulator for uncoupled render/sim loop.
class FixedStepLoop {
public:
    /// Feed frame delta in nanoseconds, invokes Simulation::step() as needed (capped to avoid spiral of death).
    i32 accumulateAndStep(i64 deltaNs, Simulation& sim, const InputPair& inputs, i32 maxStepsPerFrame = 4);

private:
    i64 accumulatorNs_ = 0;
};

/// Rollback state snapshot ring buffer + prediction/resimulation manager (>= 120 frames).
class RollbackManager {
public:
    static constexpr size_t kSnapshotCapacity = 128;
    static constexpr u32 kMaxRollbackFrames = 10;

    void reset(const MatchState& initial);
    void recordLocalAndAdvance(Simulation& sim, const InputFrame& localInput, u32 localPlayerIdx);
    void onRemoteInput(u32 remotePlayerIdx, const InputFrame& remoteInput);

    /// Rewinds and resimulates if a remote input differs from prediction. Returns frames rolled back.
    u32 syncAndResimulate(Simulation& sim, u32 localPlayerIdx);

    [[nodiscard]] u32 currentFrame() const { return latestSimFrame_; }
    [[nodiscard]] u32 confirmedRemoteFrame() const { return lastConfirmedRemoteFrame_; }
    [[nodiscard]] u32 totalRollbacks() const { return totalRollbacks_; }

private:
    std::array<MatchState, kSnapshotCapacity> snapshots_{};
    std::array<InputPair, kSnapshotCapacity> inputs_{};
    std::array<bool, kSnapshotCapacity> remoteConfirmed_{};
    std::array<bool, kSnapshotCapacity> remoteMispredicted_{};
    u32 latestSimFrame_ = 0;
    u32 lastConfirmedRemoteFrame_ = 0;
    u32 totalRollbacks_ = 0;

    [[nodiscard]] InputFrame predictRemoteInput(u32 frame, u32 remotePlayerIdx) const;
};

}  // namespace mythic
