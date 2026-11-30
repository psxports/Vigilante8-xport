#include "batch.h"

uint32 sub_80018E28(uint32 source)
{
    uint32 tail, tag, bytes, allocation, cursor, end, word, next;

    FUNCTION_MARKER(0x80018E28, "SLUS_005.10");
    tail = r_u32(source);
    tag = r_u8(tail + 3);
    bytes = tail - 4 - source + ((tag + 1) << 2);
    allocation = sub_800116F4(bytes + 4);
    cursor = allocation + 4;
    (void)sub_80044C44(cursor, source + 4, bytes);
    tail = r_u32(source);
    end = allocation + tail - source;
    w_u32(allocation, end);
    if (cursor != end) {
        do {
            word = r_u32(cursor);
            tag = r_u8(cursor + 3);
            next = cursor + ((tag + 1) << 2);
            w_u32(cursor, (word & 0xFF000000) | (next & 0xFFFFFF));
            end = r_u32(allocation);
            cursor = next;
        } while (cursor != end);
    }
    return allocation;
}

uint32 sub_80018EFC(uint32 source)
{
    uint32 descriptor, copy;

    FUNCTION_MARKER(0x80018EFC, "SLUS_005.10");
    descriptor = sub_800116F4(8);
    w_u32(descriptor, source);
    copy = sub_80018E28(source);
    w_u32(descriptor + 4, copy);
    return descriptor;
}

void sub_80018F3C(uint32 descriptor)
{
    uint32 allocation;

    FUNCTION_MARKER(0x80018F3C, "SLUS_005.10");
    allocation = r_u32(descriptor);
    sub_80045088(allocation);
    allocation = r_u32(descriptor + 4);
    sub_80045088(allocation);
    sub_80045088(descriptor);
}
