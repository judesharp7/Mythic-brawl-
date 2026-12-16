#include "test_harness.hpp"
#include "mythic_unity_api.h"

#include <cstring>

void runUnityApiTests() {
    MB_CHECK_EQ(mythic_unity_character_count(), 10U);
    MB_CHECK_EQ(mythic_unity_stage_count(), 10U);

    MythicCharacterInfo character{};
    MB_CHECK_EQ(mythic_unity_get_character(6, &character), 1);
    MB_CHECK(character.name != nullptr);
    MB_CHECK(std::strcmp(character.name, "Eshu") == 0);
    MB_CHECK_EQ(character.max_health, 10000);
    MB_CHECK_EQ(mythic_unity_get_character(255, &character), 0);

    MythicMoveInfo move{};
    MB_CHECK_EQ(mythic_unity_get_move(6, 3, &move), 1);
    MB_CHECK(move.name != nullptr);
    MB_CHECK(std::strcmp(move.name, "Crossroads Spark") == 0);
    MB_CHECK(move.startup_frames > 0);
    MB_CHECK_EQ(mythic_unity_get_move(6, 255, &move), 0);

    MythicStageInfo stage{};
    MB_CHECK_EQ(mythic_unity_get_stage(7, &stage), 1);
    MB_CHECK(stage.name != nullptr);
    MB_CHECK(std::strcmp(stage.name, "Four-Way Crossing") == 0);
    MB_CHECK_EQ(mythic_unity_get_stage(255, &stage), 0);

    MythicPlayerSnapshot player{};
    MythicMatchSnapshot match{};
    MB_CHECK_EQ(mythic_unity_get_player(0, &player), 0);
    MB_CHECK_EQ(mythic_unity_step(0), 0);
    MB_CHECK_EQ(mythic_unity_init_match(255, 3, 7, 42), 0);
    MB_CHECK_EQ(mythic_unity_init_match(6, 3, 7, 42), 1);
    MB_CHECK_EQ(mythic_unity_get_player(0, &player), 1);
    MB_CHECK_EQ(player.character_id, 6);
    MB_CHECK_EQ(mythic_unity_get_player(2, &player), 0);
    MB_CHECK_EQ(mythic_unity_get_match(&match), 1);
    MB_CHECK_EQ(match.frame, 0U);

    for (int frame = 0; frame < 50; ++frame) {
        MB_CHECK_EQ(mythic_unity_step(0), 1);
    }
    MB_CHECK_EQ(mythic_unity_get_match(&match), 1);
    MB_CHECK_EQ(match.frame, 50U);
    MB_CHECK_EQ(match.phase, 1);
}
