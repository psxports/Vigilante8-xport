#include "batch.h"
#include "game_diagnostics.h"
#include "psx_press.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_80106234(sint32 mode)
{
    FUNCTION_MARKER(0x00006234, "LOAD.DLL");
    if (mode == 0)
        ResetCallback();
    return sub_801064F4(mode);
}

uint32 sub_80106414(uint32 output, uint32 words)
{
    FUNCTION_MARKER(0x00006414, "LOAD.DLL");
    DecDCTout(psx_addr(output, (size_t)(words & ~31) * 4), words);
    return 0x1F801098;
}

uint32 sub_80106434(sint32 mode)
{
    FUNCTION_MARKER(0x00006434, "LOAD.DLL");
    if (mode != 0)
        return (sub_80106828() >> 29) & 1;
    return DecDCTinSync(0);
}

uint32 sub_80106470(sint32 mode)
{
    FUNCTION_MARKER(0x00006470, "LOAD.DLL");
    if (mode != 0)
        return (sub_80106828() >> 24) & 1;
    return DecDCToutSync(0);
}

PsxInterruptCallback sub_801064AC(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x000064AC, "LOAD.DLL");
    return DMACallback(0, callback);
}

PsxInterruptCallback sub_801064D0(PsxInterruptCallback callback)
{
    FUNCTION_MARKER(0x000064D0, "LOAD.DLL");
    return DMACallback(1, callback);
}

uint32 sub_801064F4(sint32 mode)
{
    FUNCTION_MARKER(0x000064F4, "LOAD.DLL");
    if (mode == 0) {
        DecDCTReset(0);
        return 0x1F801088;
    }
    if (mode == 1) {
        DecDCTReset(1);
        return 0x60000000;
    }
    {
        char message[64];
        sint32 count = snprintf(message, sizeof(message),
            "MDEC_rest:bad option(%d)\n", mode);
        V8_DEBUG_FPRINTF(stderr, "%s", message);
        return count;
    }
}

uint32 sub_80106828(void)
{
    FUNCTION_MARKER(0x00006828, "LOAD.DLL");
    return mdec_psyq_status();
}

uint32 sub_80106840(uint32 label)
{
    uint32 length = 0;
    FUNCTION_MARKER(0x00006840, "LOAD.DLL");
    while (r_u8(label + length) != 0)
        ++length;
#ifndef NDEBUG
    {
        const char *text = psx_addr(label, (size_t)length + 1);
        V8_DEBUG_FPRINTF(stderr, "%s timeout:\n", text);
    }
#endif
    DecDCTReset(1);
    return 0;
}

uint32 sub_801068C4(sint32 size)
{
    sint32 previous;
    FUNCTION_MARKER(0x000068C4, "LOAD.DLL");
    if (size == (sint32)0x80000000)
        abort();
    previous = DecDCTvlcSize2(size);
    return previous == -1 ? 0xFFFFFF : previous;
}

uint32 sub_801068F4(uint32 source, uint32 destination, uint32 table)
{
    size_t source_bytes, destination_bytes;
    uint32 *source_words = NULL;
    uint32 *destination_words = NULL;
    FUNCTION_MARKER(0x000068F4, "LOAD.DLL");
    if (source != 0) {
        source_words = psx_addr_available(source, &source_bytes);
        if (source_words == NULL || source_bytes < 12)
            abort();
        destination_words = psx_addr_available(destination, &destination_bytes);
        if (destination_words == NULL || destination_bytes < 4)
            abort();
    }
    return DecDCTvlc2(source_words, destination_words, psx_addr(table, 69632));
}
