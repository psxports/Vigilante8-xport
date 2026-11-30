#include "batch.h"
#include "game_diagnostics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void append_result_text(uint8 *text, uint32 capacity, uint32 source)
{
    uint32 offset = (uint32)strlen((const char *)text), index;

    if (offset < capacity) {
        for (index = 0; index < capacity - offset; ++index)
            if (r_u8(source + index) == 0) {
                strcat((char *)text, (const char *)psx_addr(source, (size_t)index + 1));
                return;
            }
    }
    V8_DEBUG_FPRINTF(stderr, "Result suffix exceeds original local frame\n");
    abort();
}

static void append_result_scores(uint8 *text, uint32 capacity, uint32 format)
{
    uint32 offset, words[2];

    offset = (uint32)strlen((const char *)text);
    words[0] = r_u32(0x80065978);
    words[1] = r_u32(0x8006597C);
    (void)v8_format_result_buffer(text, capacity, offset, format, words, 2);
}

uint32 sub_8001392C(uint32 font)
{
    uint8 text[256];
    uint32 mode, target, win, record, other, first, second, offset, words[1];
    uint32 counter, score, phase, health, source, index;

    FUNCTION_MARKER(0x8001392C, "SLUS_005.10");
    mode = (uint32)r_s8(0x80065319);
    if (mode >= 5) {
        V8_DEBUG_FPRINTF(stderr, "Unsupported uninitialized result mode %08X\n", mode);
        abort();
    }
    target = r_u32(0x800102F8 + mode * 4);
    switch (target) {
    case 0x8001396C:
        win = r_u32(0x80065328);
        if (win != 0) {
            (void)v8_format_result_buffer(text, sizeof(text), 0, 0x800100FC, NULL, 0);
            record = r_u32(0x80065AD4);
            (void)v8_native_136C4_host(text, sizeof(text), record);
            if (r_u32(0x80065924) != 0 && r_u8(0x80065920) < 32) {
                offset = (uint32)strlen((const char *)text);
                index = r_u8(0x80065920);
                words[0] = r_u32(0x800567EC + index * 8);
                (void)v8_format_result_buffer(text, sizeof(text), offset, 0x80010110, words, 1);
            }
            append_result_text(text, sizeof(text), 0x80010124);
            offset = (uint32)strlen((const char *)text);
            source = 0x80065C08 + r_u32(0x80065924) * 14;
            if (offset > sizeof(text) - 15) {
                V8_DEBUG_FPRINTF(stderr, "Result passcode exceeds original local frame\n");
                abort();
            }
            for (index = 0; index < 14; ++index)
                text[offset + index] = (uint8)(r_u8(source + index) + 65);
            text[offset + 14] = 0;
        } else {
            (void)v8_format_result_buffer(text, sizeof(text), 0, 0x8001013C, NULL, 0);
        }
        append_result_text(text, sizeof(text), 0x800655C8);
        goto build_packets;

    case 0x80013A84:
        win = r_u32(0x80065328);
        counter = 0x80065978 + (win == 0 ? 4 : 0);
        score = r_u32(counter);
        w_u32(counter, score + 1);
        if (win != 0) {
            (void)v8_format_result_buffer(text, sizeof(text), 0, 0x80010168, NULL, 0);
            record = r_u32(0x80065AD4);
            (void)v8_native_136C4_host(text, sizeof(text), record);
        } else {
            (void)v8_format_result_buffer(text, sizeof(text), 0, 0x8001013C, NULL, 0);
        }
        append_result_scores(text, sizeof(text), 0x8001017C);
        break;

    case 0x80013B08:
        record = r_u32(0x80065AD4);
        health = r_u16(record + 12);
        counter = 0x80065978 + (health == 0 ? 4 : 0);
        score = r_u32(counter);
        phase = r_u8(0x80065980);
        w_u32(counter, score + 1);
        health = r_u16(record + 12);
        w_u8(0x80065980, phase + 1);
        words[0] = health != 0 ? 49 : 50;
        (void)v8_format_result_buffer(text, sizeof(text), 0, 0x800101B0, words, 1);
        record = r_u32(0x80065AD4);
        if (r_u16(record + 12) == 0)
            record = r_u32(0x80065AD8);
        (void)v8_native_136C4_host(text, sizeof(text), record);
        append_result_scores(text, sizeof(text), 0x800101C8);
        break;

    case 0x80013BAC:
        win = r_u32(0x80065328);
        counter = 0x80065978 + (win == 0 ? 4 : 0);
        score = r_u32(counter);
        w_u32(counter, score + 1);
        if (win != 0) {
            (void)v8_format_result_buffer(text, sizeof(text), 0, 0x80010200, NULL, 0);
            record = r_u32(0x80065AD4);
            other = r_u32(0x80065AD8);
            first = r_u8(record + 186);
            second = r_u8(other + 186);
            w_u8(record + 186, first + second);
            record = r_u32(0x80065AD4);
            other = r_u32(0x80065AD8);
            first = r_u8(record + 187);
            second = r_u8(other + 187);
            w_u8(record + 187, first + second);
            record = r_u32(0x80065AD4);
            (void)v8_native_136C4_host(text, sizeof(text), record);
        } else {
            (void)v8_format_result_buffer(text, sizeof(text), 0, 0x8001021C, NULL, 0);
        }
        append_result_scores(text, sizeof(text), 0x80010238);
        break;

    default:
        V8_DEBUG_FPRINTF(stderr, "Unsupported modified result dispatch %08X\n", target);
        abort();
    }
    append_result_text(text, sizeof(text), 0x80010274);

build_packets:
    record = v8_native_19458_host(font, text, 64, 64);
    return sub_80018EFC(record);
}
