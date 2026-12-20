#include "core/sim.hpp"
#include "game/roster.hpp"
#include <algorithm>

namespace mythic {

Recti PlayerState::hurtbox(const CharacterDef& def) const {
    const bool crouching = (state == FighterStateId::Crouch ||
                            state == FighterStateId::BlockCrouch ||
                            state == FighterStateId::HitstunCrouch);
    const i32 hh = crouching ? def.hurtHalfHCrouch : def.hurtHalfHStand;
    return Recti{posX, posY + hh, def.hurtHalfW, hh};
}

bool PlayerState::activeHitbox(const CharacterDef& def, Recti& outBox, MoveDef& outMove) const {
    if (!isAttackState(state)) return false;
    const MoveDef& m = def.moveForState(state);
    if (!m.isActiveAt(stateFrame)) return false;
    outMove = m;
    outBox = Recti{
        posX + facing * m.hitbox.offsetX,
        posY + m.hitbox.offsetY,
        m.hitbox.halfW,
        m.hitbox.halfH
    };
    return true;
}

u64 MatchState::computeChecksum() const {
    Hash64 h;
    h.feed(frame);
    h.feed(roundNumber);
    h.feed(roundTimerFrames);
    h.feed(hitstopFrames);
    h.feed(phaseTimerFrames);
    h.feed(clashCooldownFrames);
    h.feed(static_cast<u8>(phase));
    h.feed(static_cast<u8>(stage));
    h.feed(roundWins[0]);
    h.feed(roundWins[1]);
    h.feed(winnerIndex);
    h.feed(lastClashFrame);
    h.feed(rng.state);

    for (const auto& projectile : projectiles) {
        h.feed(static_cast<u8>(projectile.active));
        h.feed(projectile.ownerIndex);
        h.feed(static_cast<u8>(projectile.sourceMove));
        h.feed(projectile.facing);
        h.feed(projectile.posX);
        h.feed(projectile.posY);
        h.feed(projectile.velX);
        h.feed(projectile.halfW);
        h.feed(projectile.halfH);
        h.feed(projectile.lifetimeFrames);
    }

    for (const auto& p : players) {
        h.feed(static_cast<u8>(p.charId));
        h.feed(p.posX);
        h.feed(p.posY);
        h.feed(p.velX);
        h.feed(p.velY);
        h.feed(p.facing);
        h.feed(static_cast<u8>(p.state));
        h.feed(p.stateFrame);
        h.feed(p.stunRemaining);
        h.feed(static_cast<u8>(p.moveHitConnected));
        h.feed(static_cast<u8>(p.attackHitConfirm));
        h.feed(p.hp);
        h.feed(p.meter);
        h.feed(p.comboCount);
        h.feed(p.comboDamage);
        h.feed(p.mechanicValue);
        h.feed(p.mechanicTimer);
        h.feed(p.mechanicMode);
        h.feed(p.specialZoneX);
        h.feed(static_cast<u8>(p.recentCounterRisk));
    }
    return h.value;
}

const CharacterDef& Simulation::characterDef(size_t playerIdx) const {
    return getCharacterDef(state_.players[playerIdx & 1U].charId);
}

void Simulation::initMatch(CharacterId p1Char, CharacterId p2Char, StageId stage, u32 seed) {
    state_ = MatchState{};
    state_.stage = stage;
    state_.roundNumber = 1;
    state_.roundWins = {0, 0};
    state_.winnerIndex = -1;
    state_.rng.seed(seed);

    state_.players[0].charId = p1Char;
    state_.players[1].charId = p2Char;
    state_.players[0].meter = 0;
    state_.players[1].meter = 0;

    inputBuffers_[0].clear();
    inputBuffers_[1].clear();
    resetRound();
}

void Simulation::resetRound() {
    const std::array<i32, 2> savedMeters = {state_.players[0].meter, state_.players[1].meter};
    const std::array<CharacterId, 2> chars = {state_.players[0].charId, state_.players[1].charId};
    state_.projectiles.fill(ProjectileState{});

    for (size_t i = 0; i < 2; ++i) {
        const CharacterDef& def = getCharacterDef(chars[i]);
        PlayerState p{};
        p.charId = chars[i];
        p.posX = (i == 0) ? -1800 : 1800;
        p.posY = kGroundY;
        p.facing = (i == 0) ? 1 : -1;
        p.state = FighterStateId::Intro;
        p.hp = def.maxHealth;
        p.meter = savedMeters[i];
        state_.players[i] = p;
    }

    state_.roundTimerFrames = kRoundFrames;
    state_.hitstopFrames = 0;
    state_.clashCooldownFrames = 0;
    state_.phase = RoundPhase::Intro;
    state_.phaseTimerFrames = 45;
}

void Simulation::restoreState(const MatchState& snapshot) {
    state_ = snapshot;
}

void Simulation::step(const InputPair& inputs) {
    // Always record frame-indexed inputs even during hitstop (FR-COM-018).
    InputFrame f1 = inputs.p1;
    InputFrame f2 = inputs.p2;
    f1.frame = state_.frame;
    f2.frame = state_.frame;
    inputBuffers_[0].push(f1);
    inputBuffers_[1].push(f2);

    ++state_.frame;

    if (state_.clashCooldownFrames > 0) {
        --state_.clashCooldownFrames;
    }

    if (state_.hitstopFrames > 0) {
        --state_.hitstopFrames;
        return;
    }

    // Handle match/round phase transitions
    if (state_.phase == RoundPhase::Intro) {
        if (state_.phaseTimerFrames > 0) {
            --state_.phaseTimerFrames;
        }
        if (state_.phaseTimerFrames <= 0) {
            state_.phase = RoundPhase::Fighting;
            state_.players[0].state = FighterStateId::Idle;
            state_.players[1].state = FighterStateId::Idle;
            state_.players[0].stateFrame = 0;
            state_.players[1].stateFrame = 0;
        }
        return;
    }

    if (state_.phase == RoundPhase::RoundEnd) {
        if (state_.phaseTimerFrames > 0) {
            --state_.phaseTimerFrames;
        }
        if (state_.phaseTimerFrames <= 0) {
            if (state_.roundWins[0] >= 2 || state_.roundWins[1] >= 2) {
                state_.phase = RoundPhase::MatchOver;
                // winnerIndex == -1 is reserved for none/draw (e.g. a 2-2 double KO).
                state_.winnerIndex = (state_.roundWins[0] > state_.roundWins[1])
                                         ? 0
                                         : (state_.roundWins[1] > state_.roundWins[0] ? 1 : -1);
            } else {
                ++state_.roundNumber;
                resetRound();
            }
        }
        return;
    }

    if (state_.phase == RoundPhase::MatchOver) {
        return;
    }

    // Active fighting phase
    if (state_.roundTimerFrames > 0) {
        --state_.roundTimerFrames;
    }

    updateFacing();

    for (size_t i = 0; i < 2; ++i) {
        handlePlayerInput(i, characterDef(i));
    }

    for (size_t i = 0; i < 2; ++i) {
        stepPlayerPhysicsAndState(i, characterDef(i));
    }

    resolvePushboxes();
    advanceProjectiles();
    resolveCombat();
    checkRoundEnd();
}

void Simulation::updateFacing() {
    auto& p0 = state_.players[0];
    auto& p1 = state_.players[1];
    if (p0.posX == p1.posX) return;

    if (isNeutralControllable(p0.state) && p0.posY == kGroundY) {
        p0.facing = (p1.posX > p0.posX) ? 1 : -1;
    }
    if (isNeutralControllable(p1.state) && p1.posY == kGroundY) {
        p1.facing = (p0.posX > p1.posX) ? 1 : -1;
    }
}

bool Simulation::tryStartAttack(size_t idx, const CharacterDef& def, bool allowCancel) {
    PlayerState& p = state_.players[idx];
    const InputBuffer& buf = inputBuffers_[idx];
    const u32 curFrame = (state_.frame > 0) ? (state_.frame - 1) : 0;

    MoveSlot chosenSlot = MoveSlot::Count;
    u16 requiredCancelMask = CANCEL_NONE;

    const bool qcf = buf.detectMotion(MotionCommand::QCF_236, p.facing, curFrame);
    const bool qcb = buf.detectMotion(MotionCommand::QCB_214, p.facing, curFrame);
    const bool dp  = buf.detectMotion(MotionCommand::DP_623,  p.facing, curFrame);
    const bool rdp = buf.detectMotion(MotionCommand::RDP_421, p.facing, curFrame);
    const bool dd  = buf.detectMotion(MotionCommand::DD_22,   p.facing, curFrame);

    const bool pLight   = buf.wasPressed(BTN_LIGHT, curFrame);
    const bool pMedium  = buf.wasPressed(BTN_MEDIUM, curFrame);
    const bool pHeavy   = buf.wasPressed(BTN_HEAVY, curFrame);
    const bool pSpecial = buf.wasPressed(BTN_SPECIAL, curFrame);
    const bool pThrow   = buf.wasPressed(BTN_THROW, curFrame);

    const bool heldDown = buf.isHeld(BTN_DOWN, curFrame);
    const u8 dir = buf.atFrame(curFrame).toNumpadDir(p.facing);
    const bool heldBack = (dir == 4 || dir == 1);

    // Priority order: Ultimate -> Super -> EX Special -> Specials -> Throw -> Normals
    if (p.meter >= kUltimateCost && ((qcb && pSpecial) || (pSpecial && pThrow))) {
        chosenSlot = MoveSlot::Ultimate;
        requiredCancelMask = CANCEL_ULTIMATE;
    } else if (p.meter >= kSuperCost && ((qcf && pHeavy) || (pSpecial && pHeavy))) {
        chosenSlot = MoveSlot::SuperArt;
        requiredCancelMask = CANCEL_SUPER;
    } else if (p.meter >= kExCost && pSpecial && pMedium) {
        chosenSlot = MoveSlot::ExSpecial;
        requiredCancelMask = CANCEL_SPECIAL;
    } else if (pSpecial) {
        // 623 / 421 / held-back select Special3; 214 / 22 / held-down select Special2.
        // Neutral special (including 236 without a matching button) selects Special1.
        if (dp || rdp || heldBack) {
            chosenSlot = MoveSlot::Special3;
        } else if (qcb || dd || heldDown) {
            chosenSlot = MoveSlot::Special2;
        } else {
            chosenSlot = MoveSlot::Special1;
        }
        requiredCancelMask = CANCEL_SPECIAL;
    } else if (!allowCancel && pThrow) {
        chosenSlot = MoveSlot::Throw;
    } else if (pHeavy) {
        chosenSlot = MoveSlot::Heavy;
        requiredCancelMask = CANCEL_HEAVY;
    } else if (pMedium) {
        chosenSlot = MoveSlot::Medium;
        requiredCancelMask = CANCEL_MEDIUM;
    } else if (!allowCancel && pLight) {
        chosenSlot = MoveSlot::Light;
    }

    if (chosenSlot == MoveSlot::Count) {
        return false;
    }

    const MoveDef& nextMove = def.moves[static_cast<size_t>(chosenSlot)];
    if (p.meter < nextMove.meterCost) {
        return false;
    }

    if (allowCancel) {
        const MoveDef& curMove = def.moveForState(p.state);
        if (!p.attackHitConfirm || !curMove.inCancelWindow(p.stateFrame)) {
            return false;
        }
        if ((curMove.cancelInto & requiredCancelMask) == 0) {
            return false;
        }
    }

    p.meter -= nextMove.meterCost;
    p.state = nextMove.stateId;
    p.stateFrame = 0;
    p.velX = p.facing * nextMove.velX;
    p.moveHitConnected = false;
    p.attackHitConfirm = false;

    // Character unique mechanic activation on specials
    if (p.charId == CharacterId::Shango &&
        (chosenSlot == MoveSlot::Special1 || chosenSlot == MoveSlot::Special2 ||
         chosenSlot == MoveSlot::Special3 || chosenSlot == MoveSlot::ExSpecial)) {
        p.mechanicValue = std::min(100, p.mechanicValue + 15);
        p.mechanicTimer = 180;
    } else if (p.charId == CharacterId::Ala &&
               (chosenSlot == MoveSlot::Special1 || chosenSlot == MoveSlot::Special3)) {
        p.specialZoneX = p.posX;
        p.mechanicTimer = 300;
    } else if (p.charId == CharacterId::Ogun &&
               (chosenSlot == MoveSlot::ExSpecial || chosenSlot == MoveSlot::Special3)) {
        p.mechanicMode = 1;  // Edge temper
        p.mechanicTimer = 600;
    } else if (p.charId == CharacterId::Oya && chosenSlot == MoveSlot::Special2) {
        p.mechanicMode = (p.mechanicMode == 0) ? 1 : 0;  // Toggle Calm <-> Tempest
    } else if (p.charId == CharacterId::Eshu && chosenSlot == MoveSlot::Special3) {
        p.mechanicMode = 1;
        p.mechanicTimer = 120;
    } else if (p.charId == CharacterId::BabaluAye && chosenSlot == MoveSlot::Special2) {
        p.mechanicMode = 1;
        p.mechanicTimer = 180;
    } else if (p.charId == CharacterId::Aja && chosenSlot == MoveSlot::Special2) {
        p.mechanicMode = 1;
        p.mechanicTimer = 240;
    } else if (p.charId == CharacterId::Olokun &&
               (chosenSlot == MoveSlot::Special1 || chosenSlot == MoveSlot::Special2 ||
                chosenSlot == MoveSlot::Special3 || chosenSlot == MoveSlot::ExSpecial)) {
        p.mechanicValue = std::min(100, p.mechanicValue + 20);
    }

    return true;
}

void Simulation::handlePlayerInput(size_t idx, const CharacterDef& def) {
    PlayerState& p = state_.players[idx];
    const InputBuffer& buf = inputBuffers_[idx];
    const u32 curFrame = (state_.frame > 0) ? (state_.frame - 1) : 0;

    // Throw-tech window if currently being thrown or starting a throw? Handled in resolveCombat.

    if (isHitstunState(p.state) && p.meter >= kBreakerCost) {
        const InputFrame current = buf.atFrame(curFrame);
        if (current.has(BTN_BLOCK) && current.has(BTN_SPECIAL)) {
            p.meter -= kBreakerCost;
            p.state = FighterStateId::Breaker;
            p.stateFrame = 0;
            p.stunRemaining = 0;
            p.velX = -p.facing * 95;
            p.velY = 0;
            return;
        }
    }

    if (isAttackState(p.state)) {
        tryStartAttack(idx, def, /*allowCancel=*/true);
        return;
    }

    if (!isNeutralControllable(p.state) || p.posY > kGroundY) {
        return;
    }

    if (tryStartAttack(idx, def, /*allowCancel=*/false)) {
        return;
    }

    // Mobility upgrade: 66/44 double-taps now enter the existing dash states that
    // were previously defined and tuned but unreachable (FR-COM-003).
    const bool dashForward = buf.detectDoubleTapForward(p.facing, curFrame);
    const bool dashBack = buf.detectDoubleTapBack(p.facing, curFrame);
    if (dashForward || dashBack) {
        p.state = dashForward ? FighterStateId::Dash : FighterStateId::Backdash;
        p.stateFrame = 0;
        p.velX = dashForward ? (p.facing * def.dashSpeed)
                             : (-p.facing * def.backdashSpeed);
        return;
    }

    const u8 dir = buf.atFrame(curFrame).toNumpadDir(p.facing);
    const i32 movementBoost = (p.charId == CharacterId::Oya && p.mechanicMode == 1) ? 115 :
                              (p.charId == CharacterId::Aja && p.mechanicMode == 1) ? 110 : 100;

    // Jump initiation
    if (dir == 7 || dir == 8 || dir == 9) {
        p.state = FighterStateId::JumpPre;
        p.stateFrame = 0;
        if (dir == 9) p.velX = p.facing * def.jumpVelX;
        else if (dir == 7) p.velX = -p.facing * def.jumpVelX;
        else p.velX = 0;
        return;
    }

    // Crouch
    if (dir == 1 || dir == 2 || dir == 3) {
        p.state = FighterStateId::Crouch;
        p.velX = 0;
        return;
    }

    // Walk forward / back
    if (dir == 6) {
        p.state = FighterStateId::WalkFwd;
        p.velX = p.facing * (def.walkFwdSpeed * movementBoost / 100);
        return;
    }
    if (dir == 4) {
        p.state = FighterStateId::WalkBack;
        p.velX = -p.facing * (def.walkBackSpeed * movementBoost / 100);
        return;
    }

    p.state = FighterStateId::Idle;
    p.velX = 0;
}

void Simulation::stepPlayerPhysicsAndState(size_t idx, const CharacterDef& def) {
    PlayerState& p = state_.players[idx];
    ++p.stateFrame;

    // Unique mechanic passive timers
    if (p.charId == CharacterId::Shango) {
        if (p.mechanicTimer > 0) {
            --p.mechanicTimer;
        } else if (p.mechanicValue > 0 && (state_.frame % 3U) == 0U) {
            --p.mechanicValue;
        }
    } else if (p.mechanicTimer > 0) {
        --p.mechanicTimer;
        if (p.mechanicTimer == 0 && p.charId == CharacterId::Ogun) {
            p.mechanicMode = 0;
        }
    }

    // State progression
    if (p.state == FighterStateId::JumpPre) {
        if (p.stateFrame >= 3) {
            p.state = FighterStateId::JumpAir;
            p.stateFrame = 0;
            p.velY = def.jumpVelY;
        }
    } else if (p.state == FighterStateId::JumpAir) {
        p.velY -= def.gravity;
    } else if (p.state == FighterStateId::Land || p.state == FighterStateId::Wakeup) {
        p.velX = 0;
        if (p.stateFrame >= 4) {
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
        }
    } else if (p.state == FighterStateId::Dash || p.state == FighterStateId::Backdash) {
        if (p.stateFrame >= def.dashFrames) {
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
            p.velX = 0;
        }
    } else if (p.state == FighterStateId::Breaker) {
        p.velX = (p.velX * 7) / 10;
        if (p.stateFrame >= 8) {
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
            p.velX = 0;
        }
    } else if (isAttackState(p.state)) {
        const MoveDef& m = def.moveForState(p.state);
        if (p.stateFrame > m.startupF + m.activeF) {
            p.velX = 0;
        }
        if (p.stateFrame >= m.totalFrames()) {
            if (!p.attackHitConfirm) {
                p.meter = std::min(kMaxMeter, p.meter + m.meterGainWhiff);
            }
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
            p.velX = 0;
            p.moveHitConnected = false;
            p.attackHitConfirm = false;
        }
    } else if (isBlockState(p.state) || isHitstunState(p.state)) {
        // Friction during stun. Combo tracking is cleared below when stun ends.
        p.velX = (p.velX * 7) / 10;
        if (p.state == FighterStateId::HitstunAir) {
            p.velY -= def.gravity;
        }
        if (p.stunRemaining > 0) {
            --p.stunRemaining;
        }
        if (p.stunRemaining <= 0 && p.posY <= kGroundY) {
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
            p.velX = 0;
            // Reset combo tracking once the opponent recovers.
            state_.players[idx ^ 1U].comboCount = 0;
            state_.players[idx ^ 1U].comboDamage = 0;
        }
    } else if (p.state == FighterStateId::Knockdown) {
        p.velX = 0;
        if (p.stateFrame >= 24) {
            p.state = FighterStateId::Wakeup;
            p.stateFrame = 0;
            state_.players[idx ^ 1U].comboCount = 0;
            state_.players[idx ^ 1U].comboDamage = 0;
        }
    } else if (p.state == FighterStateId::ThrowTech) {
        p.velX = (p.velX * 7) / 10;
        if (p.stateFrame >= 14) {
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
            p.velX = 0;
        }
    }

    // Integrate velocity
    p.posX += p.velX;
    p.posY += p.velY;

    // Ground clamp
    if (p.posY <= kGroundY) {
        if (p.state == FighterStateId::JumpAir) {
            p.posY = kGroundY;
            p.velY = 0;
            p.velX = 0;
            p.state = FighterStateId::Land;
            p.stateFrame = 0;
        } else if (p.state == FighterStateId::HitstunAir && p.velY < 0) {
            p.posY = kGroundY;
            p.velY = 0;
            p.state = FighterStateId::Knockdown;
            p.stateFrame = 0;
            p.stunRemaining = 0;
        } else {
            p.posY = kGroundY;
            p.velY = 0;
        }
    }

    // Stage wall bounds
    const i32 minX = -kStageHalfWidth + def.hurtHalfW;
    const i32 maxX = kStageHalfWidth - def.hurtHalfW;
    p.posX = std::clamp(p.posX, minX, maxX);
}

void Simulation::resolvePushboxes() {
    auto& p0 = state_.players[0];
    auto& p1 = state_.players[1];
    const CharacterDef& d0 = characterDef(0);
    const CharacterDef& d1 = characterDef(1);

    // Only separate horizontally if vertically overlapping
    if (std::abs(p0.posY - p1.posY) > 1200) return;

    const i32 minDist = d0.hurtHalfW + d1.hurtHalfW;
    const i32 dx = p1.posX - p0.posX;
    const i32 absDx = std::abs(dx);
    if (absDx < minDist) {
        const i32 overlap = (minDist - absDx + 1) / 2;
        const i32 dir = (dx >= 0) ? 1 : -1;
        p0.posX -= dir * overlap;
        p1.posX += dir * overlap;

        p0.posX = std::clamp(p0.posX, -kStageHalfWidth + d0.hurtHalfW, kStageHalfWidth - d0.hurtHalfW);
        p1.posX = std::clamp(p1.posX, -kStageHalfWidth + d1.hurtHalfW, kStageHalfWidth - d1.hurtHalfW);
    }
}

void Simulation::advanceProjectiles() {
    for (auto& projectile : state_.projectiles) {
        if (!projectile.active) continue;

        projectile.posX += projectile.velX;
        --projectile.lifetimeFrames;
        if (projectile.lifetimeFrames <= 0 ||
            projectile.posX < -kStageHalfWidth || projectile.posX > kStageHalfWidth) {
            projectile.active = false;
        }
    }
}

bool Simulation::isAttackBlocked(size_t defenderIdx, const MoveDef& move) const {
    const PlayerState& defender = state_.players[defenderIdx];
    if (move.height == HitHeight::Throw || move.height == HitHeight::Unblockable ||
        defender.posY != kGroundY ||
        !(isNeutralControllable(defender.state) || isBlockState(defender.state))) {
        return false;
    }

    const u32 curFrame = (state_.frame > 0) ? (state_.frame - 1) : 0;
    const u8 direction = inputBuffers_[defenderIdx].atFrame(curFrame).toNumpadDir(defender.facing);
    const bool holdingStandBack = direction == 4 ||
        inputBuffers_[defenderIdx].isHeld(BTN_BLOCK, curFrame);
    const bool holdingCrouchBack = direction == 1;
    if (move.height == HitHeight::Mid) return holdingStandBack || holdingCrouchBack;
    if (move.height == HitHeight::Low) return holdingCrouchBack;
    if (move.height == HitHeight::Overhead) return holdingStandBack;
    return false;
}

void Simulation::applyDamageAndHit(size_t attackerIdx, size_t defenderIdx, const MoveDef& move,
                                   bool blocked, bool counterHit, i32 attackFacing) {
    PlayerState& atk = state_.players[attackerIdx];
    PlayerState& def = state_.players[defenderIdx];
    const CharacterDef& defChar = characterDef(defenderIdx);
    const i32 pushFacing = (attackFacing == 0) ? atk.facing : attackFacing;

    atk.moveHitConnected = true;
    atk.attackHitConfirm = true;

    if (blocked) {
        i32 chip = move.chipDamage;
        if (atk.charId == CharacterId::Shango && atk.mechanicValue >= 60) {
            chip = (chip * 150) / 100;
        }
        // Chip damage never KOs unless <= 0? Keep min 1 HP on chip for fairness.
        if (def.hp > 1) {
            def.hp = std::max(1, def.hp - chip);
        }
        def.state = (def.state == FighterStateId::Crouch || def.state == FighterStateId::BlockCrouch)
                        ? FighterStateId::BlockCrouch
                        : FighterStateId::BlockStand;
        def.stateFrame = 0;
        def.stunRemaining = move.blockstunF;
        def.velX = pushFacing * (move.pushback / 5);
        atk.meter = std::min(kMaxMeter, atk.meter + std::max(4, move.meterGainHit / 2));
        def.meter = std::min(kMaxMeter, def.meter + 5);
        state_.hitstopFrames = std::max(state_.hitstopFrames, std::max(4, move.hitstopF - 2));

        // Amadioha Verdict Gauge builds on block
        if (def.charId == CharacterId::Amadioha) {
            def.mechanicValue = std::min(100, def.mechanicValue + 15);
        }
        return;
    }

    // Clean hit! A fresh combo must start from zero damage; otherwise stale
    // comboDamage from a previous combo would leak into scaling/display data.
    const bool alreadyHitstun = isHitstunState(def.state);
    if (alreadyHitstun) {
        ++atk.comboCount;
    } else {
        atk.comboCount = 1;
        atk.comboDamage = 0;
    }

    // Combo damage scaling: 100%, 90%, 80%, ... min 30%
    const i32 scalePct = std::max(30, 100 - (atk.comboCount - 1) * 10);
    i32 dmg = (move.damage * scalePct) / 100;

    // Character unique offensive modifiers
    if (atk.charId == CharacterId::Ikenga) {
        dmg = (dmg * (100 + atk.mechanicValue * 4)) / 100;
        atk.mechanicValue = std::min(5, atk.mechanicValue + 1);
    } else if (atk.charId == CharacterId::Shango) {
        atk.mechanicValue = std::min(100, atk.mechanicValue + 15);
        atk.mechanicTimer = 180;
        if (atk.mechanicValue >= 60) {
            dmg = (dmg * 115) / 100;
        }
    } else if (atk.charId == CharacterId::Ogun && atk.mechanicMode == 1 && atk.mechanicTimer > 0) {
        dmg = (dmg * 115) / 100;
    } else if (atk.charId == CharacterId::Eshu && atk.mechanicMode == 1 && atk.mechanicTimer > 0) {
        dmg = (dmg * 112) / 100;
        atk.mechanicMode = 0;
        atk.mechanicTimer = 0;
    } else if (atk.charId == CharacterId::Olokun && atk.mechanicValue >= 60) {
        dmg = (dmg * 115) / 100;
        atk.mechanicValue -= 60;
    }

    i32 extraHitstun = counterHit ? 3 : 0;
    if (atk.charId == CharacterId::Amadioha && (counterHit || move.stateId == FighterStateId::Special3) &&
        atk.mechanicValue >= 50) {
        dmg = (dmg * 125) / 100;
        extraHitstun += 4;
        atk.mechanicValue -= 50;
    }

    // Defender modifiers
    if (def.charId == CharacterId::Shango && def.mechanicValue >= 60) {
        dmg = (dmg * 110) / 100;
    } else if (def.charId == CharacterId::Ala && def.mechanicTimer > 0 &&
               std::abs(def.posX - def.specialZoneX) <= 1200) {
        dmg = (dmg * 90) / 100;
    } else if (def.charId == CharacterId::Oya && def.mechanicMode == 0) {
        dmg = (dmg * 90) / 100;
    } else if (def.charId == CharacterId::Oya && def.mechanicMode == 1) {
        dmg = (dmg * 110) / 100;
    } else if (def.charId == CharacterId::BabaluAye && def.mechanicMode == 1 &&
               def.mechanicTimer > 0) {
        dmg = (dmg * 80) / 100;
    }

    if (def.charId == CharacterId::Ikenga && def.mechanicValue > 0) {
        --def.mechanicValue;
    }

    // Clamp HP to >= 0 (FR-COM-019)
    def.hp = std::max(0, def.hp - dmg);
    atk.comboDamage += dmg;

    atk.meter = std::min(kMaxMeter, atk.meter + move.meterGainHit);
    def.meter = std::min(kMaxMeter, def.meter + 8);
    state_.hitstopFrames = std::max(state_.hitstopFrames, move.hitstopF);

    if (atk.charId == CharacterId::Aja && atk.mechanicMode == 1 && atk.mechanicTimer > 0) {
        atk.hp = std::min(getCharacterDef(atk.charId).maxHealth, atk.hp + 200);
        atk.mechanicMode = 0;
        atk.mechanicTimer = 0;
    }

    if (def.hp <= 0) {
        def.state = FighterStateId::KO;
        def.stateFrame = 0;
        def.velX = pushFacing * 90;
        def.velY = 130;
        return;
    }

    // Check armor: armored startup absorbs hitstun if not throw/unblockable
    if (isAttackState(def.state) && defChar.moveForState(def.state).hasArmor &&
        move.height != HitHeight::Throw && move.height != HitHeight::Unblockable) {
        return;
    }

    const bool airborne = (def.posY > kGroundY) || (move.launchY > 0);
    if (airborne) {
        def.state = FighterStateId::HitstunAir;
        const i32 jugglePenalty = std::min(80, (atk.comboCount - 1) * 15);
        def.velY = std::max(90, (move.launchY > 0 ? move.launchY : 150) - jugglePenalty);
        def.velX = pushFacing * (move.pushback / 6);
    } else if (def.state == FighterStateId::Crouch) {
        def.state = FighterStateId::HitstunCrouch;
        def.velX = pushFacing * (move.pushback / 5);
    } else {
        def.state = FighterStateId::HitstunStand;
        def.velX = pushFacing * (move.pushback / 5);
    }
    def.stateFrame = 0;
    def.stunRemaining = move.hitstunF + extraHitstun;
}

void Simulation::resolveCombat() {
    for (size_t ownerIdx = 0; ownerIdx < state_.players.size(); ++ownerIdx) {
        PlayerState& owner = state_.players[ownerIdx];
        if (!isAttackState(owner.state) || owner.moveHitConnected) continue;

        const MoveDef& move = characterDef(ownerIdx).moveForState(owner.state);
        if (!move.spawnsProjectile || !move.isActiveAt(owner.stateFrame)) continue;

        auto slot = std::find_if(state_.projectiles.begin(), state_.projectiles.end(),
                                 [](const ProjectileState& projectile) { return !projectile.active; });
        if (slot == state_.projectiles.end()) continue;

        *slot = ProjectileState{
            true,
            static_cast<u8>(ownerIdx),
            move.stateId,
            owner.facing,
            owner.posX + owner.facing * move.hitbox.offsetX,
            owner.posY + move.hitbox.offsetY,
            owner.facing * move.projSpeedX,
            move.projHalfW,
            move.projHalfH,
            move.projLifetimeF
        };
        owner.moveHitConnected = true;
    }

    Recti box0{}, box1{};
    MoveDef move0{}, move1{};
    const bool active0 = state_.players[0].activeHitbox(characterDef(0), box0, move0) && !state_.players[0].moveHitConnected;
    const bool active1 = state_.players[1].activeHitbox(characterDef(1), box1, move1) && !state_.players[1].moveHitConnected;

    // 1) Covenant Clash: two clash-eligible heavy attacks colliding
    if (active0 && active1 && move0.clashEligible && move1.clashEligible &&
        state_.clashCooldownFrames == 0 && box0.overlaps(box1)) {
        state_.lastClashFrame = state_.frame;
        state_.clashCooldownFrames = 30;
        state_.hitstopFrames = 14;
        for (size_t i = 0; i < 2; ++i) {
            auto& p = state_.players[i];
            p.meter = std::min(kMaxMeter, p.meter + 25);
            p.state = FighterStateId::Idle;
            p.stateFrame = 0;
            p.velX = -p.facing * 90;
            p.moveHitConnected = false;
            p.attackHitConfirm = false;
        }
        return;
    }

    // 2) Throw tech check
    if (active0 && active1 && move0.height == HitHeight::Throw && move1.height == HitHeight::Throw &&
        box0.overlaps(box1)) {
        for (size_t i = 0; i < 2; ++i) {
            auto& p = state_.players[i];
            p.state = FighterStateId::ThrowTech;
            p.stateFrame = 0;
            p.velX = -p.facing * 95;
            p.moveHitConnected = false;
        }
        state_.hitstopFrames = 8;
        return;
    }

    // 3) Evaluate hits symmetrically from snapshot of current state
    struct PendingHit {
        bool valid = false;
        bool blocked = false;
        bool counter = false;
        MoveDef move{};
    };
    std::array<PendingHit, 2> hits{};

    for (size_t atkIdx = 0; atkIdx < 2; ++atkIdx) {
        const bool isActive = (atkIdx == 0) ? active0 : active1;
        if (!isActive) continue;

        const Recti& atkBox = (atkIdx == 0) ? box0 : box1;
        const MoveDef& atkMove = (atkIdx == 0) ? move0 : move1;
        const size_t defIdx = atkIdx ^ 1U;
        const PlayerState& def = state_.players[defIdx];

        if (def.state == FighterStateId::KO || def.state == FighterStateId::Knockdown ||
            def.state == FighterStateId::Breaker) {
            continue;
        }

        const Recti hurt = def.hurtbox(characterDef(defIdx));
        if (!atkBox.overlaps(hurt)) continue;

        // Throw cannot grab airborne opponents
        if (atkMove.height == HitHeight::Throw && def.posY > kGroundY) {
            continue;
        }

        // Check throw tech via recent throw input
        if (atkMove.height == HitHeight::Throw) {
            const u32 curFrame = (state_.frame > 0) ? (state_.frame - 1) : 0;
            if (inputBuffers_[defIdx].wasPressed(BTN_THROW, curFrame, 10) &&
                !isHitstunState(def.state)) {
                for (size_t i = 0; i < 2; ++i) {
                    state_.players[i].state = FighterStateId::ThrowTech;
                    state_.players[i].stateFrame = 0;
                    state_.players[i].velX = -state_.players[i].facing * 95;
                }
                state_.hitstopFrames = 8;
                return;
            }
        }

        const bool blocked = isAttackBlocked(defIdx, atkMove);

        const bool counter = isAttackState(def.state);
        hits[atkIdx] = PendingHit{true, blocked, counter, atkMove};
    }

    for (size_t atkIdx = 0; atkIdx < 2; ++atkIdx) {
        if (hits[atkIdx].valid) {
            applyDamageAndHit(atkIdx, atkIdx ^ 1U, hits[atkIdx].move, hits[atkIdx].blocked, hits[atkIdx].counter);
        }
    }

    for (auto& projectile : state_.projectiles) {
        if (!projectile.active) continue;
        const size_t ownerIdx = projectile.ownerIndex;
        const size_t defenderIdx = ownerIdx ^ 1U;
        const PlayerState& defender = state_.players[defenderIdx];
        if (defender.state == FighterStateId::KO || defender.state == FighterStateId::Knockdown ||
            defender.state == FighterStateId::Breaker) {
            continue;
        }

        const Recti projectileBox{
            projectile.posX, projectile.posY, projectile.halfW, projectile.halfH
        };
        if (!projectileBox.overlaps(defender.hurtbox(characterDef(defenderIdx)))) continue;

        const MoveDef& projectileMove =
            getCharacterDef(state_.players[ownerIdx].charId).moveForState(projectile.sourceMove);
        const bool blocked = isAttackBlocked(defenderIdx, projectileMove);
        const bool counter = isAttackState(defender.state);
        applyDamageAndHit(ownerIdx, defenderIdx, projectileMove, blocked, counter, projectile.facing);
        projectile.active = false;
    }
}

void Simulation::checkRoundEnd() {
    const bool p0KO = (state_.players[0].hp <= 0);
    const bool p1KO = (state_.players[1].hp <= 0);
    const bool timeout = (state_.roundTimerFrames <= 0);

    if (!p0KO && !p1KO && !timeout) {
        return;
    }

    state_.phase = RoundPhase::RoundEnd;
    state_.phaseTimerFrames = 60;

    if (p0KO && p1KO) {
        // Double KO: level the score by awarding the trailing player, or award
        // both players when tied. A 2-2 result is a draw, not an arbitrary P2 win.
        if (state_.roundWins[0] < state_.roundWins[1]) {
            ++state_.roundWins[0];
        } else if (state_.roundWins[1] < state_.roundWins[0]) {
            ++state_.roundWins[1];
        } else {
            ++state_.roundWins[0];
            ++state_.roundWins[1];
        }
    } else if (p1KO) {
        ++state_.roundWins[0];
        state_.players[0].state = FighterStateId::Win;
    } else if (p0KO) {
        ++state_.roundWins[1];
        state_.players[1].state = FighterStateId::Win;
    } else {
        // Timeout: higher HP wins
        if (state_.players[0].hp > state_.players[1].hp) {
            ++state_.roundWins[0];
            state_.players[0].state = FighterStateId::Win;
        } else if (state_.players[1].hp > state_.players[0].hp) {
            ++state_.roundWins[1];
            state_.players[1].state = FighterStateId::Win;
        }
    }
}

i32 FixedStepLoop::accumulateAndStep(i64 deltaNs, Simulation& sim, const InputPair& inputs, i32 maxStepsPerFrame) {
    if (deltaNs > 0) {
        // Clamp extreme pauses (e.g., app backgrounding) to avoid spiral of death
        const i64 clamped = std::min(deltaNs, kTickDurationNs * maxStepsPerFrame);
        accumulatorNs_ += clamped;
    }
    i32 steps = 0;
    while (accumulatorNs_ >= kTickDurationNs && steps < maxStepsPerFrame) {
        sim.step(inputs);
        accumulatorNs_ -= kTickDurationNs;
        ++steps;
    }
    return steps;
}

void RollbackManager::reset(const MatchState& initial) {
    snapshots_.fill(initial);
    inputs_.fill(InputPair{});
    remoteConfirmed_.fill(false);
    remoteMispredicted_.fill(false);
    latestSimFrame_ = initial.frame;
    lastConfirmedRemoteFrame_ = initial.frame;
    totalRollbacks_ = 0;
}

InputFrame RollbackManager::predictRemoteInput(u32 frame, u32 remotePlayerIdx) const {
    if (frame == 0) return InputFrame{0, 0};
    const u32 refFrame = std::min(frame - 1, lastConfirmedRemoteFrame_);
    const InputPair& prev = inputs_[refFrame % kSnapshotCapacity];
    InputFrame predicted = (remotePlayerIdx == 0) ? prev.p1 : prev.p2;
    predicted.frame = frame;
    return predicted;
}

void RollbackManager::recordLocalAndAdvance(Simulation& sim, const InputFrame& localInput, u32 localPlayerIdx) {
    const u32 f = sim.state().frame;
    const size_t slot = f % kSnapshotCapacity;

    snapshots_[slot] = sim.state();

    InputPair pair = inputs_[slot];
    const u32 remoteIdx = localPlayerIdx ^ 1U;
    const bool alreadyConfirmed = remoteConfirmed_[slot] &&
        (((remoteIdx == 0) ? pair.p1.frame : pair.p2.frame) == f);

    InputFrame remoteIn = alreadyConfirmed
                              ? ((remoteIdx == 0) ? pair.p1 : pair.p2)
                              : predictRemoteInput(f, remoteIdx);

    if (localPlayerIdx == 0) {
        pair.p1 = localInput;
        pair.p1.frame = f;
        pair.p2 = remoteIn;
    } else {
        pair.p2 = localInput;
        pair.p2.frame = f;
        pair.p1 = remoteIn;
    }

    inputs_[slot] = pair;
    if (!alreadyConfirmed) {
        remoteConfirmed_[slot] = false;
    }
    remoteMispredicted_[slot] = false;
    sim.step(pair);
    latestSimFrame_ = sim.state().frame;
}

void RollbackManager::onRemoteInput(u32 remotePlayerIdx, const InputFrame& remoteInput) {
    const u32 f = remoteInput.frame;
    if (latestSimFrame_ > f && (latestSimFrame_ - f) >= kSnapshotCapacity) {
        return;  // Too old for ring buffer
    }

    const size_t slot = f % kSnapshotCapacity;
    const InputFrame oldRemote = (remotePlayerIdx == 0) ? inputs_[slot].p1 : inputs_[slot].p2;
    const bool wasAlreadySimulated = (f < latestSimFrame_) && (snapshots_[slot].frame == f);

    if (remotePlayerIdx == 0) {
        inputs_[slot].p1 = remoteInput;
    } else {
        inputs_[slot].p2 = remoteInput;
    }
    remoteConfirmed_[slot] = true;
    if (wasAlreadySimulated && oldRemote.buttons != remoteInput.buttons) {
        remoteMispredicted_[slot] = true;
    }
    if (f > lastConfirmedRemoteFrame_) {
        lastConfirmedRemoteFrame_ = f;
    }
}

u32 RollbackManager::syncAndResimulate(Simulation& sim, u32 localPlayerIdx) {
    if (latestSimFrame_ == 0) return 0;

    const u32 oldestWindow = (latestSimFrame_ > kMaxRollbackFrames) ? (latestSimFrame_ - kMaxRollbackFrames) : 0;
    u32 rewindTo = latestSimFrame_;
    bool needResim = false;

    for (u32 f = oldestWindow; f < latestSimFrame_; ++f) {
        const size_t slot = f % kSnapshotCapacity;
        if (remoteMispredicted_[slot] && snapshots_[slot].frame == f) {
            rewindTo = f;
            needResim = true;
            break;
        }
    }

    if (!needResim) return 0;

    const u32 targetEndFrame = latestSimFrame_;
    sim.restoreState(snapshots_[rewindTo % kSnapshotCapacity]);

    const u32 remoteIdx = localPlayerIdx ^ 1U;
    for (u32 f = rewindTo; f < targetEndFrame; ++f) {
        const size_t slot = f % kSnapshotCapacity;
        snapshots_[slot] = sim.state();
        InputPair pair = inputs_[slot];
        const bool confirmedForFrame = remoteConfirmed_[slot] &&
            (((remoteIdx == 0) ? pair.p1.frame : pair.p2.frame) == f);
        if (!confirmedForFrame) {
            InputFrame pred = predictRemoteInput(f, remoteIdx);
            if (remoteIdx == 0) pair.p1 = pred;
            else pair.p2 = pred;
            inputs_[slot] = pair;
        }
        remoteMispredicted_[slot] = false;
        sim.step(pair);
    }

    ++totalRollbacks_;
    return targetEndFrame - rewindTo;
}

}  // namespace mythic
