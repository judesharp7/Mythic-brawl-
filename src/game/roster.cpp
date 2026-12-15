#include "game/roster.hpp"

namespace mythic {

const MoveDef& CharacterDef::moveForState(FighterStateId st) const {
    switch (st) {
        case FighterStateId::LightAtk:  return moves[static_cast<size_t>(MoveSlot::Light)];
        case FighterStateId::MedAtk:    return moves[static_cast<size_t>(MoveSlot::Medium)];
        case FighterStateId::HeavyAtk:  return moves[static_cast<size_t>(MoveSlot::Heavy)];
        case FighterStateId::Special1:  return moves[static_cast<size_t>(MoveSlot::Special1)];
        case FighterStateId::Special2:  return moves[static_cast<size_t>(MoveSlot::Special2)];
        case FighterStateId::Special3:  return moves[static_cast<size_t>(MoveSlot::Special3)];
        case FighterStateId::ExSpecial: return moves[static_cast<size_t>(MoveSlot::ExSpecial)];
        case FighterStateId::SuperArt:  return moves[static_cast<size_t>(MoveSlot::SuperArt)];
        case FighterStateId::Ultimate:  return moves[static_cast<size_t>(MoveSlot::Ultimate)];
        case FighterStateId::Throw:     return moves[static_cast<size_t>(MoveSlot::Throw)];
        default:                        return moves[static_cast<size_t>(MoveSlot::Light)];
    }
}

namespace {

constexpr MoveDef makeMove(
    const char* name, FighterStateId st,
    i32 startup, i32 active, i32 recovery,
    i32 dmg, i32 chip, i32 hitstun, i32 blockstun, i32 hitstop,
    i32 pushback, i32 launchY, i32 velX,
    i32 meterHit, i32 meterWhiff, i32 meterCost,
    HitHeight height, u16 cancelInto, bool clash, bool armor,
    i32 offX, i32 offY, i32 hw, i32 hh) {
    return MoveDef{
        name, st, startup, active, recovery,
        dmg, chip, hitstun, blockstun, hitstop,
        pushback, launchY, velX, meterHit, meterWhiff, meterCost,
        height, cancelInto, clash, armor,
        HitboxDef{startup, startup + active - 1, offX, offY, hw, hh}
    };
}

const std::array<CharacterDef, static_cast<size_t>(CharacterId::Count)> kRoster = {{
    // 0: AMADIOHA (Igbo — Power / Counter-Striker)
    CharacterDef{
        CharacterId::Amadioha,
        "Amadioha",
        "The Thunder's Verdict",
        "Igbo",
        "Power / Counter-Striker",
        "Verdict Gauge",
        kMaxHealth, 68, 52, 148, 16, 128, 225, 78, 12,
        370, 930, 600,
        {212, 42, 42},   // Crimson ichafu robe
        {240, 246, 255}, // White-blue lightning / nzu chalk
        {{
            makeMove("Lightning Jab", FighterStateId::LightAtk, 5, 3, 7,
                     420, 40, 14, 10, 5, 220, 0, 0, 10, 2, 0,
                     HitHeight::Mid, CANCEL_MEDIUM | CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 520, 1080, 260, 150),
            makeMove("Gavel Strike", FighterStateId::MedAtk, 9, 4, 13,
                     780, 80, 18, 13, 7, 320, 0, 18, 16, 3, 0,
                     HitHeight::Mid, CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 640, 980, 320, 190),
            makeMove("Thunder Verdict", FighterStateId::HeavyAtk, 16, 5, 20,
                     1250, 160, 24, 16, 10, 440, 110, 25, 22, 4, 0,
                     HitHeight::Mid, CANCEL_SPECIAL | CANCEL_SUPER | CANCEL_ULTIMATE,
                     true, false, 740, 960, 390, 230),
            makeMove("Thunder Ram", FighterStateId::Special1, 11, 6, 16,
                     1100, 180, 22, 14, 9, 460, 140, 115, 20, 5, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 580, 880, 350, 260),
            makeMove("Edi Fall", FighterStateId::Special2, 14, 5, 18,
                     980, 150, 22, 15, 8, 350, 0, 0, 18, 4, 0,
                     HitHeight::Overhead, CANCEL_SUPER,
                     false, false, 950, 980, 320, 420),
            makeMove("Oath Breaker", FighterStateId::Special3, 6, 8, 18,
                     1200, 140, 26, 14, 11, 480, 160, 45, 24, 3, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, true, 540, 940, 340, 240),
            makeMove("EX Thunder Ram", FighterStateId::ExSpecial, 9, 7, 15,
                     1500, 250, 28, 16, 11, 560, 190, 145, 0, 0, kExCost,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, true, 620, 900, 380, 280),
            makeMove("Sky Verdict", FighterStateId::SuperArt, 8, 8, 24,
                     2400, 400, 34, 18, 14, 620, 220, 30, 0, 0, kSuperCost,
                     HitHeight::Mid, CANCEL_NONE,
                     false, true, 900, 1020, 620, 580),
            makeMove("Ani's Witness", FighterStateId::Ultimate, 10, 8, 28,
                     3600, 600, 42, 20, 18, 700, 250, 60, 0, 0, kUltimateCost,
                     HitHeight::Unblockable, CANCEL_NONE,
                     false, true, 760, 960, 520, 460),
            makeMove("Oath Seize", FighterStateId::Throw, 5, 2, 20,
                     950, 0, 26, 0, 8, 520, 120, 0, 18, 0, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 440, 960, 250, 220),
        }}
    },

    // 1: IKENGA (Igbo — Technical / Footsies)
    CharacterDef{
        CharacterId::Ikenga,
        "Ikenga",
        "The Right Hand of Victory",
        "Igbo",
        "Technical / Footsies",
        "Momentum",
        kMaxHealth, 80, 64, 168, 15, 140, 232, 92, 12,
        350, 890, 570,
        {196, 138, 38},  // Gold-amber
        {135, 36, 30},   // Earth red
        {{
            makeMove("Mma Quick Slash", FighterStateId::LightAtk, 4, 3, 6,
                     380, 35, 13, 10, 5, 200, 0, 0, 10, 2, 0,
                     HitHeight::Mid, CANCEL_MEDIUM | CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 540, 1020, 270, 140),
            makeMove("Right Hand Thrust", FighterStateId::MedAtk, 8, 4, 12,
                     720, 75, 17, 12, 7, 300, 0, 25, 15, 3, 0,
                     HitHeight::Mid, CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 700, 980, 360, 160),
            makeMove("Horn Cleave", FighterStateId::HeavyAtk, 14, 5, 19,
                     1150, 140, 22, 14, 9, 400, 120, 20, 20, 4, 0,
                     HitHeight::Mid, CANCEL_SPECIAL | CANCEL_SUPER | CANCEL_ULTIMATE,
                     true, false, 780, 960, 410, 210),
            makeMove("Horn Breaker", FighterStateId::Special1, 10, 5, 15,
                     980, 150, 22, 13, 8, 380, 0, 95, 18, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 780, 940, 390, 180),
            makeMove("Achievement Rush", FighterStateId::Special2, 9, 6, 14,
                     920, 140, 20, 12, 8, 340, 130, 110, 18, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 580, 950, 330, 210),
            makeMove("Ngiti Guard Bash", FighterStateId::Special3, 7, 6, 15,
                     820, 100, 22, 14, 9, 420, 0, 20, 20, 3, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, true, 480, 940, 280, 240),
            makeMove("EX Horn Breaker", FighterStateId::ExSpecial, 8, 6, 14,
                     1380, 220, 26, 15, 10, 480, 180, 130, 0, 0, kExCost,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 840, 960, 440, 220),
            makeMove("Ikenga's Ascent", FighterStateId::SuperArt, 7, 9, 22,
                     2250, 360, 32, 16, 13, 520, 230, 75, 0, 0, kSuperCost,
                     HitHeight::Mid, CANCEL_NONE,
                     false, true, 660, 1060, 420, 420),
            makeMove("Unbroken Will", FighterStateId::Ultimate, 8, 8, 26,
                     3400, 520, 40, 18, 16, 620, 240, 90, 0, 0, kUltimateCost,
                     HitHeight::Mid, CANCEL_NONE,
                     false, true, 780, 980, 480, 360),
            makeMove("Warrior's Grip", FighterStateId::Throw, 5, 2, 20,
                     900, 0, 25, 0, 8, 480, 110, 0, 18, 0, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 440, 960, 250, 220),
        }}
    },

    // 2: ALA (Igbo — Grappler / Terrain Control)
    CharacterDef{
        CharacterId::Ala,
        "Ala",
        "The Earth That Judges",
        "Igbo",
        "Grappler / Terrain Control",
        "Sacred Ground",
        10600, 62, 48, 132, 17, 116, 210, 68, 13,
        400, 940, 610,
        {178, 88, 52},   // Terracotta earth
        {76, 162, 92},   // Life green
        {{
            makeMove("Clay Palm", FighterStateId::LightAtk, 6, 3, 8,
                     450, 45, 15, 11, 6, 240, 0, 0, 11, 2, 0,
                     HitHeight::Mid, CANCEL_MEDIUM | CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 500, 1020, 260, 160),
            makeMove("Root Sweep", FighterStateId::MedAtk, 10, 4, 14,
                     820, 85, 19, 13, 8, 340, 0, 0, 16, 3, 0,
                     HitHeight::Low, CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 680, 320, 360, 180),
            makeMove("Earth Breaker", FighterStateId::HeavyAtk, 18, 6, 22,
                     1350, 170, 25, 15, 11, 460, 140, 0, 22, 4, 0,
                     HitHeight::Mid, CANCEL_SPECIAL | CANCEL_SUPER | CANCEL_ULTIMATE,
                     true, false, 700, 760, 380, 280),
            makeMove("Omenala Pillar", FighterStateId::Special1, 13, 6, 18,
                     1050, 160, 24, 14, 9, 360, 210, 0, 20, 5, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 980, 680, 300, 480),
            makeMove("Earth's Embrace", FighterStateId::Special2, 6, 3, 24,
                     1450, 0, 30, 0, 12, 540, 180, 25, 26, 4, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 480, 900, 310, 260),
            makeMove("Root Bind", FighterStateId::Special3, 15, 5, 19,
                     880, 130, 28, 14, 8, 220, 0, 0, 18, 4, 0,
                     HitHeight::Low, CANCEL_SUPER,
                     false, false, 1180, 280, 420, 190),
            makeMove("EX Python Coil", FighterStateId::ExSpecial, 6, 4, 22,
                     1780, 0, 32, 0, 13, 600, 210, 35, 0, 0, kExCost,
                     HitHeight::Throw, CANCEL_NONE,
                     false, true, 520, 920, 340, 280),
            makeMove("Nso Ani", FighterStateId::SuperArt, 9, 8, 25,
                     2500, 420, 36, 18, 14, 580, 240, 0, 0, 0, kSuperCost,
                     HitHeight::Low, CANCEL_NONE,
                     false, true, 960, 520, 680, 380),
            makeMove("Womb of the Earth", FighterStateId::Ultimate, 10, 8, 28,
                     3800, 0, 44, 0, 18, 720, 270, 0, 0, 0, kUltimateCost,
                     HitHeight::Unblockable, CANCEL_NONE,
                     false, true, 640, 740, 520, 460),
            makeMove("Ancestral Throw", FighterStateId::Throw, 5, 2, 20,
                     1050, 0, 26, 0, 9, 520, 140, 0, 20, 0, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 460, 960, 260, 230),
        }}
    },

    // 3: SHANGO (Yoruba — Rushdown / Pressure)
    CharacterDef{
        CharacterId::Shango,
        "Shango",
        "The Thunder King of Oyo",
        "Yoruba",
        "Rushdown / Pressure",
        "Heat of Thunder",
        kMaxHealth, 84, 62, 178, 14, 142, 236, 95, 12,
        355, 895, 575,
        {230, 52, 32},   // Royal red / fire
        {255, 205, 65},  // Fire-lightning gold
        {{
            makeMove("Bata Jab", FighterStateId::LightAtk, 4, 3, 6,
                     400, 45, 14, 10, 5, 200, 0, 0, 11, 2, 0,
                     HitHeight::Mid, CANCEL_MEDIUM | CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 500, 1040, 250, 150),
            makeMove("Oshe Hook", FighterStateId::MedAtk, 8, 4, 12,
                     750, 90, 18, 13, 7, 290, 0, 30, 16, 3, 0,
                     HitHeight::Mid, CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 620, 980, 320, 180),
            makeMove("Oshe Heavy Slam", FighterStateId::HeavyAtk, 14, 5, 18,
                     1200, 170, 23, 15, 10, 400, 130, 35, 22, 4, 0,
                     HitHeight::Mid, CANCEL_SPECIAL | CANCEL_SUPER | CANCEL_ULTIMATE,
                     true, false, 700, 940, 370, 230),
            makeMove("Thunder Step", FighterStateId::Special1, 9, 6, 14,
                     980, 170, 22, 13, 8, 360, 120, 145, 20, 5, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 560, 920, 330, 220),
            makeMove("Oshe Cleave", FighterStateId::Special2, 15, 5, 16,
                     1080, 190, 24, 14, 9, 340, 0, 40, 20, 4, 0,
                     HitHeight::Overhead, CANCEL_SUPER,
                     false, false, 640, 1040, 350, 270),
            makeMove("Firebrand Toss", FighterStateId::Special3, 11, 6, 17,
                     860, 160, 20, 14, 7, 380, 0, 10, 18, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 940, 960, 360, 210),
            makeMove("EX Oshe Blaze", FighterStateId::ExSpecial, 8, 7, 13,
                     1480, 280, 28, 16, 11, 460, 185, 160, 0, 0, kExCost,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, true, 640, 960, 390, 260),
            makeMove("Oba Koso", FighterStateId::SuperArt, 7, 9, 22,
                     2380, 420, 34, 18, 14, 560, 230, 110, 0, 0, kSuperCost,
                     HitHeight::Mid, CANCEL_NONE,
                     false, true, 740, 980, 480, 360),
            makeMove("Wrath of Oyo", FighterStateId::Ultimate, 9, 8, 26,
                     3650, 620, 42, 20, 18, 680, 260, 120, 0, 0, kUltimateCost,
                     HitHeight::Unblockable, CANCEL_NONE,
                     false, true, 820, 1020, 540, 460),
            makeMove("King's Slam", FighterStateId::Throw, 5, 2, 20,
                     950, 0, 25, 0, 8, 500, 130, 0, 18, 0, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 440, 960, 250, 220),
        }}
    },

    // 4: OGUN (Yoruba — Mid-range / Weapon)
    CharacterDef{
        CharacterId::Ogun,
        "Ogun",
        "The Blade That Opens the Road",
        "Yoruba",
        "Mid-range / Weapon",
        "Forge Temper",
        10300, 70, 55, 150, 16, 130, 220, 78, 12,
        380, 920, 590,
        {42, 132, 68},   // Ogun deep green
        {245, 142, 42},  // Molten forge orange
        {{
            makeMove("Iron Hilt Strike", FighterStateId::LightAtk, 5, 3, 7,
                     420, 40, 14, 10, 5, 220, 0, 0, 10, 2, 0,
                     HitHeight::Mid, CANCEL_MEDIUM | CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 560, 1020, 280, 150),
            makeMove("Ada Long Cut", FighterStateId::MedAtk, 10, 4, 14,
                     800, 85, 18, 13, 8, 350, 0, 15, 16, 3, 0,
                     HitHeight::Mid, CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 780, 960, 410, 180),
            makeMove("Anvil Cleaver", FighterStateId::HeavyAtk, 16, 5, 20,
                     1280, 160, 24, 15, 10, 440, 120, 20, 22, 4, 0,
                     HitHeight::Mid, CANCEL_SPECIAL | CANCEL_SUPER | CANCEL_ULTIMATE,
                     true, false, 840, 940, 440, 230),
            makeMove("Road Cleaver", FighterStateId::Special1, 12, 5, 16,
                     1060, 170, 22, 14, 9, 420, 0, 65, 20, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 880, 940, 460, 200),
            makeMove("Chain Snare", FighterStateId::Special2, 13, 5, 18,
                     920, 140, 24, 13, 8, -280, 0, 0, 18, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 1100, 940, 520, 180),
            makeMove("Forge Burst", FighterStateId::Special3, 8, 5, 17,
                     980, 160, 22, 14, 10, 520, 150, 0, 20, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, true, 460, 920, 340, 260),
            makeMove("EX Iron Temper", FighterStateId::ExSpecial, 9, 6, 14,
                     1520, 260, 28, 16, 11, 500, 180, 90, 0, 0, kExCost,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, true, 860, 960, 470, 240),
            makeMove("Path of Iron", FighterStateId::SuperArt, 8, 9, 23,
                     2420, 400, 34, 18, 14, 580, 220, 80, 0, 0, kSuperCost,
                     HitHeight::Mid, CANCEL_NONE,
                     false, true, 840, 980, 500, 340),
            makeMove("The Road Opener", FighterStateId::Ultimate, 10, 8, 28,
                     3700, 600, 42, 20, 18, 700, 240, 70, 0, 0, kUltimateCost,
                     HitHeight::Unblockable, CANCEL_NONE,
                     false, true, 920, 980, 620, 420),
            makeMove("Smith's Vice", FighterStateId::Throw, 5, 2, 20,
                     980, 0, 26, 0, 9, 520, 120, 0, 18, 0, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 450, 960, 260, 220),
        }}
    },

    // 5: OYA (Yoruba — Mobility / Mixup)
    CharacterDef{
        CharacterId::Oya,
        "Oya",
        "The Tempest at the Gate",
        "Yoruba",
        "Mobility / Mixup",
        "Storm Stance",
        9500, 92, 72, 192, 13, 156, 248, 104, 11,
        335, 870, 550,
        {138, 42, 118},  // Deep storm violet
        {216, 135, 255}, // Magenta wind/lightning
        {{
            makeMove("Iru Fan Flick", FighterStateId::LightAtk, 4, 3, 6,
                     360, 35, 13, 10, 5, 190, 0, 0, 10, 2, 0,
                     HitHeight::Mid, CANCEL_MEDIUM | CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 500, 1020, 260, 145),
            makeMove("Whirlwind Arc", FighterStateId::MedAtk, 7, 4, 11,
                     690, 75, 17, 12, 7, 270, 0, 25, 15, 3, 0,
                     HitHeight::Low, CANCEL_HEAVY | CANCEL_SPECIAL | CANCEL_SUPER,
                     false, false, 640, 460, 330, 180),
            makeMove("Tempest Twin Fan", FighterStateId::HeavyAtk, 13, 5, 18,
                     1080, 140, 22, 14, 9, 380, 140, 35, 20, 4, 0,
                     HitHeight::Mid, CANCEL_SPECIAL | CANCEL_SUPER | CANCEL_ULTIMATE,
                     true, false, 700, 960, 360, 220),
            makeMove("Tornado Step", FighterStateId::Special1, 8, 6, 13,
                     880, 140, 20, 13, 8, 320, 130, 165, 18, 4, 0,
                     HitHeight::Overhead, CANCEL_SUPER,
                     false, false, 560, 960, 320, 220),
            makeMove("Storm Fan", FighterStateId::Special2, 11, 6, 16,
                     820, 150, 20, 13, 7, 360, 0, 0, 18, 4, 0,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 980, 960, 380, 220),
            makeMove("Buffalo Charge", FighterStateId::Special3, 10, 6, 15,
                     960, 160, 22, 14, 9, 440, 150, 140, 20, 4, 0,
                     HitHeight::Low, CANCEL_SUPER,
                     false, false, 580, 620, 350, 240),
            makeMove("EX Gate Vortex", FighterStateId::ExSpecial, 7, 7, 13,
                     1360, 240, 26, 15, 10, 420, 200, 155, 0, 0, kExCost,
                     HitHeight::Mid, CANCEL_SUPER,
                     false, false, 700, 960, 420, 300),
            makeMove("Cemetery Gate", FighterStateId::SuperArt, 6, 10, 21,
                     2220, 380, 32, 17, 13, 480, 230, 95, 0, 0, kSuperCost,
                     HitHeight::Mid, CANCEL_NONE,
                     false, true, 780, 980, 520, 380),
            makeMove("Oya's Rebirth", FighterStateId::Ultimate, 8, 8, 25,
                     3450, 560, 40, 18, 16, 620, 250, 140, 0, 0, kUltimateCost,
                     HitHeight::Unblockable, CANCEL_NONE,
                     false, true, 820, 1000, 540, 440),
            makeMove("Gale Toss", FighterStateId::Throw, 5, 2, 20,
                     880, 0, 24, 0, 8, 480, 140, 0, 18, 0, 0,
                     HitHeight::Throw, CANCEL_NONE,
                     false, false, 440, 960, 250, 220),
        }}
    },
}};

const std::array<StageDef, static_cast<size_t>(StageId::Count)> kStages = {{
    {StageId::TrainingGrid,       "Training Grid",        "Deterministic Frame Lab",        {22, 28, 38},  {38, 48, 64},  {46, 52, 60},  {90, 200, 255}},
    {StageId::SacredOathGround,   "Sacred Oath Ground",   "Amadioha's Storm Courtyard",     {18, 22, 46},  {68, 32, 42},  {112, 54, 42}, {235, 240, 255}},
    {StageId::VillageArena,       "Village Arena of Titles", "Ikenga's Carved Square",      {48, 34, 22},  {138, 88, 44}, {116, 78, 46}, {225, 172, 62}},
    {StageId::MbariGrove,         "The Mbari Grove",      "Ala's Sacred Earthen Shrine",    {24, 46, 32},  {82, 68, 48},  {124, 66, 44}, {95, 195, 110}},
    {StageId::OyoPalaceCourtyard, "Oyo Palace Courtyard", "Shango's Royal Thunder Hall",    {44, 16, 20},  {132, 38, 26}, {72, 44, 38},  {255, 195, 60}},
    {StageId::IronRoadForge,      "The Iron Road Forge",  "Ogun's Glowing Anvil Shrine",    {26, 28, 26},  {84, 44, 24},  {48, 48, 52},  {255, 138, 40}},
    {StageId::MarketplaceGate,    "The Marketplace Gate", "Oya's Tempest Crossroads",       {34, 18, 52},  {88, 46, 102}, {58, 46, 68},  {210, 125, 255}},
}};

const std::array<CodexEntry, static_cast<size_t>(CharacterId::Count)> kCodex = {{
    {CharacterId::Amadioha, "Amadioha", "ah-MAH-dee-oh-ha", "Igbo",
     "Thunder, lightning, divine justice, enforcer of oaths",
     "Arbiter of covenants symbolized by the white ram, red and white cloth, and the thunderstone (edi)."},
    {CharacterId::Ikenga, "Ikenga", "ee-KEN-gah", "Igbo",
     "Personal achievement, right hand of agency, war, willpower",
     "Represented by horned wooden carvings holding sword and achievement motifs; victory is earned through effort."},
    {CharacterId::Ala, "Ala (Ani)", "AH-lah / AH-nee", "Igbo",
     "Earth, morality, fertility, guardian of omenala (sacred law)",
     "Highest moral authority of the land; protects ancestors and punishes violations of sacred custom."},
    {CharacterId::Shango, "Shango (Sango)", "shahn-GOH", "Yoruba",
     "Thunder, lightning, fire, justice, bata drumming, royal power",
     "Deified Alafin (King) of Oyo wielding the double-headed axe (oshe) with red-and-white regalia."},
    {CharacterId::Ogun, "Ogun", "oh-GOON", "Yoruba",
     "Iron, blacksmithing, war, craft, opening roads",
     "Patron of smiths, warriors, and builders; clears obstacles with iron tools and disciplined resolve."},
    {CharacterId::Oya, "Oya", "oh-YAH", "Yoruba",
     "Winds, storms, lightning, transformation, guardian of gates",
     "Fierce warrior queen of sudden change and whirlwinds, associated with the Niger River and buffalo imagery."},
}};

}  // namespace

const CharacterDef& getCharacterDef(CharacterId id) {
    const size_t idx = static_cast<size_t>(id);
    return kRoster[(idx < kRoster.size()) ? idx : 0];
}

const StageDef& getStageDef(StageId id) {
    const size_t idx = static_cast<size_t>(id);
    return kStages[(idx < kStages.size()) ? idx : 0];
}

const CodexEntry& getCodexEntry(CharacterId id) {
    const size_t idx = static_cast<size_t>(id);
    return kCodex[(idx < kCodex.size()) ? idx : 0];
}

}  // namespace mythic
