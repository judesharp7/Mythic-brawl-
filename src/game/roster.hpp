#pragma once

#include "core/frame_data.hpp"
#include "core/types.hpp"
#include <array>

namespace mythic {

enum class StageTheme : u8 {
    Training = 0,
    StormCourtyard,
    CarvedArena,
    SacredGrove,
    RoyalPalace,
    MoltenForge,
    TempestGate,
    AbyssalCrossroads,
    SunkenTemple,
    VolcanicPit
};

struct StageDef {
    StageId id = StageId::TrainingGrid;
    const char* name = "";
    const char* subtitle = "";
    StageTheme theme = StageTheme::Training;
    std::array<u8, 3> skyTopColor{20, 24, 38};
    std::array<u8, 3> skyBottomColor{45, 52, 76};
    std::array<u8, 3> groundColor{54, 48, 42};
    std::array<u8, 3> accentColor{210, 165, 65};
};

struct CodexEntry {
    CharacterId id = CharacterId::Amadioha;
    const char* deityName = "";
    const char* pronunciation = "";
    const char* tradition = "";
    const char* domains = "";
    const char* loreSummary = "";
};

[[nodiscard]] const CharacterDef& getCharacterDef(CharacterId id);
[[nodiscard]] const StageDef& getStageDef(StageId id);
[[nodiscard]] const CodexEntry& getCodexEntry(CharacterId id);

}  // namespace mythic
