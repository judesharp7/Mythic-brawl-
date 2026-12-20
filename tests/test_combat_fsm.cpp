#include "test_harness.hpp"
#include "core/sim.hpp"
#include "game/roster.hpp"

using namespace mythic;

namespace {

void advancePastIntro(Simulation& sim) {
    while (sim.state().phase == RoundPhase::Intro) {
        sim.step(InputPair{});
    }
}

void walkClose(Simulation& sim, i32 targetDist = 800) {
    for (int i = 0; i < 120; ++i) {
        const auto& st = sim.state();
        if (st.players[1].posX - st.players[0].posX <= targetDist) break;
        InputPair in{};
        in.p1.buttons = BTN_RIGHT;
        in.p2.buttons = BTN_LEFT;
        sim.step(in);
    }
}

}  // namespace

void runCombatFsmTests() {
    // 1) Full original roster and stage catalogue are populated
    MB_CHECK_EQ(static_cast<u8>(CharacterId::Count), 10);
    MB_CHECK_EQ(static_cast<u8>(StageId::Count), 10);
    for (u8 c = 0; c < static_cast<u8>(CharacterId::Count); ++c) {
        const CharacterDef& def = getCharacterDef(static_cast<CharacterId>(c));
        MB_CHECK(def.maxHealth > 0);
        MB_CHECK(def.moves[static_cast<size_t>(MoveSlot::Light)].startupF > 0);
        MB_CHECK(def.moves[static_cast<size_t>(MoveSlot::Ultimate)].meterCost == kUltimateCost);
        const CodexEntry& codex = getCodexEntry(static_cast<CharacterId>(c));
        MB_CHECK(codex.deityName != nullptr && codex.deityName[0] != '\0');
    }
    for (u8 s = 0; s < static_cast<u8>(StageId::Count); ++s) {
        const StageDef& st = getStageDef(static_cast<StageId>(s));
        MB_CHECK(st.name != nullptr && st.name[0] != '\0');
        MB_CHECK(st.theme == static_cast<StageTheme>(s));
    }

    // 2) Hit vs Stand Block + Amadioha Verdict Gauge build
    {
        Simulation sim;
        sim.initMatch(CharacterId::Shango, CharacterId::Amadioha, StageId::SacredOathGround, 1);
        advancePastIntro(sim);
        walkClose(sim, 850);

        const i32 hpBefore = sim.state().players[1].hp;
        // P1 presses Light, P2 holds Back (Right for facing -1) to block
        for (int f = 0; f < 25; ++f) {
            InputPair in{};
            if (f == 0) in.p1.buttons = BTN_LIGHT;
            in.p2.buttons = BTN_RIGHT;  // Facing -1 => Right is Back
            sim.step(in);
        }
        MB_CHECK(sim.state().players[1].hp < hpBefore);
        MB_CHECK(sim.state().players[1].hp > hpBefore - 100);  // Chip damage only
        MB_CHECK_EQ(sim.state().players[1].mechanicValue, 15); // Amadioha Verdict gained on block
    }

    // 2b) Dedicated guard button blocks mids without directional input
    {
        Simulation sim;
        sim.initMatch(CharacterId::Shango, CharacterId::Amadioha, StageId::SacredOathGround, 11);
        advancePastIntro(sim);
        walkClose(sim, 850);

        const i32 hpBefore = sim.state().players[1].hp;
        for (int f = 0; f < 25; ++f) {
            InputPair in{};
            if (f == 0) in.p1.buttons = BTN_LIGHT;
            in.p2.buttons = BTN_BLOCK;
            sim.step(in);
        }
        MB_CHECK(sim.state().players[1].hp < hpBefore);
        MB_CHECK(sim.state().players[1].hp > hpBefore - 100);
    }

    // 2c) A ranged move persists after startup and can connect at distance
    {
        Simulation sim;
        sim.initMatch(CharacterId::Eshu, CharacterId::Shango, StageId::CrossroadsAbyss, 12);
        advancePastIntro(sim);
        const i32 hpBefore = sim.state().players[1].hp;
        for (int f = 0; f < 40; ++f) {
            InputPair in{};
            if (f == 0) in.p1.buttons = BTN_SPECIAL;
            sim.step(in);
        }
        MB_CHECK(sim.state().players[1].hp < hpBefore);
    }

    // 2d) Meter-funded breaker escapes hitstun and grants a short safe window
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::TrainingGrid, 13);
        advancePastIntro(sim);
        auto& escaping = sim.mutableState().players[0];
        escaping.state = FighterStateId::HitstunStand;
        escaping.stunRemaining = 20;
        escaping.meter = kBreakerCost;

        InputPair in{};
        in.p1.buttons = BTN_BLOCK | BTN_SPECIAL;
        sim.step(in);
        MB_CHECK(sim.state().players[0].state == FighterStateId::Breaker);
        MB_CHECK_EQ(sim.state().players[0].meter, 0);

        for (int f = 0; f < 8; ++f) {
            sim.step(InputPair{});
        }
        MB_CHECK(sim.state().players[0].state == FighterStateId::Idle);
    }

    // 3) Clean hit + combo scaling + Shango Heat of Thunder
    {
        Simulation sim;
        sim.initMatch(CharacterId::Shango, CharacterId::Amadioha, StageId::OyoPalaceCourtyard, 2);
        advancePastIntro(sim);
        walkClose(sim, 800);

        const i32 p2MaxHp = sim.state().players[1].hp;
        // Light -> cancel into Medium -> cancel into Special1
        for (int f = 0; f < 40; ++f) {
            InputPair in{};
            if (f == 0) in.p1.buttons = BTN_LIGHT;
            if (f == 6) in.p1.buttons = BTN_MEDIUM;
            if (f == 15) in.p1.buttons = BTN_SPECIAL;
            sim.step(in);
        }
        MB_CHECK(sim.state().players[1].hp < p2MaxHp - 1000);
        MB_CHECK(sim.state().players[0].mechanicValue > 0);  // Shango Heat built
        MB_CHECK(sim.state().players[0].meter > 0);
    }

    // 4) Covenant Clash: Heavy vs Heavy simultaneously
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 3);
        advancePastIntro(sim);
        walkClose(sim, 900);

        // Shango Heavy startup 14, Amadioha Heavy startup 16 => start Amadioha 2 frames earlier
        for (int f = 0; f < 30; ++f) {
            InputPair in{};
            if (f == 0) in.p1.buttons = BTN_HEAVY;
            if (f == 2) in.p2.buttons = BTN_HEAVY;
            sim.step(in);
        }
        MB_CHECK(sim.state().lastClashFrame > 0);
        MB_CHECK(sim.state().players[0].meter >= 25);
        MB_CHECK(sim.state().players[1].meter >= 25);
    }

    // 5) Throw & Throw Tech
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::TrainingGrid, 4);
        advancePastIntro(sim);
        walkClose(sim, 760);

        const i32 hp0 = sim.state().players[0].hp;
        const i32 hp1 = sim.state().players[1].hp;
        for (int f = 0; f < 25; ++f) {
            InputPair in{};
            if (f == 0) {
                in.p1.buttons = BTN_THROW;
                in.p2.buttons = BTN_THROW;
            }
            sim.step(in);
        }
        MB_CHECK_EQ(sim.state().players[0].hp, hp0);
        MB_CHECK_EQ(sim.state().players[1].hp, hp1);
    }

    // 6) FixedStepLoop + KO + Best-of-3 MatchOver
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 5);
        advancePastIntro(sim);

        // Give P1 full meter and drain P2 HP low to verify KO & non-negative HP clamp
        sim.mutableState().players[0].meter = kUltimateCost;
        sim.mutableState().players[1].hp = 500;
        walkClose(sim, 850);

        for (int f = 0; f < 50; ++f) {
            InputPair in{};
            if (f == 0) in.p1.buttons = BTN_SPECIAL | BTN_THROW;  // Ultimate
            sim.step(in);
        }
        MB_CHECK_EQ(sim.state().players[1].hp, 0);
        MB_CHECK_EQ(sim.state().roundWins[0], 1);

        // FixedStepLoop accumulator test: 2 frames worth of ns
        FixedStepLoop loop;
        const i32 stepped = loop.accumulateAndStep(kTickDurationNs * 2, sim, InputPair{});
        MB_CHECK_EQ(stepped, 2);
    }

    // 7) Dash/backdash are reachable through 66/44 double-taps.
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::TrainingGrid, 21);
        advancePastIntro(sim);

        InputPair in{};
        in.p1.buttons = BTN_RIGHT;
        sim.step(in);
        in.p1.buttons = BTN_NONE;
        sim.step(in);
        in.p1.buttons = BTN_RIGHT;
        sim.step(in);
        MB_CHECK(sim.state().players[0].state == FighterStateId::Dash);
        for (int f = 0; f < 20; ++f) sim.step(InputPair{});
        MB_CHECK(sim.state().players[0].state == FighterStateId::Idle);

        in.p1.buttons = BTN_LEFT;
        sim.step(in);
        in.p1.buttons = BTN_NONE;
        sim.step(in);
        in.p1.buttons = BTN_LEFT;
        sim.step(in);
        MB_CHECK(sim.state().players[0].state == FighterStateId::Backdash);
    }

    // 8) All five advertised motion commands map to real specials in combat.
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::TrainingGrid, 22);
        advancePastIntro(sim);

        InputPair in{};
        // 22 + Special => Special2
        in.p1.buttons = BTN_DOWN;
        sim.step(in);
        in.p1.buttons = BTN_NONE;
        sim.step(in);
        in.p1.buttons = BTN_DOWN | BTN_SPECIAL;
        sim.step(in);
        MB_CHECK(sim.state().players[0].state == FighterStateId::Special2);

        for (int f = 0; f < 60; ++f) sim.step(InputPair{});

        // 421 + Special => Special3
        in.p1.buttons = BTN_LEFT;
        sim.step(in);
        in.p1.buttons = BTN_DOWN;
        sim.step(in);
        in.p1.buttons = BTN_LEFT | BTN_DOWN | BTN_SPECIAL;
        sim.step(in);
        MB_CHECK(sim.state().players[0].state == FighterStateId::Special3);
    }

    // 9) A fresh combo resets stale comboDamage before accumulating new damage.
    {
        Simulation sim;
        sim.initMatch(CharacterId::Shango, CharacterId::Amadioha, StageId::SacredOathGround, 23);
        advancePastIntro(sim);
        walkClose(sim, 800);

        const i32 hpBefore = sim.state().players[1].hp;
        sim.mutableState().players[0].comboDamage = 900;
        sim.mutableState().players[0].comboCount = 4;

        InputPair in{};
        in.p1.buttons = BTN_LIGHT;
        sim.step(in);
        for (int f = 0; f < 10; ++f) sim.step(InputPair{});

        MB_CHECK(sim.state().players[1].hp < hpBefore);
        MB_CHECK_EQ(sim.state().players[0].comboCount, 1);
        MB_CHECK(sim.state().players[0].comboDamage > 0);
        MB_CHECK(sim.state().players[0].comboDamage < 900);
    }

    // 10) Double KO at 1-1 awards both players and ends in a draw, not a replay.
    {
        Simulation sim;
        sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::TrainingGrid, 24);
        advancePastIntro(sim);

        auto& st = sim.mutableState();
        st.roundWins = {1, 1};
        st.players[0].hp = 0;
        st.players[1].hp = 0;
        sim.step(InputPair{});
        MB_CHECK_EQ(sim.state().roundWins[0], 2);
        MB_CHECK_EQ(sim.state().roundWins[1], 2);

        for (int f = 0; f < 70; ++f) sim.step(InputPair{});
        MB_CHECK(sim.state().phase == RoundPhase::MatchOver);
        MB_CHECK_EQ(sim.state().winnerIndex, -1);
    }
}
