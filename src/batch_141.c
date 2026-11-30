#include "batch.h"

typedef struct V8_DIAGNOSTIC_ARGUMENTS
{
    uint32 words[2];
    uint32 count;
    uint32 index;
} V8_DIAGNOSTIC_ARGUMENTS;

static sint32 v8_diagnostic_argument(void *opaque, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    V8_DIAGNOSTIC_ARGUMENTS *context = opaque;
    uint32 word;
    if (context->index >= context->count)
        return 0;
    word = context->words[context->index++];
    argument->value = word;
    if (kind == PSX_FORMAT_STRING_REFERENCE || kind == PSX_FORMAT_COUNT16_REFERENCE ||
        kind == PSX_FORMAT_COUNT32_REFERENCE)
        argument->reference = xport_guest_ref(word);
    return 1;
}

static void v8_diagnostic_format(uint32 format, uint32 first, uint32 second, uint32 count)
{
    V8_DIAGNOSTIC_ARGUMENTS arguments;
    arguments.words[0] = first;
    arguments.words[1] = second;
    arguments.count = count;
    arguments.index = 0;
    (void)psx_format_arguments(xport_guest_ref(0x8006F5C8), xport_guest_ref(format),
        xport_guest_ref(0x80065214), v8_diagnostic_argument, &arguments);
}

uint32 sub_80015348(uint32 incoming_sp, uint32 incoming_ra)
{
    uint32 frame, result, return_target;
    FUNCTION_MARKER(0x80015348, "SLUS_005.10");
    frame = incoming_sp - 0x218;
    w_u32(frame + 0x210, incoming_ra);
    result = sub_80015288(frame + 0x10);
    return_target = r_u32(frame + 0x210);
    if (return_target != incoming_ra)
        abort();
    return result;
}

uint32 sub_80015338(uint32 argument0, uint32 argument1, uint32 argument2, uint32 argument3,
                    uint32 incoming_sp, uint32 incoming_ra)
{
    FUNCTION_MARKER(0x80015338, "SLUS_005.10");
    w_u32(incoming_sp, argument0);
    w_u32(incoming_sp + 4, argument1);
    w_u32(incoming_sp + 8, argument2);
    w_u32(incoming_sp + 12, argument3);
    return sub_80015348(incoming_sp, incoming_ra);
}

void sub_80015390(uint32 cause, uint32 exception_pc, uint32 bad_address)
{
    uint32 code, index, target, format, argument_count, address, current, word;
    FUNCTION_MARKER(0x80015390, "SLUS_005.10");
    (void)sub_80015164(0);
    code = cause & 0x3C;
    index = code - 0x10;
    target = index < 0x21 ? r_u32(0x8001039C + index * 4) : 0x80015488;
    argument_count = 0;
    switch (target)
    {
    case 0x800153F0:
        format = 0x8001030C;
        argument_count = 1;
        break;
    case 0x80015404:
        format = 0x80010328;
        argument_count = 1;
        break;
    case 0x80015424:
        format = 0x80010344;
        break;
    case 0x80015438:
        format = 0x80065634;
        break;
    case 0x8001544C:
        format = 0x8001035C;
        break;
    case 0x80015460:
        format = 0x80010370;
        break;
    case 0x80015474:
        format = 0x80065644;
        break;
    case 0x80015488:
        format = 0x80010388;
        break;
    default:
        abort();
    }
    v8_diagnostic_format(format, bad_address, 0, argument_count);
    (void)sub_80015288(0x8006F5C8);
    address = exception_pc;
    index = 0;
    do
    {
        current = address;
        word = r_u32(current);
        address += 4;
        ++index;
        v8_diagnostic_format(0x80065650, current, word, 2);
        (void)sub_80015288(0x8006F5C8);
    } while (index < 4);
    for (;;) {
    }
}
