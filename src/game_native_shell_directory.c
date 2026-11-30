#include "game_diagnostics.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void directory_pending(const char *name)
{
    V8_DEBUG_FPRINTF(stderr, "V8: Shell directory TODO %s\n", name);
    abort();
}

uint32 v8_native_bios_allocate_file(void)
{
    uint32 descriptor;
    for (descriptor = 0x8648u; descriptor < 0x8908u; descriptor += 44u)
        if (r_u32(descriptor) == 0u) return descriptor;
    directory_pending("3060 exhausted descriptor diagnostic 2FC8");
    return 0u;
}

static uint32 directory_find_device(const char *name)
{
    uint32 node = 0x6EE0u, count = r_u32(0x7200u), pointer;
    if (count != 0u)
    {
        do
        {
            pointer = r_u32(node);
            if (pointer != 0u && strcmp((const char *)xport_guest_cptr(pointer, 1u), name) == 0)
                return node;
            node += 80u;
            count = r_u32(0x7200u);
        } while (node < 0x6EE0u + count * 80u);
    }
    w_u32(0x890Cu, 0u);
    directory_pending("3108 missing device diagnostics and 3DAC error handler");
    return 0u;
}

static sint32 directory_uppercase(sint32 character)
{
    uint32 byte = (uint32)character & 0xFFu;
    if ((r_u8(0xBFC0DDB1u + byte) & 2u) != 0u)
        return (sint8)(byte - 0x20u);
    return (sint8)character;
}

const char *v8_native_bios_parse_host_path(const char *path, uint32 *device, uint32 *unit)
{
    char name[36];
    uint32 length = 0u, number_start, position;
    const char *tail;
    while ((sint8)*path == 0x20) ++path;
    *unit = 0u;
    tail = path;
    while (*tail != ':' && *tail != 0)
    {
        name[length++] = *tail;
        ++tail;
    }
    name[length] = 0;
    if (*tail != 0)
    {
        if (length == 0u)
            directory_pending("31E8 empty device prefix original frame alias");
        ++tail;
        number_start = length;
        while (number_start != 0u &&
            (r_u8(0x73D1u + (uint8)name[number_start - 1u]) & 0x44u) != 0u)
            --number_start;
        if (number_start == 0u)
            directory_pending("31E8 all-number prefix original frame alias");
        for (position = number_start; name[position] != 0; ++position)
        {
            sint32 uppercase = directory_uppercase((sint8)name[position]);
            uint32 base = (r_u8(0x73D1u + (uint8)name[position]) & 4u) != 0u ? 0x30u : 0x37u;
            *unit = (*unit << 4) + (uint32)uppercase - base;
        }
        name[number_start] = 0;
    }
    *device = directory_find_device(name);
    return *device != 0u ? tail : NULL;
}

uint32 v8_native_bios_parse_path(uint32 path, uint32 *device, uint32 *unit)
{
    const char *host = (const char *)xport_guest_cptr(path, 1u);
    const char *tail = v8_native_bios_parse_host_path(host, device, unit);
    return tail != NULL ? path + (uint32)(tail - host) : 0xFFFFFFFFu;
}
