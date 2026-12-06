#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game_text.h"
#include "game.h"
#include "game_diagnostics.h"

MATCH_RESULT match_result;

static void append_result_text(uint8 *text, uint32 capacity, const char *src)
{
    uint32 offset = (uint32)strlen((const char *)text), idx;

    if (offset < capacity)
    {
        for (idx = 0; idx < capacity - offset; ++idx)
            if ((uint8)src[idx] == 0)
            {
                strcat((char *)text, src);
                return;
            }
    }
    GAME_DEBUG_FPRINTF(stderr, "Result suffix exceeds original local frame\n");
    abort();
}

static void append_result_scores(uint8 *text, uint32 capacity, RESULT_TEXT_ID format)
{
    uint32 offset;
    RESULT_TEXT_ARGUMENT words[2];

    offset = (uint32)strlen((const char *)text);
    words[0].val = match_result.score[0];
    words[1].val = match_result.score[1];
    (void)game_format_result(text, capacity, offset, format, words, 2);
}

FONT_OVERLAY *results_build_overlay(FONT *font)
{
    uint8 text[256];
    FONT_PACKET_LIST *packets;
    uint32 mode, win, total0, total1, offset;
    VEHICLE *rec, *other;
    RESULT_TEXT_ARGUMENT words[1];
    uint32 score, phase, health, idx;
    const uint8 *password;
    uint32 *counter;

    FUNCTION_MARKER(0x8001392C, "SLUS_005.10");
    mode = ((sint8)match_state.mode);
    if (mode >= 5)
    {
        GAME_DEBUG_FPRINTF(stderr, "Unsupported uninitialized result mode %08X\n", mode);
        abort();
    }
    switch (mode)
    {
        case 0:
            win = match_result.win;
            if (win != 0)
            {
                (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_WIN_YELLOW, NULL, 0);
                rec = level_objects.player[PLAYER_SLOT_0];
                (void)results_append_statistics(text, sizeof(text), rec);
                if (match_result.objective != 0 && match_result.unlocked_car < 32)
                {
                    offset = (uint32)strlen((const char *)text);
                    idx = match_result.unlocked_car;
                    XASSERT(idx < GAME_CHARACTER_COUNT);
                    if (idx >= GAME_CHARACTER_COUNT)
                        abort();
                    (void)game_format_string(text + offset, sizeof(text) - offset, RESULT_TEXT_UNLOCKED, game_characters[idx].driver);
                }
                append_result_text(text, sizeof(text), result_passcode_label);
                offset = (uint32)strlen((const char *)text);
                password = campaign_progress.password[match_result.objective];
                if (offset > sizeof(text) - 15)
                {
                    GAME_DEBUG_FPRINTF(stderr, "Result passcode exceeds original local frame\n");
                    abort();
                }
                for (idx = 0; idx < 14; ++idx)
                    text[offset + idx] = (uint8)(password[idx] + 65);
                text[offset + 14] = 0;
            }
            else
            {
                (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_LOSE, NULL, 0);
            }
            append_result_text(text, sizeof(text), result_footer_style);
            goto build_packets;

        case 1:
        case 2:
            win = match_result.win;
            counter = &match_result.score[win == 0];
            score = *counter;
            *counter = score + 1;
            if (win != 0)
            {
                (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_WIN_GREEN, NULL, 0);
                rec = level_objects.player[PLAYER_SLOT_0];
                (void)results_append_statistics(text, sizeof(text), rec);
            }
            else
            {
                (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_LOSE, NULL, 0);
            }
            append_result_scores(text, sizeof(text), RESULT_TEXT_SCORE_ENEMIES);
            break;

        case 3:
            rec = level_objects.player[PLAYER_SLOT_0];
            health = rec->rigid.object.health;
            counter = &match_result.score[health == 0];
            score = *counter;
            phase = match_result.event_count;
            *counter = score + 1;
            health = rec->rigid.object.health;
            match_result.event_count = phase + 1;
            words[0].val = health != 0 ? 49 : 50;
            (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_PLAYER_WIN, words, 1);
            rec = level_objects.player[PLAYER_SLOT_0];
            if (rec->rigid.object.health == 0)
                rec = level_objects.player[PLAYER_SLOT_1];
            (void)results_append_statistics(text, sizeof(text), rec);
            append_result_scores(text, sizeof(text), RESULT_TEXT_SCORE_PLAYERS);
            break;

        case 4:
            win = match_result.win;
            counter = &match_result.score[win == 0];
            score = *counter;
            *counter = score + 1;
            if (win != 0)
            {
                (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_TEAM_WIN, NULL, 0);
                rec = level_objects.player[PLAYER_SLOT_0];
                other = level_objects.player[PLAYER_SLOT_1];
                total0 = rec->controls.combo_total;
                total1 = other->controls.combo_total;
                rec->controls.combo_total = total0 + total1;
                rec = level_objects.player[PLAYER_SLOT_0];
                other = level_objects.player[PLAYER_SLOT_1];
                total0 = rec->controls.totaled_count;
                total1 = other->controls.totaled_count;
                rec->controls.totaled_count = total0 + total1;
                rec = level_objects.player[PLAYER_SLOT_0];
                (void)results_append_statistics(text, sizeof(text), rec);
            }
            else
            {
                (void)game_format_result(text, sizeof(text), 0, RESULT_TEXT_TEAM_LOSE, NULL, 0);
            }
            append_result_scores(text, sizeof(text), RESULT_TEXT_SCORE_TEAMS);
            break;

        default:
            GAME_DEBUG_FPRINTF(stderr, "Invalid result mode %u\n", mode);
            abort();
    }
    append_result_text(text, sizeof(text), result_replay_prompt);

build_packets:
    packets = font_build_text(font, text, 64, 64);
    return font_overlay_create(packets);
}
