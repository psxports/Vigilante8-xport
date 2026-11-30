#include "batch.h"
#include <string.h>

static uint32 count_object(uint32 node, uint32 guest_counts, uint32 *host_counts)
{
    uint32 object = r_u32(node + 8);
    uint32 count;
    sint32 kind;
    if (r_u8(object + 4) != 0)
        return 0;
    kind = r_s16(object + 6);
    if (kind < r_s16(0x800659F4))
        return 0;
    if (r_s16(0x80065AE0) < kind)
        return 0;
    count = host_counts != NULL ? host_counts[0] : r_u32(guest_counts);
    if (host_counts != NULL)
        host_counts[0] = count + 1;
    else
        w_u32(guest_counts, count + 1);
    if (sub_8003FBC8(object) == 0) {
        count = host_counts != NULL ? host_counts[1] : r_u32(guest_counts + 4);
        if (host_counts != NULL)
            host_counts[1] = count + 1;
        else
            w_u32(guest_counts + 4, count + 1);
    }
    return 0;
}

uint32 sub_80022044(uint32 node, uint32 counts)
{
    FUNCTION_MARKER(0x80022044, "SLUS_005.10");
    return count_object(node, counts, NULL);
}

static uint32 visit_list(uint32 list, uint32 callback, uint32 value, uint32 incoming_v0, uint32 *host_counts)
{
    uint32 node = r_u32(list);
    uint32 next = r_u32(node);
    uint32 result = incoming_v0;
    while (next != 0) {
        if (host_counts != NULL)
            result = count_object(node, 0, host_counts);
        else if (callback == 0x80022044)
            result = sub_80022044(node, value);
        else
            result = psx_dispatch_guest_call(callback, 2, node, value, 0);
        if (result != 0)
            break;
        node = next;
        next = r_u32(next);
    }
    return result;
}

uint32 sub_800200B8(uint32 list, uint32 callback, uint32 value, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x800200B8, "SLUS_005.10");
    return visit_list(list, callback, value, incoming_v0, NULL);
}

uint32 v8_native_200B8_count(uint32 list, uint32 *counts, uint32 incoming_v0)
{
    return visit_list(list, 0x80022044, 0, incoming_v0, counts);
}

uint32 sub_800220D4(void)
{
    uint32 counts[2];
    FUNCTION_MARKER(0x800220D4, "SLUS_005.10");
    memset(counts, 0, sizeof(counts));
    v8_native_2123C_count(r_u32(0x80065A00), counts);
    return (sint32)(counts[1] << 1) >= (sint32)counts[0];
}
