#pragma once

#include "core/input.hpp"
#include "core/types.hpp"
#include <array>

namespace mythic {

enum class FighterStateId : u8 {
    Idle = 0,
    WalkFwd,
    WalkBack,
    Crouch,
    JumpPre,
    JumpAir,
    Land,
    Dash,
    Backdash,
    LightAtk,
    MedAtk,
    HeavyAtk,
    Special1,
    Special2,
    Special3,
    ExSpecial,
    SuperArt,
    Ultimate,
    BlockStand,
    BlockCrouch,
    HitstunStand,
    HitstunCrouch,
    HitstunAir,
    Knockdown,
    Wakeup,
    Throw,
    ThrowTech,
    KO,
    Win,
    Intro,
    Breaker,
    Count
};

enum class HitHeight : u8 {
    Mid = 0,
    Low,
    Overhead,
    Throw,
    Unblockable
};

enum CancelFlags : u16 {
    CANCEL_NONE    = 0,
    CANCEL_MEDIUM  = 1 << 0,
    CANCEL_HEAVY   = 1 << 1,
    CANCEL_SPECIAL = 1 << 2,
    CANCEL_SUPER   = 1 << 3,
    CANCEL_ULTIMATE = 1 << 4,
};

struct HitboxDef {
    i32 frameStart = 0;  // 1-based relative to move stateFrame
    i32 frameEnd = 0;
    i32 offsetX = 0;     // Forward from player center (multiplied by facing)
    i32 offsetY = 0;     // Above player Y
    i32 halfW = 0;
    i32 halfH = 0;
};

struct MoveDef {
    const char* name = "";
    FighterStateId stateId = FighterStateId::LightAtk;
    i32 startupF = 4;
    i32 activeF = 3;
    i32 recoveryF = 8;
    i32 damage = 400;
    i32 chipDamage = 40;
    i32 hitstunF = 14;
    i32 blockstunF = 10;
    i32 hitstopF = 6;
    i32 pushback = 300;
    i32 launchY = 0;      // >0 launches opponent into HitstunAir
    i32 velX = 0;         // Forward velocity during active/startup
    i32 meterGainHit = 12;
    i32 meterGainWhiff = 2;
    i32 meterCost = 0;
    HitHeight height = HitHeight::Mid;
    u16 cancelInto = CANCEL_NONE;
    bool clashEligible = false;
    bool hasArmor = false;
    bool spawnsProjectile = false;
    i32 projSpeedX = 0;
    i32 projHalfW = 180;
    i32 projHalfH = 140;
    i32 projLifetimeF = 75;
    HitboxDef hitbox{};

    [[nodiscard]] constexpr i32 totalFrames() const {
        return startupF + activeF + recoveryF;
    }

    [[nodiscard]] constexpr bool isActiveAt(i32 frame) const {
        return frame >= hitbox.frameStart && frame <= hitbox.frameEnd;
    }

    [[nodiscard]] constexpr bool inCancelWindow(i32 frame) const {
        return frame >= startupF && frame <= (startupF + activeF + 4);
    }
};

enum class MoveSlot : u8 {
    Light = 0,
    Medium,
    Heavy,
    Special1,
    Special2,
    Special3,
    ExSpecial,
    SuperArt,
    Ultimate,
    Throw,
    Count
};

struct CharacterDef {
    CharacterId id = CharacterId::Amadioha;
    const char* name = "";
    const char* title = "";
    const char* tradition = "";
    const char* archetype = "";
    const char* uniqueMechanicName = "";
    i32 maxHealth = kMaxHealth;
    i32 walkFwdSpeed = 75;     // milli-units per frame (4.5 m/s)
    i32 walkBackSpeed = 58;    // milli-units per frame
    i32 dashSpeed = 160;
    i32 dashFrames = 16;
    i32 backdashSpeed = 135;
    i32 jumpVelY = 230;
    i32 jumpVelX = 85;
    i32 gravity = 12;
    i32 hurtHalfW = 360;
    i32 hurtHalfHStand = 900;
    i32 hurtHalfHCrouch = 580;
    std::array<u8, 3> primaryColor{220, 45, 45};
    std::array<u8, 3> accentColor{245, 245, 255};
    std::array<MoveDef, static_cast<size_t>(MoveSlot::Count)> moves{};

    [[nodiscard]] const MoveDef& moveForState(FighterStateId st) const;
};

[[nodiscard]] constexpr bool isAttackState(FighterStateId s) {
    return s == FighterStateId::LightAtk || s == FighterStateId::MedAtk ||
           s == FighterStateId::HeavyAtk || s == FighterStateId::Special1 ||
           s == FighterStateId::Special2 || s == FighterStateId::Special3 ||
           s == FighterStateId::ExSpecial || s == FighterStateId::SuperArt ||
           s == FighterStateId::Ultimate || s == FighterStateId::Throw;
}

[[nodiscard]] constexpr bool isHitstunState(FighterStateId s) {
    return s == FighterStateId::HitstunStand || s == FighterStateId::HitstunCrouch ||
           s == FighterStateId::HitstunAir;
}

[[nodiscard]] constexpr bool isBlockState(FighterStateId s) {
    return s == FighterStateId::BlockStand || s == FighterStateId::BlockCrouch;
}

[[nodiscard]] constexpr bool isNeutralControllable(FighterStateId s) {
    return s == FighterStateId::Idle || s == FighterStateId::WalkFwd ||
           s == FighterStateId::WalkBack || s == FighterStateId::Crouch;
}

}  // namespace mythic
