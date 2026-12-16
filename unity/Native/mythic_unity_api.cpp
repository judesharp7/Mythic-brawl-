#include "mythic_unity_api.h"

#include "core/sim.hpp"
#include "game/roster.hpp"
#include "game/sparring_ai.hpp"

namespace {

mythic::Simulation gSimulation;
bool gInitialized = false;

bool validCharacter(uint8_t id) {
    return id < static_cast<uint8_t>(mythic::CharacterId::Count);
}

bool validStage(uint8_t id) {
    return id < static_cast<uint8_t>(mythic::StageId::Count);
}

uint32_t packRgb(const std::array<mythic::u8, 3>& color) {
    return (static_cast<uint32_t>(color[0]) << 16U) |
           (static_cast<uint32_t>(color[1]) << 8U) |
           static_cast<uint32_t>(color[2]);
}

}  // namespace

extern "C" int32_t mythic_unity_init_match(uint8_t playerOneCharacter,
                                          uint8_t playerTwoCharacter,
                                          uint8_t stage,
                                          uint32_t seed) {
    if (!validCharacter(playerOneCharacter) || !validCharacter(playerTwoCharacter) ||
        !validStage(stage)) {
        return 0;
    }

    gSimulation.initMatch(static_cast<mythic::CharacterId>(playerOneCharacter),
                          static_cast<mythic::CharacterId>(playerTwoCharacter),
                          static_cast<mythic::StageId>(stage), seed);
    gInitialized = true;
    return 1;
}

extern "C" int32_t mythic_unity_step(uint16_t playerOneButtons) {
    if (!gInitialized) return 0;

    mythic::InputPair inputs{};
    inputs.p1.frame = gSimulation.state().frame;
    inputs.p1.buttons = playerOneButtons;
    inputs.p2 = mythic::computeSparringAiInput(gSimulation.state());
    gSimulation.step(inputs);
    return 1;
}

extern "C" int32_t mythic_unity_get_player(uint32_t playerIndex,
                                           MythicPlayerSnapshot* out) {
    if (!gInitialized || out == nullptr || playerIndex >= 2) return 0;

    const mythic::PlayerState& player = gSimulation.state().players[playerIndex];
    const mythic::CharacterDef& character = mythic::getCharacterDef(player.charId);
    *out = MythicPlayerSnapshot{
        static_cast<int32_t>(player.charId),
        player.posX,
        player.posY,
        player.facing,
        static_cast<int32_t>(player.state),
        player.hp,
        character.maxHealth,
        player.meter,
        player.comboCount,
        player.mechanicValue,
        player.mechanicTimer,
        player.mechanicMode
    };
    return 1;
}

extern "C" int32_t mythic_unity_get_match(MythicMatchSnapshot* out) {
    if (!gInitialized || out == nullptr) return 0;

    const mythic::MatchState& state = gSimulation.state();
    *out = MythicMatchSnapshot{
        state.frame,
        state.roundNumber,
        static_cast<int32_t>(state.phase),
        (state.roundTimerFrames + mythic::kTickRateHz - 1) / mythic::kTickRateHz,
        {state.roundWins[0], state.roundWins[1]}
    };
    return 1;
}

extern "C" int32_t mythic_unity_get_character(uint8_t characterId,
                                              MythicCharacterInfo* out) {
    if (!validCharacter(characterId) || out == nullptr) return 0;

    const mythic::CharacterDef& character =
        mythic::getCharacterDef(static_cast<mythic::CharacterId>(characterId));
    *out = MythicCharacterInfo{
        character.name,
        character.title,
        character.tradition,
        character.archetype,
        character.uniqueMechanicName,
        character.maxHealth,
        character.walkFwdSpeed,
        character.walkBackSpeed,
        packRgb(character.primaryColor),
        packRgb(character.accentColor)
    };
    return 1;
}

extern "C" int32_t mythic_unity_get_move(uint8_t characterId,
                                         uint8_t moveSlot,
                                         MythicMoveInfo* out) {
    if (!validCharacter(characterId) ||
        moveSlot >= static_cast<uint8_t>(mythic::MoveSlot::Count) || out == nullptr) {
        return 0;
    }

    const mythic::MoveDef& move =
        mythic::getCharacterDef(static_cast<mythic::CharacterId>(characterId))
            .moves[moveSlot];
    *out = MythicMoveInfo{
        move.name,
        move.startupF,
        move.activeF,
        move.recoveryF,
        move.damage,
        move.chipDamage,
        move.meterCost,
        move.hitstunF,
        static_cast<int32_t>(move.height),
        static_cast<int32_t>(move.stateId)
    };
    return 1;
}

extern "C" int32_t mythic_unity_get_stage(uint8_t stageId, MythicStageInfo* out) {
    if (!validStage(stageId) || out == nullptr) return 0;

    const mythic::StageDef& stage =
        mythic::getStageDef(static_cast<mythic::StageId>(stageId));
    *out = MythicStageInfo{
        stage.name,
        stage.subtitle,
        packRgb(stage.skyTopColor),
        packRgb(stage.skyBottomColor),
        packRgb(stage.groundColor),
        packRgb(stage.accentColor)
    };
    return 1;
}

extern "C" uint32_t mythic_unity_character_count(void) {
    return static_cast<uint32_t>(mythic::CharacterId::Count);
}

extern "C" uint32_t mythic_unity_stage_count(void) {
    return static_cast<uint32_t>(mythic::StageId::Count);
}
