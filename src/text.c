#include <stdlib.h>
#include <string.h>

#include "text.h"
#include "psx.h"

#if USE_NET
uint32 text_edit_apply(TEXT_EDIT *edit)
{
    uint32 index, erase;
    if (edit->serial == xport_text.serial)
        return 0;
    edit->serial = xport_text.serial;
    for (index = 0; index <= XPORT_TEXT_LIMIT; ++index)
    {
        erase = xport_text.erase[index];
        edit->length -= erase < edit->length ? erase : edit->length;
        edit->text[edit->length] = '\0';
        if (xport_text.text[index] == '\0')
            break;
        if (edit->length + 1 < edit->capacity)
        {
            edit->text[edit->length++] = xport_text.text[index];
            edit->text[edit->length] = '\0';
        }
    }
    return xport_text.action;
}
#endif

/* formatter defaults are flags, width and precision */
const uint32 text_format_defaults[3] = {0, 0, 0};

const char *const result_text[RESULT_TEXT_COUNT] = {"\004\300\001@@@Completion time:\011%02i:%02i\012Whammies:\011%i\012Cars Totaled:\011%i of %i\012\004\300", "Objective Met:\011%s\012\004\300", "\001\200\200\200Rating:\011%i%%\011%s\012", "\001\200\200\001\007`\005YOU WIN!\012", "\001\200\200\001UNLOCKED:\011%s\012", "\001`  \007`\005YOU LOSE!\012", "\001 ` \007`\005YOU WIN!\012", "\001\200\200\001\012\007 \005PLAYER\007`\005vs\007\240\005ENEMIES\012\004\300\001\200\200\200\007 \005%i\007`\005:\007\240\005%i", "\001 ` \007`\005PLAYER %c WINS!\012", "\001\200\200\001\012\007 \005PLAYER 1\007`\005vs\007\240\005PLAYER 2\012\004\300\001\200\200\200\007 \005%i\007`\005:\007\240\005%i", "\001 ` \007`\005PLAYER TEAM WINS!\012", "\001`  \007`\005PLAYER TEAM LOSES!\012", "\001\200\200\001\012\007 \005PLAYER TEAM\007`\005vs\007\240\005ENEMY TEAM\012\004\300\001\200\200\200\007 \005%i\007`\005:\007\240\005%i", "%s destroyed!", "%s wrecked\nTotal it!", "%s approaching...", "%s TOTALED!"};

const char result_passcode_label[] = "\001\200\200\001\007`\005PASSCODE:\012\007`\005";
const char result_footer_style[] = "\001@@@\010\220\007`\005";
const char result_replay_prompt[] = "\001@@@\010\220\007`\005Press \200 to replay, \202 to quit";

const uint8 game_player_one[] = "PLAYER 1";
const uint8 game_player_two[] = "PLAYER 2";

const uint8 game_text_yes[] = "Yes";
const uint8 game_text_no[] = "No";
const uint8 game_empty_text[] = "";

const uint8 *const result_ratings[RESULT_RATING_COUNT] = {(const uint8 *)"Civilian", (const uint8 *)"Greenhorn", (const uint8 *)"Good Samaritan", (const uint8 *)"Hero", (const uint8 *)"Urban Legend", (const uint8 *)"Vigilante", (const uint8 *)"Delinquent", (const uint8 *)"Minor Felon", (const uint8 *)"Thug", (const uint8 *)"Major Con", (const uint8 *)"Most Wanted", (const uint8 *)"Coyote"};

typedef struct RESULT_FORMAT_CONTEXT
{
    const RESULT_TEXT_ARGUMENT *arguments;
    uint32 count;
    uint32 idx;
} RESULT_FORMAT_CONTEXT;

static sint32 result_format_argument(void *opaque, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    RESULT_FORMAT_CONTEXT *context = opaque;
    const RESULT_TEXT_ARGUMENT *val;
    XASSERT(context->idx < context->count);
    val = &context->arguments[context->idx++];
    if (kind == PSX_FORMAT_STRING_REFERENCE)
    {
        argument->value = 0;
        /* the formatter only reads this const string reference */
        argument->reference = xport_host_ref((void *)val->string);
    }
    else if (kind == PSX_FORMAT_COUNT16_REFERENCE || kind == PSX_FORMAT_COUNT32_REFERENCE)
        return 0;
    else
        argument->value = val->val;
    return 1;
}

static void validate_result_arguments(RESULT_TEXT_ID format, const RESULT_TEXT_ARGUMENT *arguments, uint32 count)
{
    uint32 idx, string_argument;
    const uint8 *string;
    XASSERT((uint32)format < RESULT_TEXT_COUNT);

    if (format != RESULT_TEXT_OBJECTIVE && format != RESULT_TEXT_RATING && format != RESULT_TEXT_UNLOCKED && format != RESULT_TEXT_DESTROYED && format != RESULT_TEXT_WRECKED && format != RESULT_TEXT_APPROACHING && format != RESULT_TEXT_TOTALED)
        return;
    string_argument = format == RESULT_TEXT_RATING ? 1 : 0;
    XASSERT((string_argument < count) && (arguments != NULL));
    string = arguments[string_argument].string;
    if (string == NULL)
        return;
    for (idx = 0; idx < 256; ++idx)
    {
        if (string[idx] == 0)
            return;
    }
    XASSERT(0);
}

uint32 game_format_result(uint8 *text, uint32 capacity, uint32 offset, RESULT_TEXT_ID format, const RESULT_TEXT_ARGUMENT *arguments, uint32 count)
{
    uint8 tmp[512];
    RESULT_FORMAT_CONTEXT context = {arguments, count, 0};
    uint32 written;
    XASSERT((text != NULL) && (offset < capacity));
    validate_result_arguments(format, arguments, count);
    written = psx_format_arguments_bounded(xport_host_ref(tmp), sizeof(tmp), xport_host_ref((void *)result_text[format]), xport_host_ref((void *)text_format_defaults), result_format_argument, &context);
    XASSERT(written < capacity - offset);
    memcpy(text + offset, tmp, (size_t)written + 1u);
    return written;
}

uint32 game_format_string(uint8 *text, uint32 capacity, RESULT_TEXT_ID format, const uint8 *string)
{
    RESULT_TEXT_ARGUMENT argument;
    argument.string = string;
    return game_format_result(text, capacity, 0, format, &argument, 1);
}
