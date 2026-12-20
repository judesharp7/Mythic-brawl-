#include "net/net_packet.hpp"
#include <algorithm>

namespace mythic {

namespace {

void writeU16(std::vector<u8>& buf, u16 v) {
    buf.push_back(static_cast<u8>(v & 0xFFU));
    buf.push_back(static_cast<u8>((v >> 8) & 0xFFU));
}

void writeU32(std::vector<u8>& buf, u32 v) {
    buf.push_back(static_cast<u8>(v & 0xFFU));
    buf.push_back(static_cast<u8>((v >> 8) & 0xFFU));
    buf.push_back(static_cast<u8>((v >> 16) & 0xFFU));
    buf.push_back(static_cast<u8>((v >> 24) & 0xFFU));
}

void writeU64(std::vector<u8>& buf, u64 v) {
    for (int i = 0; i < 8; ++i) {
        buf.push_back(static_cast<u8>((v >> (i * 8)) & 0xFFU));
    }
}

u16 readU16(const u8* p) {
    return static_cast<u16>(p[0]) | (static_cast<u16>(p[1]) << 8);
}

u32 readU32(const u8* p) {
    return static_cast<u32>(p[0]) |
           (static_cast<u32>(p[1]) << 8) |
           (static_cast<u32>(p[2]) << 16) |
           (static_cast<u32>(p[3]) << 24);
}

u64 readU64(const u8* p) {
    u64 v = 0;
    for (int i = 0; i < 8; ++i) {
        v |= (static_cast<u64>(p[i]) << (i * 8));
    }
    return v;
}

}  // namespace

std::vector<u8> InputPacket::serialize() const {
    const u8 clampedCount = static_cast<u8>(std::min<size_t>(count, kRedundancy));
    std::vector<u8> out;
    out.reserve(29 + clampedCount * 6);
    writeU32(out, magic);
    writeU32(out, senderPlayer);
    writeU32(out, ackFrame);
    writeU32(out, latestFrame);
    writeU64(out, stateChecksum);
    writeU32(out, checksumFrame);
    out.push_back(clampedCount);
    for (u8 i = 0; i < clampedCount; ++i) {
        writeU32(out, inputs[i].frame);
        writeU16(out, inputs[i].buttons);
    }
    return out;
}

bool InputPacket::deserialize(const u8* data, size_t len, InputPacket& out) {
    if (data == nullptr || len < 29) return false;
    const u32 magic = readU32(data);
    if (magic != kMagic) return false;

    out.magic = magic;
    out.senderPlayer = readU32(data + 4);
    out.ackFrame = readU32(data + 8);
    out.latestFrame = readU32(data + 12);
    out.stateChecksum = readU64(data + 16);
    out.checksumFrame = readU32(data + 24);
    out.count = data[28];
    if (out.count > kRedundancy) return false;
    if (out.senderPlayer > 1U) return false;
    if (out.ackFrame > out.latestFrame || out.checksumFrame > out.latestFrame) return false;

    const size_t expected = 29 + static_cast<size_t>(out.count) * 6;
    // Reject trailing bytes so malformed/framed packets cannot desync a peer.
    if (len != expected) return false;

    constexpr u16 kAllowedButtons =
        BTN_UP | BTN_DOWN | BTN_LEFT | BTN_RIGHT | BTN_LIGHT | BTN_MEDIUM |
        BTN_HEAVY | BTN_SPECIAL | BTN_THROW | BTN_BLOCK;

    size_t off = 29;
    u32 previousFrame = 0;
    for (u8 i = 0; i < out.count; ++i) {
        const u32 frame = readU32(data + off);
        const u16 buttons = readU16(data + off + 4);
        if (frame > out.latestFrame) return false;
        if (i > 0 && frame <= previousFrame) return false;
        if ((buttons & static_cast<u16>(~kAllowedButtons)) != 0) return false;
        out.inputs[i].frame = frame;
        out.inputs[i].buttons = buttons;
        previousFrame = frame;
        off += 6;
    }
    return true;
}

void SimulatedNetLink::configure(NetFaultConfig cfg, u32 seed) {
    cfg_ = cfg;
    rng_.seed(seed);
    queue_.clear();
}

void SimulatedNetLink::send(u32 currentFrame, const InputPacket& pkt) {
    if (cfg_.dropPercent > 0 && (rng_.nextU32() % 100U) < cfg_.dropPercent) {
        return;
    }
    u32 jitter = 0;
    if (cfg_.jitterFrames > 0) {
        jitter = rng_.nextU32() % (cfg_.jitterFrames + 1);
    }
    queue_.push_back(InFlight{currentFrame + cfg_.latencyFrames + jitter, pkt});
}

void SimulatedNetLink::receive(u32 currentFrame, std::vector<InputPacket>& outPackets) {
    outPackets.clear();
    size_t writeIdx = 0;
    for (size_t i = 0; i < queue_.size(); ++i) {
        if (queue_[i].deliverFrame <= currentFrame) {
            outPackets.push_back(queue_[i].packet);
        } else {
            queue_[writeIdx++] = queue_[i];
        }
    }
    queue_.resize(writeIdx);
}

}  // namespace mythic
