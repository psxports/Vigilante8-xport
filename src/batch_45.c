#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct STATISTICS_FORMAT_CONTEXT
{
    const uint32 *words;
    uint32 count;
    uint32 index;
} STATISTICS_FORMAT_CONTEXT;

static uint32 statistics_divide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0)
        return (sint32)numerator < 0 ? 1 : 0xFFFFFFFF;
    return (uint32)__divdi3PSX((sint64)(sint32)numerator, (sint64)(sint32)denominator);
}

static sint32 statistics_argument(void *opaque, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    STATISTICS_FORMAT_CONTEXT *context = opaque;
    uint32 word;

    if (context->index >= context->count) {
        V8_DEBUG_FPRINTF(stderr, "Unsupported additional statistics format argument\n");
        abort();
    }
    word = context->words[context->index++];
    argument->value = word;
    if (kind == PSX_FORMAT_STRING_REFERENCE || kind == PSX_FORMAT_COUNT16_REFERENCE ||
        kind == PSX_FORMAT_COUNT32_REFERENCE)
        argument->reference = xport_guest_ref(word);
    return 1;
}

static uint32 statistics_format(uint32 destination, uint32 format, const uint32 *words, uint32 count)
{
    STATISTICS_FORMAT_CONTEXT context;

    context.words = words;
    context.count = count;
    context.index = 0;
    return psx_format_arguments(xport_guest_ref(destination), xport_guest_ref(format),
        xport_guest_ref(0x80065214), statistics_argument, &context);
}

static void validate_result_format(uint32 format, const uint32 *words, uint32 count)
{
    static const struct { uint32 address; const char *text; } templates[] = {
        {0x80010084, "\004\300\001@@@Completion time:\011%02i:%02i\012Whammies:\011%i\012Cars Totaled:\011%i of %i\012\004\300"},
        {0x800100CC, "Objective Met:\011%s\012\004\300"},
        {0x800100E4, "\001\200\200\200Rating:\011%i%%\011%s\012"},
        {0x800100FC, "\001\200\200\001\007`\005YOU WIN!\012"},
        {0x80010110, "\001\200\200\001UNLOCKED:\011%s\012"},
        {0x8001013C, "\001`  \007`\005YOU LOSE!\012"},
        {0x80010168, "\001 ` \007`\005YOU WIN!\012"},
        {0x8001017C, "\001\200\200\001\012\007 \005PLAYER\007`\005vs\007\240\005ENEMIES\012\004\300\001\200\200\200\007 \005%i\007`\005:\007\240\005%i"},
        {0x800101B0, "\001 ` \007`\005PLAYER %c WINS!\012"},
        {0x800101C8, "\001\200\200\001\012\007 \005PLAYER 1\007`\005vs\007\240\005PLAYER 2\012\004\300\001\200\200\200\007 \005%i\007`\005:\007\240\005%i"},
        {0x80010200, "\001 ` \007`\005PLAYER TEAM WINS!\012"},
        {0x8001021C, "\001`  \007`\005PLAYER TEAM LOSES!\012"},
        {0x80010238, "\001\200\200\001\012\007 \005PLAYER TEAM\007`\005vs\007\240\005ENEMY TEAM\012\004\300\001\200\200\200\007 \005%i\007`\005:\007\240\005%i"},
        {0x8006571C, "%s destroyed!"},
        {0x8001051C, "%s wrecked\nTotal it!"},
    };
    const char *expected = NULL;
    uint32 index, byte, string_argument;

    for (index = 0; index < sizeof(templates) / sizeof(templates[0]); ++index)
        if (templates[index].address == format)
            expected = templates[index].text;
    if (expected == NULL) {
        V8_DEBUG_FPRINTF(stderr, "Unsupported result format address\n");
        abort();
    }
    index = 0;
    do {
        byte = (uint8)expected[index];
        if (r_u8(format + index) != byte) {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified result format\n");
            abort();
        }
        ++index;
    } while (byte != 0);
    for (index = 0; index < 3; ++index)
        if (r_u32(0x80065214 + index * 4) != 0) {
            V8_DEBUG_FPRINTF(stderr, "Unsupported modified result format defaults\n");
            abort();
        }
    if (format != 0x800100CC && format != 0x800100E4 && format != 0x80010110 && format != 0x8006571C && format != 0x8001051C)
        return;
    string_argument = format == 0x800100E4 ? 1 : 0;
    if (string_argument >= count) {
        V8_DEBUG_FPRINTF(stderr, "Missing result string argument\n");
        abort();
    }
    for (index = 0; index < 256; ++index)
        if (r_u8(words[string_argument] + index) == 0)
            return;
    V8_DEBUG_FPRINTF(stderr, "Result string exceeds original local frame\n");
    abort();
}

