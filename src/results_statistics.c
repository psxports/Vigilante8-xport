#include <stdlib.h>
#include <string.h>

#include "game_text.h"
#include "game.h"

static uint32 statistics_divide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0)
        return (sint32)numerator < 0 ? 1 : 0xFFFFFFFF;
    return (uint32)__divdi3PSX((sint64)(sint32)numerator, (sint64)(sint32)denominator);
}

uint32 results_append_statistics(uint8 *text, uint32 capacity, const VEHICLE *rec)
{
    uint32 total, combo_total, totaled_count, budget, capped, objective, rating;
    uint32 offset;
    sint32 time;
    uint32 minutes;
    uint32 type;
    uint32 rank;
    RESULT_TEXT_ARGUMENT arguments[5];
    const uint8 *label;
    uint32 phase;
    FUNCTION_MARKER(0x800136C4u, "SLUS_005.10");
    if (text == NULL || capacity == 0u || memchr(text, 0, capacity) == NULL)
        abort();

    total = game_clock.sim_tick;
    phase = (sint8)match_result.event_count;
    combo_total = rec->controls.combo_total;
    totaled_count = rec->controls.totaled_count;
    budget = phase * 2700 + combo_total * 300 + totaled_count * 600;
    capped = (sint32)budget < (sint32)total ? budget : total;
    if ((sint8)match_state.mode == 0)
    {
        objective = match_result.objective;
        rating = statistics_divide(capped * 85, total);
        if (objective != 0)
            rating += 15;
    }
    else
    {
        rating = statistics_divide(capped * 100, total);
    }

    offset = (uint32)strlen((const char *)text);
    time = game_clock.sim_tick;
    combo_total = rec->controls.combo_total;
    phase = (sint8)match_result.event_count;
    totaled_count = rec->controls.totaled_count;
    minutes = time / 3600;
    arguments[0].val = minutes;
    arguments[1].val = (time / 60) - minutes * 60;
    arguments[2].val = combo_total;
    arguments[3].val = totaled_count;
    arguments[4].val = phase;
    (void)game_format_result(text, capacity, offset, RESULT_TEXT_COMPLETION, arguments, 5);

    if ((sint8)match_state.mode == 0)
    {
        offset = (uint32)strlen((const char *)text);
        objective = match_result.objective;
        arguments[0].string = objective != 0 ? game_text_yes : game_text_no;
        (void)game_format_result(text, capacity, offset, RESULT_TEXT_OBJECTIVE, arguments, 1);
    }

    offset = (uint32)strlen((const char *)text);
    type = rec->variant;
    if (type == 12)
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
        type = rec->variant;
        if (type >= 6)
            rank += 6;
        label = result_ratings[rank];
    }
    arguments[0].val = rating;
    arguments[1].string = label;
    return game_format_result(text, capacity, offset, RESULT_TEXT_RATING, arguments, 2);
}
