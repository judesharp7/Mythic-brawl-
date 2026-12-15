#include "test_harness.hpp"
#include "core/sim.hpp"

using namespace mythic;

namespace {

InputPair genPseudoRandomInput(DeterministicRng& rng, u32 frame) {
    InputPair pair{};
    pair.p1.frame = frame;
    pair.p2.frame = frame;
    const u32 r1 = rng.nextU32();
    const u32 r2 = rng.nextU32();

    auto mapBits = [](u32 r) -> u16 {
        u16 b = 0;
        if (r & 1U) b |= BTN_LEFT;
        else if (r & 2U) b |= BTN_RIGHT;
        if (r & 4U) b |= BTN_DOWN;
        else if ((r & 31U) == 8U) b |= BTN_UP;
        if ((r % 13U) == 0U) b |= BTN_LIGHT;
        if ((r % 19U) == 0U) b |= BTN_MEDIUM;
        if ((r % 29U) == 0U) b |= BTN_HEAVY;
        if ((r % 37U) == 0U) b |= BTN_SPECIAL;
        return b;
    };

    pair.p1.buttons = mapBits(r1);
    pair.p2.buttons = mapBits(r2);
    return pair;
}

}  // namespace

void runSimDeterminismTests() {
    // Run two independent simulations for 1200 frames (20s of 60Hz combat)
    // and assert frame-by-frame checksum equality (NFR-REL-003 / FR-COM-020).
    Simulation simA;
    Simulation simB;
    simA.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 998877U);
    simB.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 998877U);

    DeterministicRng rng;
    rng.seed(424242U);

    MatchState midpointSnapshot{};
    bool snapshotTaken = false;

    for (u32 f = 0; f < 1200; ++f) {
        const InputPair in = genPseudoRandomInput(rng, f);
        simA.step(in);
        simB.step(in);

        const u64 cA = simA.state().computeChecksum();
        const u64 cB = simB.state().computeChecksum();
        MB_CHECK_EQ(cA, cB);
        MB_CHECK(simA.state().players[0].hp >= 0);
        MB_CHECK(simA.state().players[1].hp >= 0);

        if (f == 600) {
            midpointSnapshot = simA.state();
            snapshotTaken = true;
        }
    }

    MB_CHECK(snapshotTaken);

    // Restore simB to frame 601 snapshot and replay frames 601..1199 -> must match simA final checksum!
    const u64 expectedFinal = simA.state().computeChecksum();
    simB.restoreState(midpointSnapshot);

    DeterministicRng rngReplay;
    rngReplay.seed(424242U);
    for (u32 f = 0; f < 1200; ++f) {
        const InputPair in = genPseudoRandomInput(rngReplay, f);
        if (f > 600) {
            simB.step(in);
        }
    }
    MB_CHECK_EQ(simB.state().computeChecksum(), expectedFinal);
}
