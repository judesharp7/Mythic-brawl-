#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MythicPlayerSnapshot {
    int32_t character_id;
    int32_t pos_x_milli;
    int32_t pos_y_milli;
    int32_t facing;
    int32_t state_id;
    int32_t hp;
    int32_t max_hp;
    int32_t meter;
    int32_t combo_count;
    int32_t mechanic_value;
    int32_t mechanic_timer;
    int32_t mechanic_mode;
} MythicPlayerSnapshot;

typedef struct MythicMatchSnapshot {
    uint32_t frame;
    uint32_t round_number;
    int32_t phase;
    int32_t timer_seconds;
    int32_t round_wins[2];
} MythicMatchSnapshot;

typedef struct MythicCharacterInfo {
    const char* name;
    const char* title;
    const char* tradition;
    const char* archetype;
    const char* mechanic_name;
    int32_t max_health;
    int32_t walk_forward_speed;
    int32_t walk_backward_speed;
    uint32_t primary_rgb;
    uint32_t accent_rgb;
} MythicCharacterInfo;

typedef struct MythicMoveInfo {
    const char* name;
    int32_t startup_frames;
    int32_t active_frames;
    int32_t recovery_frames;
    int32_t damage;
    int32_t chip_damage;
    int32_t meter_cost;
    int32_t hitstun_frames;
    int32_t height;
    int32_t state_id;
} MythicMoveInfo;

typedef struct MythicStageInfo {
    const char* name;
    const char* subtitle;
    uint32_t sky_top_rgb;
    uint32_t sky_bottom_rgb;
    uint32_t ground_rgb;
    uint32_t accent_rgb;
} MythicStageInfo;

int32_t mythic_unity_init_match(uint8_t player_one_character,
                                uint8_t player_two_character,
                                uint8_t stage,
                                uint32_t seed);
int32_t mythic_unity_step(uint16_t player_one_buttons);
int32_t mythic_unity_get_player(uint32_t player_index, MythicPlayerSnapshot* out);
int32_t mythic_unity_get_match(MythicMatchSnapshot* out);
int32_t mythic_unity_get_character(uint8_t character_id, MythicCharacterInfo* out);
int32_t mythic_unity_get_move(uint8_t character_id, uint8_t move_slot, MythicMoveInfo* out);
int32_t mythic_unity_get_stage(uint8_t stage_id, MythicStageInfo* out);
uint32_t mythic_unity_character_count(void);
uint32_t mythic_unity_stage_count(void);

#ifdef __cplusplus
}
#endif
