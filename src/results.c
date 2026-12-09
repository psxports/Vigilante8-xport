#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "results.h"
#include "text.h"
#include "game.h"

MATCH_RESULT match_result;

static void append_result_text(uint8 *text, uint32 capacity, const char *src)
{
    uint32 offset = (uint32)strlen((const char *)text), idx;

    if (offset < capacity)
    {
        for (idx = 0; idx < capacity - offset; ++idx)
        {
            if ((uint8)src[idx] == 0)
            {
                strcat((char *)text, src);
                return;
            }
        }
    }

    XASSERT(0);
}

static void append_result_scores(uint8 *text, uint32 capacity, RESULT_TEXT_ID format)
{
    uint32 offset;
    RESULT_TEXT_ARGUMENT words[2];

    offset = (uint32)strlen((const char *)text);
    words[0].val = match_result.score[0];
    words[1].val = match_result.score[1];
    game_format_result(text, capacity, offset, format, words, 2);
}

FONT_OVERLAY *results_build_overlay(FONT *font)
{
    uint8 text[256];
    FONT_PACKET_LIST *packets;
    uint32 mode, win, offset;
    VEHICLE *rec;
    RESULT_TEXT_ARGUMENT words[1];
    uint32 score, phase, health, idx;
    const uint8 *password;
    uint32 *counter;

    FUNCTION_MARKER(0x8001392C, "SLUS_005.10");
    mode = ((sint8)match_state.mode);
    XASSERT(mode < 5);
    switch (mode)
    {
        case 0:
            if (match_result.win != 0)
            {
                game_format_result(text, sizeof(text), 0, RESULT_TEXT_WIN_YELLOW, NULL, 0);
                rec = level_objects.player[PLAYER_SLOT_0];
                results_append_statistics(text, sizeof(text), rec);
                if (match_result.objective != 0 && match_result.unlocked_car < 32)
                {
                    offset = (uint32)strlen((const char *)text);
                    idx = match_result.unlocked_car;
                    XASSERT(idx < GAME_CHARACTER_COUNT);

                    game_format_string(text + offset, sizeof(text) - offset, RESULT_TEXT_UNLOCKED, game_characters[idx].driver);
                }
                append_result_text(text, sizeof(text), result_passcode_label);
                offset = (uint32)strlen((const char *)text);
                password = campaign_progress.password[match_result.objective];
                XASSERT(offset <= sizeof(text) - 15);
                for (idx = 0; idx < 14; ++idx)
                {
                    text[offset + idx] = (uint8)(password[idx] + 65);
                }
                text[offset + 14] = 0;
            }
            else
            {
                game_format_result(text, sizeof(text), 0, RESULT_TEXT_LOSE, NULL, 0);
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
                game_format_result(text, sizeof(text), 0, RESULT_TEXT_WIN_GREEN, NULL, 0);
                rec = level_objects.player[PLAYER_SLOT_0];
                results_append_statistics(text, sizeof(text), rec);
            }
            else
            {
                game_format_result(text, sizeof(text), 0, RESULT_TEXT_LOSE, NULL, 0);
            }
            append_result_scores(text, sizeof(text), RESULT_TEXT_SCORE_ENEMIES);
            break;

        case 3:
            rec = level_objects.player[PLAYER_SLOT_0];
            health = rec->rigid.object.counter;
            counter = &match_result.score[health == 0];
            score = *counter;
            phase = match_result.event_count;
            *counter = score + 1;
            health = rec->rigid.object.counter;
            match_result.event_count = phase + 1;
            words[0].val = health != 0 ? 49 : 50;
            game_format_result(text, sizeof(text), 0, RESULT_TEXT_PLAYER_WIN, words, 1);
            rec = level_objects.player[PLAYER_SLOT_0];
            if (rec->rigid.object.counter == 0)
                rec = level_objects.player[PLAYER_SLOT_1];
            results_append_statistics(text, sizeof(text), rec);
            append_result_scores(text, sizeof(text), RESULT_TEXT_SCORE_PLAYERS);
            break;

        case 4:
            win = match_result.win;
            counter = &match_result.score[win == 0];
            score = *counter;
            *counter = score + 1;
            if (win != 0)
            {
                game_format_result(text, sizeof(text), 0, RESULT_TEXT_TEAM_WIN, NULL, 0);
                rec = level_objects.player[PLAYER_SLOT_0];
                rec->controls.combo_total += level_objects.player[PLAYER_SLOT_1]->controls.combo_total;
                rec = level_objects.player[PLAYER_SLOT_0];
                rec->controls.totaled_count += level_objects.player[PLAYER_SLOT_1]->controls.totaled_count;
                rec = level_objects.player[PLAYER_SLOT_0];
                results_append_statistics(text, sizeof(text), rec);
            }
            else
            {
                game_format_result(text, sizeof(text), 0, RESULT_TEXT_TEAM_LOSE, NULL, 0);
            }
            append_result_scores(text, sizeof(text), RESULT_TEXT_SCORE_TEAMS);
            break;

        default:

            XASSERT(0);
    }
    append_result_text(text, sizeof(text), result_replay_prompt);

build_packets:
    packets = font_build_text(font, text, 64, 64);
    return font_overlay_create(packets);
}

