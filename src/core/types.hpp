#pragma once

#include <cstdint>
#include <cstddef>

namespace mythic {

/// Fixed-point milli-units: 1000 = 1.0 meter/unit.
/// All simulation math uses integer arithmetic for cross-platform determinism.
using i32 = int32_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i64 = int64_t;
using u16 = uint16_t;
using u8  = uint8_t;

inline constexpr i32 kScale = 1000;
inline constexpr i32 kTickRateHz = 60;
inline constexpr i64 kTickDurationNs = 1'000'000'000LL / kTickRateHz;
inline constexpr i32 kMaxHealth = 10000;
inline constexpr i32 kMaxMeter = 300;
inline constexpr i32 kExCost = 50;
inline constexpr i32 kSuperCost = 100;
inline constexpr i32 kBreakerCost = 100;
inline constexpr i32 kUltimateCost = 300;
inline constexpr size_t kMaxProjectiles = 4;
inline constexpr i32 kRoundSeconds = 99;
inline constexpr i32 kRoundFrames = kRoundSeconds * kTickRateHz;
inline constexpr i32 kStageHalfWidth = 6000;  // +-6.0 m
inline constexpr i32 kGroundY = 0;

struct Vec2i {
    i32 x = 0;
    i32 y = 0;

    constexpr bool operator==(const Vec2i&) const = default;
};

struct Recti {
    i32 x = 0;      // Center X in world milli-units
    i32 y = 0;      // Bottom or center Y in world milli-units
    i32 halfW = 0;  // Half width
    i32 halfH = 0;  // Half height

    [[nodiscard]] constexpr i32 left() const { return x - halfW; }
    [[nodiscard]] constexpr i32 right() const { return x + halfW; }
    [[nodiscard]] constexpr i32 bottom() const { return y - halfH; }
    [[nodiscard]] constexpr i32 top() const { return y + halfH; }

    [[nodiscard]] constexpr bool overlaps(const Recti& o) const {
        return left() < o.right() && right() > o.left() &&
               bottom() < o.top() && top() > o.bottom();
    }
};

enum class CharacterId : u8 {
    Amadioha  = 0,
    Ikenga    = 1,
    Ala       = 2,
    Shango    = 3,
    Ogun      = 4,
    Oya       = 5,
    Eshu      = 6,
    BabaluAye = 7,
    Aja       = 8,
    Olokun    = 9,
    Count     = 10
};

enum class StageId : u8 {
    TrainingGrid       = 0,
    SacredOathGround   = 1,
    VillageArena       = 2,
    MbariGrove         = 3,
    OyoPalaceCourtyard = 4,
    IronRoadForge      = 5,
    MarketplaceGate    = 6,
    CrossroadsAbyss    = 7,
    SunkenTrench       = 8,
    VolcanicBasalt     = 9,
    Count              = 10
};

/// Deterministic FNV-1a 64-bit hash helper for state checksums.
class Hash64 {
public:
    u64 value = 14695981039346656037ULL;

    constexpr void feedByte(u8 b) {
        value ^= static_cast<u64>(b);
        value *= 1099511628211ULL;
    }

    template <typename T>
    constexpr void feed(const T& v) {
        const u64 raw = static_cast<u64>(v);
        for (size_t i = 0; i < sizeof(T); ++i) {
            feedByte(static_cast<u8>((raw >> (i * 8)) & 0xFFU));
        }
    }
};

struct DeterministicRng {
    u32 state = 0x6D2B79F5U;

    constexpr void seed(u32 s) {
        state = (s == 0) ? 0x6D2B79F5U : s;
    }

    constexpr u32 nextU32() {
        u32 x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }
};

}  // namespace mythic
