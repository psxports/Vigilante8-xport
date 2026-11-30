#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>

uint32 sub_80031FA0(uint32 weapon, uint32 mode, uint32 value)
{
    uint32 target, owner, projectile, count, action, flags, position;
    sint32 local[3], angle;
    FUNCTION_MARKER(0x80031FA0, "SLUS_005.10");
    if (mode >= 15)
        return 0;
    target = r_u32(0x80010600 + mode * 4);
    switch (target)
    {
        case 0x80031FD8:
            (void)sub_8003C538(weapon, value);
            return 0;
        case 0x80031FEC:
            return 1;
        case 0x80031FF4:
            (void)sub_80031DFC(weapon, value, 5);
            count = (r_u16(weapon + 12) - 1) & 0xFFFF;
            w_u16(weapon + 12, count);
            if (count == 0)
                sub_8002CB7C(weapon);
            return 30;
        case 0x80032030:
            action = value & 0xFFF;
            if (action == 0x422)
            {
                if (r_u16(weapon + 12) < 2)
                    return 0xFFFFFFFF;
                owner = sub_8001D5A0(weapon);
                projectile = sub_80031DFC(weapon, owner, 20);
                flags = r_u32(projectile);
                w_u32(projectile, flags | 0x10000);
                count = (r_u16(weapon + 12) - 2) & 0xFFFF;
                w_u16(weapon + 12, count);
                if (count == 0)
                    sub_8002CB7C(weapon);
                return 120;
            }
            if (action != 0x424)
                return 0;
            if (r_u16(weapon + 12) < 2)
                return 0xFFFFFFFF;
            w_u16(weapon + 14, 5);
            goto burst;
        case 0x800320CC:
        burst:
            owner = sub_8001D5A0(weapon);
            projectile = sub_80031DFC(weapon, owner, 5);
            flags = r_u32(projectile);
            w_u32(projectile, flags | 0x1000000);
            count = (r_u16(weapon + 12) - 1) & 0xFFFF;
            w_u16(weapon + 12, count);
            if (count == 0)
            {
                sub_8002CB7C(weapon);
                return 120;
            }
            count = (r_u16(weapon + 14) - 1) & 0xFFFF;
            w_u16(weapon + 14, count);
            if (count != 0)
                (void)sub_80020890(weapon, 8);
            return 120;
        case 0x8003213C:
            return 0x8011;
        case 0x80032144:
            position = r_u32(value + 228) + 36;
            inverse_transform_host_point(value + 16, (const sint32 *)psx_addr(position, 12), local);
            if (local[2] > 0x1F3FFF)
                return 0;
            angle = (sint32)((uint32)ratan2(local[0], local[2]) << 20) >> 20;
            if (angle < 0)
                angle = -angle;
            return angle < 113;
        case 0x8003219C:
            w_u16(weapon + 12, 10);
            w_u8(weapon + 8, 1);
            return 0;
        case 0x800321AC:
            return 0;
        default:
            /* TODO Prove the domain of modified jump-table targets */
            V8_DEBUG_FPRINTF(stderr, "Unresolved31FA0 target %08X\n", target);
            abort();
    }
}

static sint32 matrix_pitch(sint32 y, sint32 z)
{
    sint32 angle = ratan2(y, z);
    return (sint16)(0 - (uint32)angle);
}

static sint32 matrix_yaw(sint32 x, sint32 z)
{
    return (sint16)ratan2(x, z);
}

sint32 sub_80016C54(uint32 matrix)
{
    sint32 y, z;
    FUNCTION_MARKER(0x80016C54, "SLUS_005.10");
    y = r_s16(matrix + 10);
    z = r_s16(matrix + 16);
    return matrix_pitch(y, z);
}

sint32 sub_80016C88(uint32 matrix)
{
    sint32 x, z;
    FUNCTION_MARKER(0x80016C88, "SLUS_005.10");
    x = r_s16(matrix + 4);
    z = r_s16(matrix + 16);
    return matrix_yaw(x, z);
}

sint32 v8_native_16C54_host(const MATRIX *matrix)
{
    return matrix_pitch(matrix->m[1][2], matrix->m[2][2]);
}

sint32 v8_native_16C88_host(const MATRIX *matrix)
{
    return matrix_yaw(matrix->m[0][2], matrix->m[2][2]);
}

void sub_80043974(uint32 matrix)
{
    MATRIX *input;
    FUNCTION_MARKER(0x80043974, "SLUS_005.10");
    input = (MATRIX *)psx_addr(matrix, 32);
    SetRotMatrix(input);
    SetTransMatrix(input);
}

uint32 sub_80024D30(uint32 source, uint32 target, uint32 range, uint32 flags, uint32 return_address)
{
    uint32 result, restored_ra;
    FUNCTION_MARKER(0x80024D30, "SLUS_005.10");
    w_u32(0x1F8003F0, return_address);
    /* caller SP bookkeeping at 1F8003F4 has an explicit native ABI scope */
    result = sub_80024D54(source, target, range, flags);
    restored_ra = r_u32(0x1F8003F0);
    if (restored_ra != return_address)
    {
        V8_DEBUG_FPRINTF(stderr, "Changed path return RA=%08X expected=%08X\n", restored_ra, return_address);
        abort();
    }
    return result;
}
