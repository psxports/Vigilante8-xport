#include "batch.h"

uint32 sub_800166DC(uint32 list)
{
    uint32 root, node, count;
    FUNCTION_MARKER(0x800166DC, "SLUS_005.10");
    root = r_u32(list);
    node = r_u32(root);
    count = 0;
    while (node != 0)
    {
        node = r_u32(node);
        ++count;
    }
    return count;
}

uint32 sub_8001670C(uint32 list)
{
    uint32 end = list + 4;
    FUNCTION_MARKER(0x8001670C, "SLUS_005.10");
    w_u32(list, end);
    w_u32(list + 4, 0);
    w_u32(list + 8, list);
    return end;
}

uint32 sub_80016720(void)
{
    uint32 list;
    FUNCTION_MARKER(0x80016720, "SLUS_005.10");
    list = sub_80045004(12);
    w_u32(list, list + 4);
    w_u32(list + 4, 0);
    w_u32(list + 8, list);
    return list;
}

uint32 sub_80016750(uint32 node, uint32 inserted)
{
    uint32 previous;
    FUNCTION_MARKER(0x80016750, "SLUS_005.10");
    previous = r_u32(node + 4);
    w_u32(previous, inserted);
    w_u32(node + 4, inserted);
    w_u32(inserted, node);
    w_u32(inserted + 4, previous);
    return previous;
}

uint32 sub_8001676C(uint32 node, uint32 inserted)
{
    uint32 next;
    FUNCTION_MARKER(0x8001676C, "SLUS_005.10");
    next = r_u32(node);
    w_u32(next + 4, inserted);
    w_u32(node, inserted);
    w_u32(inserted + 4, node);
    w_u32(inserted, next);
    return next;
}

uint32 sub_80016788(uint32 node)
{
    uint32 previous, next;
    FUNCTION_MARKER(0x80016788, "SLUS_005.10");
    previous = r_u32(node + 4);
    next = r_u32(node);
    w_u32(next + 4, previous);
    w_u32(previous, next);
    return node;
}

uint32 sub_800167A4(uint32 node, uint32 inserted)
{
    uint32 next;
    FUNCTION_MARKER(0x800167A4, "SLUS_005.10");
    next = r_u32(node);
    w_u32(node, inserted);
    w_u32(next + 4, inserted);
    w_u32(inserted, next);
    w_u32(inserted + 4, node);
    return next;
}

uint32 sub_800167BC(uint32 node)
{
    uint32 removed, next;
    FUNCTION_MARKER(0x800167BC, "SLUS_005.10");
    removed = r_u32(node);
    next = r_u32(removed);
    w_u32(next + 4, node);
    w_u32(node, next);
    return removed;
}

uint32 sub_800167D8(uint32 list, uint32 inserted)
{
    uint32 previous;
    FUNCTION_MARKER(0x800167D8, "SLUS_005.10");
    previous = r_u32(list + 8);
    w_u32(list + 8, inserted);
    w_u32(previous, inserted);
    w_u32(inserted + 4, previous);
    w_u32(inserted, list + 4);
    return previous;
}

uint32 sub_800167F4(uint32 list)
{
    uint32 removed, previous;
    FUNCTION_MARKER(0x800167F4, "SLUS_005.10");
    removed = r_u32(list + 8);
    previous = r_u32(removed + 4);
    w_u32(previous, list + 4);
    w_u32(list + 8, previous);
    return removed;
}
