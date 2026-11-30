#include "batch.h"
#include <stddef.h>
#include <string.h>
#include <stdlib.h>

static void copy_effect_matrix(uint32 destination, const MATRIX *matrix)
{
    const uint8 *bytes = (const uint8 *)matrix;
    uint32 a, b, c, d;
    memcpy(&a, bytes, sizeof(a));
    memcpy(&b, bytes + 4, sizeof(b));
    memcpy(&c, bytes + 8, sizeof(c));
    memcpy(&d, bytes + 12, sizeof(d));
    w_u32(destination, a);
    w_u32(destination + 4, b);
    w_u32(destination + 8, c);
    w_u32(destination + 12, d);
    memcpy(&a, bytes + 16, sizeof(a));
    memcpy(&b, bytes + 20, sizeof(b));
    memcpy(&c, bytes + 24, sizeof(c));
    memcpy(&d, bytes + 28, sizeof(d));
    w_u32(destination + 16, a);
    w_u32(destination + 20, b);
    w_u32(destination + 24, c);
    w_u32(destination + 28, d);
}

static uint32 create_effect_chain(uint32 resource, uint32 index, uint32 guest_matrix, const MATRIX *host_matrix, uint32 mode)
{
    MATRIX composed;
    uint32 head = 0;
    uint32 record, type, category, target, object, flags, auxiliary, lifetime, component, value;
    sint32 bound;
    index &= 0xFFFF;
    while (index != 0xFFFF) {
        record = r_u32(resource) + index * 28 + 28;
        memset((uint8 *)&composed + sizeof(composed.m), 0, offsetof(MATRIX, t) - sizeof(composed.m));
        sub_8001B07C(&composed, record);
        CompMatrixLV(host_matrix != NULL ? (MATRIX *)host_matrix : (MATRIX *)psx_addr(guest_matrix, sizeof(MATRIX)), &composed, &composed);
        type = r_u16(record);
        if (type == 0x8502) {
            if (mode != 0) {
                if (host_matrix != NULL)
                    object = v8_native_40A80_host(r_u32(0x800737D8), 18, host_matrix->t);
                else
                    object = sub_80040A80(r_u32(0x800737D8), 18, guest_matrix + 20);
                flags = r_u32(object);
                w_u32(object, flags | 0x20000);
                sub_80020744(object);
                sub_800207C4(object);
                sub_80020890(object, 480);
                if (head != 0) {
                    w_u32(object + 52, head);
                    w_u32(head + 60, object);
                }
                head = object;
            }
            goto next_record;
        }
        if (type == 0xFFFF && mode != 0)
            goto clone_record;
        type = r_u16(record);
        category = type >> 12;
        if (category >= 15)
            goto next_record;
        target = r_u32(0x80010B58 + category * 4);
        switch (target) {
        case 0x8003F5E4:
            if (mode != 0 && r_u16(record + 22) != 0xAAAA)
                goto clone_record;
            object = sub_8001AAA8(resource, record, 148);
            goto random_angles;
        case 0x8003F63C:
            type = r_u16(record);
            w_u16(record, type & 0xFFF);
            object = sub_8001AAA8(resource, record, 148);
            type = r_u16(record);
            lifetime = r_u16(record + 22);
            w_u16(record, type | 0xD000);
            if (lifetime != 0)
                goto random_angles;
            w_u16(object + 128, 0);
            w_u16(object + 130, 0);
            w_u16(object + 132, 0);
            goto finish_debris;
        case 0x8003F7BC:
            lifetime = r_u16(record + 22);
            if (lifetime == 0xAAAA || lifetime == 0) {
                v8_native_3F0B4_host(resource, index, &composed);
            }
            else {
                object = sub_8001D470(128);
                copy_effect_matrix(object + 16, &composed);
                w_u32(object + 88, resource);
                w_u16(object + 10, index);
                w_u32(object + 100, 0x8003F45C);
                lifetime = r_u16(record + 22);
                w_u16(object + 12, lifetime);
                lifetime = r_u16(record + 22);
                sub_80020890(object, lifetime);
            }
            goto next_record;
        case 0x8003F85C:
            goto next_record;
        default:
            abort();
        }
clone_record:
        object = sub_8001AC44(resource, index, 128, 8);
        w_u32(object + 100, 0x8003E868);
        if (head != 0) {
            w_u32(object + 52, head);
            w_u32(head + 60, object);
        }
        head = object;
        goto next_record;
random_angles:
        w_u16(object + 128, sub_80017160() & 255);
        w_u16(object + 130, sub_80017160() & 255);
        w_u16(object + 132, sub_80017160() & 255);
finish_debris:
        flags = r_u32(object);
        auxiliary = r_u32(object + 92);
        w_u8(object + 4, 1);
        w_u32(object, flags | 0x180);
        if (auxiliary == 0)
            w_u32(object, flags | 0x1A0);
        flags = r_u32(object);
        w_u32(object + 100, (flags & 16) != 0 ? 0x8003E8A0 : 0x8003EAB0);
        for (component = 0; component < 3; ++component) {
            value = r_u32(record + 4 + component * 4) << 8;
            w_u32(object + 136 + component * 4, (sint32)value >> 12);
        }
        if (host_matrix != NULL)
            v8_native_43358_matrix(host_matrix, object + 136, object + 136);
        else
            sub_80043358(guest_matrix, object + 136, object + 136);
        copy_effect_matrix(object + 16, &composed);
        sub_8001DC1C(object);
        bound = r_s32(object + 84);
        w_u8(object + 135, bound < 10240 ? 3 : bound < 30720 ? 2 : 1);
        sub_800202F4(object);
next_record:
        index = r_u16(record + 24);
    }
    return head;
}

uint32 sub_8003F4A0(uint32 resource, uint32 index, uint32 matrix, uint32 mode)
{
    FUNCTION_MARKER(0x8003F4A0, "SLUS_005.10");
    return create_effect_chain(resource, index, matrix, NULL, mode);
}

uint32 v8_native_3F4A0_host(uint32 resource, uint32 index, const MATRIX *matrix, uint32 mode)
{
    return create_effect_chain(resource, index, 0, matrix, mode);
}
