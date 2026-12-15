#pragma once

#include "core/input.hpp"
#include "core/types.hpp"
#include <array>
#include <vector>

namespace mythic {

/// Wire packet carrying redundant inputs (last kRedundancy frames) for UDP rollback transport.
struct InputPacket {
    static constexpr size_t kRedundancy = 8;
    static constexpr u32 kMagic = 0x4D425257U;  // "MBRW"

    u32 magic = kMagic;
    u32 senderPlayer = 0;
    u32 ackFrame = 0;
    u32 latestFrame = 0;
    u8 count = 0;
    std::array<InputFrame, kRedundancy> inputs{};
    u64 stateChecksum = 0;
    u32 checksumFrame = 0;

    [[nodiscard]] std::vector<u8> serialize() const;
    [[nodiscard]] static bool deserialize(const u8* data, size_t len, InputPacket& out);
};

/// Deterministic network fault-injection simulator for rollback/desync testing.
struct NetFaultConfig {
    u32 latencyFrames = 3;      // One-way delay in frames (3F = 50ms)
    u32 jitterFrames = 1;       // +- jitter
    u32 dropPercent = 0;        // 0..100 packet drop probability
};

class SimulatedNetLink {
public:
    void configure(NetFaultConfig cfg, u32 seed);
    void send(u32 currentFrame, const InputPacket& pkt);
    void receive(u32 currentFrame, std::vector<InputPacket>& outPackets);

private:
    struct InFlight {
        u32 deliverFrame = 0;
        InputPacket packet{};
    };
    NetFaultConfig cfg_{};
    DeterministicRng rng_{};
    std::vector<InFlight> queue_{};
};

}  // namespace mythic
