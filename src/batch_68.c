#include "batch.h"
#include <string.h>

static uint32 emit_matrix_effect(uint32 matrix, const MATRIX *host_matrix, uint32 kind)
{
    return host_matrix != NULL ? v8_native_3FD24(host_matrix->t, kind) : sub_8003FD24(matrix + 20, kind);
}

static uint32 emit_timed_matrix_effect(uint32 matrix, const MATRIX *host_matrix, uint16 kind, sint32 duration)
{
    return host_matrix != NULL ? v8_native_3FDCC(host_matrix->t, kind, duration) : sub_8003FDCC(matrix + 20, kind, duration);
}

static void copy_effect_input(uint32 destination, uint32 matrix, const MATRIX *host_matrix)
{
    uint32 offset, a, b, c, d;
    const uint8 *bytes = (const uint8 *)host_matrix;
    for (offset = 0; offset < 32; offset += 16)
    {
        if (host_matrix != NULL)
        {
            memcpy(&a, bytes + offset, sizeof(a));
            memcpy(&b, bytes + offset + 4, sizeof(b));
            memcpy(&c, bytes + offset + 8, sizeof(c));
            memcpy(&d, bytes + offset + 12, sizeof(d));
        }
        else
        {
            a = r_u32(matrix + offset);
            b = r_u32(matrix + offset + 4);
            c = r_u32(matrix + offset + 8);
            d = r_u32(matrix + offset + 12);
        }
        w_u32(destination + offset, a);
        w_u32(destination + offset + 4, b);
        w_u32(destination + offset + 8, c);
        w_u32(destination + offset + 12, d);
    }
}

static uint32 emit_descriptor_effect(uint32 resource, uint32 index, uint32 matrix, const MATRIX *host_matrix)
{
    uint32 record, code, group, object, flags, kind, table, bank, sample, voice, child;
    index &= 0xFFFF;
    record = r_u32(resource) + index * 28 + 28;
    code = r_u16(record);
    group = code >> 12;
    if (group == 8)
    {
        if (((code + 0x7C00) & 0xFFFF) < 11)
        {
            code = r_u16(record);
            kind = r_u16(0x8005ECE4 + ((code - 0x8400) << 1));
            emit_matrix_effect(matrix, host_matrix, kind);
        }
        else if (code == 0x8500 || code == 0x8501)
        {
            kind = code == 0x8500 ? 7 : 11;
            if (host_matrix != NULL)
                object = v8_native_40C40_host(r_u32(0x800737D8), kind, host_matrix, 0x80065864, 8);
            else
                object = sub_80040C40(r_u32(0x800737D8), kind, matrix, 0x80065864, 8);
            sub_800202F4(object);
        }
        else if (code == 0x8600)
            emit_matrix_effect(matrix, host_matrix, 36);
        else if (code == 0x8601)
            emit_matrix_effect(matrix, host_matrix, 37);
        else if (code == 0x8602)
            emit_matrix_effect(matrix, host_matrix, 38);
        else if (code == 0x8700)
        {
            object = emit_timed_matrix_effect(matrix, host_matrix, 39, 100);
            flags = r_u32(object);
            w_u32(object, flags | 16);
            emit_matrix_effect(matrix, host_matrix, 0);
        }
        else
        {
            code = r_u16(record);
            if (code == 0x8701)
            {
                emit_timed_matrix_effect(matrix, host_matrix, 46, 100);
                emit_matrix_effect(matrix, host_matrix, 12);
            }
            else if (code == 0x8702)
            {
                object = emit_timed_matrix_effect(matrix, host_matrix, 41, 200);
                flags = r_u32(object);
                w_u32(object, flags | 16);
            }
            else if (code == 0x8703)
                emit_timed_matrix_effect(matrix, host_matrix, 48, 200);
            else if (((code + 0x7800) & 0xFFFF) < 8)
            {
                code = r_u16(record);
                kind = r_u32(0x8005ECF8 + ((code - 0x8800) << 2));
                if (host_matrix != NULL)
                    v8_native_3FEA8_host(host_matrix->t, kind);
                else
                    sub_8003FEA8(matrix + 20, kind);
            }
        }
    }
    else if (group == 9)
    {
        voice = sub_8004410C();
        code = r_u16(record);
        table = r_u32(0x8005ED14 + ((code >> 6) & 0x3C));
        bank = r_u32(0x800658FC);
        sample = r_u8(table + (code & 255));
        if (host_matrix != NULL)
            play_positional_sound_host(voice, bank, sample, host_matrix->t);
        else
            sub_8004483C(voice, bank, sample, matrix + 20);
    }
    else if (group == 14)
    {
        w_u16(record, code & 0xFFF);
        object = sub_8001AC44(resource, index, 128, 0);
        code = r_u16(record);
        w_u16(record, code | 0xE000);
        flags = r_u32(object);
        w_u8(object + 4, 1);
        w_u32(object + 100, 0x8003ED38);
        w_u32(object, flags | 0x10080);
        copy_effect_input(object + 16, matrix, host_matrix);
        w_u16(object + 66, 12);
        sub_8001DC1C(object);
        sub_800202F4(object);
    }
    child = r_u16(record + 26);
    if (child == 0xFFFF)
        return 0xFFFF;
    return host_matrix != NULL ? v8_native_3F4A0_host(resource, child, host_matrix, 0) : sub_8003F4A0(resource, child, matrix, 0);
}

uint32 sub_8003F0B4(uint32 resource, uint32 index, uint32 matrix)
{
    FUNCTION_MARKER(0x8003F0B4, "SLUS_005.10");
    return emit_descriptor_effect(resource, index, matrix, NULL);
}

uint32 v8_native_3F0B4_host(uint32 resource, uint32 index, const MATRIX *matrix)
{
    return emit_descriptor_effect(resource, index, 0, matrix);
}