uint32 v8_format_result_buffer(uint8 *text, uint32 capacity, uint32 offset, uint32 format, const uint32 *words, uint32 count)
{
    uint8 temporary[512];
    STATISTICS_FORMAT_CONTEXT context;
    uint32 written;

    if (text == NULL || offset >= capacity) {
        V8_DEBUG_FPRINTF(stderr, "Invalid native result output span\n");
        abort();
    }
    validate_result_format(format, words, count);
    context.words = words;
    context.count = count;
    context.index = 0;
    written = psx_format_arguments(xport_host_ref(temporary), xport_guest_ref(format),
        xport_guest_ref(0x80065214), statistics_argument, &context);
    if (written >= sizeof(temporary) || written >= capacity - offset) {
        V8_DEBUG_FPRINTF(stderr, "Result text exceeds original local frame\n");
        abort();
    }
    memcpy(text + offset, temporary, (size_t)written + 1);
    return written;
}

static uint32 build_result_statistics(uint32 text, uint8 *host_text, uint32 capacity, uint32 record)
{
    uint32 total, first, second, budget, capped, objective, rating;
    uint32 offset, time, minutes, arguments[5], label, type, rank;
    sint32 phase;

    total = r_u32(0x80065310);
    phase = r_s8(0x80065980);
    first = r_u8(record + 186);
    second = r_u8(record + 187);
    budget = (uint32)phase * 2700 + first * 300 + second * 600;
    capped = (sint32)budget < (sint32)total ? budget : total;
    if (r_s8(0x80065319) == 0) {
        objective = r_u32(0x80065924);
        rating = statistics_divide(capped * 85, total);
        if (objective != 0)
            rating += 15;
    } else {
        rating = statistics_divide(capped * 100, total);
    }

    offset = host_text != NULL ? (uint32)strlen((const char *)host_text) : sub_80052544(text);
    time = r_u32(0x80065310);
    first = r_u8(record + 186);
    phase = r_s8(0x80065980);
    second = r_u8(record + 187);
    minutes = (sint32)time / 3600;
    arguments[0] = minutes;
    arguments[1] = (uint32)((sint32)time / 60) - minutes * 60;
    arguments[2] = first;
    arguments[3] = second;
    arguments[4] = phase;
    (void)(host_text != NULL ? v8_format_result_buffer(host_text, capacity, offset, 0x80010084, arguments, 5) : statistics_format(text + offset, 0x80010084, arguments, 5));

    if (r_s8(0x80065319) == 0) {
        offset = host_text != NULL ? (uint32)strlen((const char *)host_text) : sub_80052544(text);
        objective = r_u32(0x80065924);
        arguments[0] = objective != 0 ? 0x80065464 : 0x80065468;
        (void)(host_text != NULL ? v8_format_result_buffer(host_text, capacity, offset, 0x800100CC, arguments, 1) : statistics_format(text + offset, 0x800100CC, arguments, 1));
    }

    offset = host_text != NULL ? (uint32)strlen((const char *)host_text) : sub_80052544(text);
    type = r_u8(record + 208);
    if (type == 12) {
        label = 0x80065344;
    } else if (r_s8(0x80065319) == 4) {
        label = 0x80065344;
    } else {
        rank = ((sint32)rating >= 26) + ((sint32)rating >= 41) +
            ((sint32)rating >= 61) + ((sint32)rating >= 76) + ((sint32)rating >= 91);
        type = r_u8(record + 208);
        if (type >= 6)
            rank += 6;
        label = r_u32(0x80056884 + rank * 4);
    }
    arguments[0] = rating;
    arguments[1] = label;
    return (host_text != NULL ? v8_format_result_buffer(host_text, capacity, offset, 0x800100E4, arguments, 2) : statistics_format(text + offset, 0x800100E4, arguments, 2));
}

uint32 sub_800136C4(uint32 text, uint32 record)
{
    FUNCTION_MARKER(0x800136C4, "SLUS_005.10");
    return build_result_statistics(text, NULL, 0, record);
}

uint32 v8_native_136C4_host(uint8 *text, uint32 capacity, uint32 record)
{
    if (text == NULL || capacity == 0 || memchr(text, 0, capacity) == NULL) {
        V8_DEBUG_FPRINTF(stderr, "Native result text is not terminated\n");
        abort();
    }
    return build_result_statistics(0, text, capacity, record);
}
