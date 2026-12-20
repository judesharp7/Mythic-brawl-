#include "test_harness.hpp"
#include "core/sim.hpp"
#include "net/net_packet.hpp"

using namespace mythic;

void runRollbackNetTests() {
    // 1) InputPacket serialize / deserialize roundtrip
    {
        InputPacket pkt{};
        pkt.senderPlayer = 0;
        pkt.ackFrame = 42;
        pkt.latestFrame = 50;
        pkt.stateChecksum = 0xDEADBEEFCAFEBABEULL;
        pkt.checksumFrame = 48;
        pkt.count = 3;
        pkt.inputs[0] = InputFrame{48, BTN_RIGHT};
        pkt.inputs[1] = InputFrame{49, BTN_RIGHT | BTN_LIGHT};
        pkt.inputs[2] = InputFrame{50, BTN_SPECIAL};

        const auto bytes = pkt.serialize();
        InputPacket decoded{};
        MB_CHECK(InputPacket::deserialize(bytes.data(), bytes.size(), decoded));
        MB_CHECK_EQ(decoded.senderPlayer, pkt.senderPlayer);
        MB_CHECK_EQ(decoded.ackFrame, pkt.ackFrame);
        MB_CHECK_EQ(decoded.latestFrame, pkt.latestFrame);
        MB_CHECK_EQ(decoded.stateChecksum, pkt.stateChecksum);
        MB_CHECK_EQ(decoded.count, pkt.count);
        MB_CHECK_EQ(decoded.inputs[1].buttons, pkt.inputs[1].buttons);
    }

    // 1b) Malformed packets are rejected before they can reach rollback state.
    {
        InputPacket pkt{};
        pkt.senderPlayer = 0;
        pkt.latestFrame = 5;
        pkt.checksumFrame = 5;
        pkt.count = 1;
        pkt.inputs[0] = InputFrame{5, BTN_RIGHT};
        const auto good = pkt.serialize();
        InputPacket decoded{};

        auto mutated = good;
        mutated[4] = 2;  // senderPlayer > 1
        MB_CHECK(!InputPacket::deserialize(mutated.data(), mutated.size(), decoded));

        mutated = good;
        mutated[24] = 6;  // checksumFrame > latestFrame
        MB_CHECK(!InputPacket::deserialize(mutated.data(), mutated.size(), decoded));

        mutated = good;
        mutated[29 + 5] = 0x80;  // unknown button bit (high byte)
        MB_CHECK(!InputPacket::deserialize(mutated.data(), mutated.size(), decoded));

        mutated = good;
        mutated.push_back(0x00);  // trailing byte
        MB_CHECK(!InputPacket::deserialize(mutated.data(), mutated.size(), decoded));
    }

    // 2) Full 200-frame networked simulation with latency=4 frames, jitter=2, drop=10%
    //    vs Ground-Truth lockstep simulation -> final checksums MUST match!
    Simulation groundTruth;
    groundTruth.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 777U);

    Simulation p1Sim;
    p1Sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 777U);
    RollbackManager p1Rb;
    p1Rb.reset(p1Sim.state());

    SimulatedNetLink p2ToP1Link;
    p2ToP1Link.configure(NetFaultConfig{4, 2, 10}, 1337U);

    constexpr u32 kTotalFrames = 200;
    std::vector<InputFrame> p1History(kTotalFrames);
    std::vector<InputFrame> p2History(kTotalFrames);

    DeterministicRng inputRng;
    inputRng.seed(5555U);

    for (u32 f = 0; f < kTotalFrames; ++f) {
        p1History[f] = InputFrame{f, static_cast<u16>((inputRng.nextU32() & 1U) ? BTN_RIGHT : BTN_LIGHT)};
        p2History[f] = InputFrame{f, static_cast<u16>((f % 15U == 0U) ? BTN_MEDIUM : BTN_LEFT)};
        groundTruth.step(InputPair{p1History[f], p2History[f]});
    }

    // Step P1 with delayed/lossy redundant packets from P2, plus tail frames to flush all packets
    std::vector<InputPacket> arrived;
    for (u32 f = 0; f < kTotalFrames + 12; ++f) {
        if (f < kTotalFrames) {
            InputPacket pkt{};
            pkt.senderPlayer = 1;
            pkt.latestFrame = f;
            u8 cnt = 0;
            const u32 start = (f + 1 >= InputPacket::kRedundancy) ? (f + 1 - InputPacket::kRedundancy) : 0;
            for (u32 k = start; k <= f; ++k) {
                pkt.inputs[cnt++] = p2History[k];
            }
            pkt.count = cnt;
            p2ToP1Link.send(f, pkt);
        }

        p2ToP1Link.receive(f, arrived);
        for (const auto& pkt : arrived) {
            for (u8 i = 0; i < pkt.count; ++i) {
                p1Rb.onRemoteInput(1, pkt.inputs[i]);
            }
        }
        p1Rb.syncAndResimulate(p1Sim, 0);

        if (f < kTotalFrames) {
            p1Rb.recordLocalAndAdvance(p1Sim, p1History[f], 0);
        }
    }

    MB_CHECK(p1Rb.totalRollbacks() > 0);  // Mispredictions actually occurred & rolled back
    MB_CHECK_EQ(p1Sim.state().computeChecksum(), groundTruth.state().computeChecksum());
}
