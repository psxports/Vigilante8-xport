#ifndef TEXT_H
#define TEXT_H

#include "xport.h"

#if USE_NET
typedef struct TEXT_EDIT
{
    char *text;
    uint32 length, capacity, serial;
} TEXT_EDIT;

uint32 text_edit_apply(TEXT_EDIT *edit);
#endif

typedef struct VEHICLE VEHICLE;

typedef enum RESULT_TEXT_ID
{
    RESULT_TEXT_COMPLETION,
    RESULT_TEXT_OBJECTIVE,
    RESULT_TEXT_RATING,
    RESULT_TEXT_WIN_YELLOW,
    RESULT_TEXT_UNLOCKED,
    RESULT_TEXT_LOSE,
    RESULT_TEXT_WIN_GREEN,
    RESULT_TEXT_SCORE_ENEMIES,
    RESULT_TEXT_PLAYER_WIN,
    RESULT_TEXT_SCORE_PLAYERS,
    RESULT_TEXT_TEAM_WIN,
    RESULT_TEXT_TEAM_LOSE,
    RESULT_TEXT_SCORE_TEAMS,
    RESULT_TEXT_DESTROYED,
    RESULT_TEXT_WRECKED,
    RESULT_TEXT_APPROACHING,
    RESULT_TEXT_TOTALED,
    RESULT_TEXT_COUNT
} RESULT_TEXT_ID;

enum
{
    GAME_CHARACTER_COUNT = 15
};

typedef struct GAME_CHARACTER_TEXT
{
    const uint8 *driver;
    const uint8 *vehicle;
} GAME_CHARACTER_TEXT;

extern const GAME_CHARACTER_TEXT game_characters[GAME_CHARACTER_COUNT];
extern const uint8 game_player_one[];
extern const uint8 game_player_two[];

const uint8 *object_disp_name(const VEHICLE *object);

typedef union RESULT_TEXT_ARGUMENT
{
    uint32 val;
    const uint8 *string;
} RESULT_TEXT_ARGUMENT;

uint32 game_format_result(uint8 *text, uint32 capacity, uint32 offset, RESULT_TEXT_ID format, const RESULT_TEXT_ARGUMENT *arguments, uint32 count);

extern const uint8 game_text_yes[];
extern const uint8 game_text_no[];
extern const uint8 game_empty_text[];

enum
{
    RESULT_RATING_COUNT = 12
};

extern const uint8 *const result_ratings[RESULT_RATING_COUNT];

uint32 game_format_string(uint8 *text, uint32 capacity, RESULT_TEXT_ID format, const uint8 *string);

extern const char *const result_text[RESULT_TEXT_COUNT];
extern const uint32 text_format_defaults[3];

extern const char result_passcode_label[];
extern const char result_footer_style[];
extern const char result_replay_prompt[];

#endif