uint32 results_append_statistics(uint8 *text, uint32 capacity, const VEHICLE *rec)
{
    uint32 combo_total, totaled_count, budget, capped, objective, rating;
    uint32 offset;
    sint32 time;
    uint32 minutes;
    uint32 rank;
    RESULT_TEXT_ARGUMENT arguments[5];
    const uint8 *label;
    uint32 phase;
    FUNCTION_MARKER(0x800136C4, "SLUS_005.10");
    if (text == NULL || capacity == 0 || memchr(text, 0, capacity) == NULL)
        XASSERT(0);
    budget = ((sint8)match_result.event_count) * 2700 + rec->controls.combo_total * 300 + rec->controls.totaled_count * 600;
    capped = (sint32)budget < (sint32)game_clock.sim_tick ? budget : game_clock.sim_tick;
    if ((sint8)match_state.mode == 0)
    {
        rating = (uint32)((sint64)(sint32)(capped * 85) / (sint32)game_clock.sim_tick);
        if (match_result.objective != 0)
            rating += 15;
    }
    else
    {
        rating = (uint32)((sint64)(sint32)(capped * 100) / (sint32)game_clock.sim_tick);
    }
    offset = (uint32)strlen((const char *)text);
    time = game_clock.sim_tick;
    combo_total = rec->controls.combo_total;
    phase = (sint8)match_result.event_count;
    totaled_count = rec->controls.totaled_count;
    minutes = time / 3600;
    arguments[0].val = minutes;
    arguments[1].val = time / 60 - minutes * 60;
    arguments[2].val = combo_total;
    arguments[3].val = totaled_count;
    arguments[4].val = phase;
    game_format_result(text, capacity, offset, RESULT_TEXT_COMPLETION, arguments, 5);
    if ((sint8)match_state.mode == 0)
    {
        offset = (uint32)strlen((const char *)text);
        objective = match_result.objective;
        arguments[0].string = objective != 0 ? game_text_yes : game_text_no;
        game_format_result(text, capacity, offset, RESULT_TEXT_OBJECTIVE, arguments, 1);
    }
    offset = (uint32)strlen((const char *)text);
    if ((uint32)rec->variant == 12)
    {
        label = game_empty_text;
    }
    else if ((sint8)match_state.mode == 4)
    {
        label = game_empty_text;
    }
    else
    {
        rank = ((sint32)rating >= 26) + ((sint32)rating >= 41) + ((sint32)rating >= 61) + ((sint32)rating >= 76) + ((sint32)rating >= 91);
        if ((uint32)rec->variant >= 6)
            rank += 6;
        label = result_ratings[rank];
    }
    arguments[0].val = rating;
    arguments[1].string = label;
    return game_format_result(text, capacity, offset, RESULT_TEXT_RATING, arguments, 2);
}
