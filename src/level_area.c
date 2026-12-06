#include <stdlib.h>
#include "level_area.h"
#include "game_error.h"
#include "xport_trace.h"

static LEVEL_AREA area_head, area_tail;

void level_areas_reset(void)
{
    area_head.next = &area_tail;
    area_head.prev = NULL;
    area_tail.next = NULL;
    area_tail.prev = &area_head;
}

void level_areas_release(void)
{
    LEVEL_AREA *area, *next;
    while (area_tail.prev != &area_head)
    {
        area = area_head.next;
        next = area->next;
        next->prev = &area_head;
        area_head.next = next;
        free(area);
    }
}

void level_area_load(const uint8 *src, uint32 bytes)
{
    uint16 words[7];
    uint32 i;
    LEVEL_AREA *area, *prev;
    FUNCTION_MARKER(0x0000063C, "LOAD.DLL");
    if (bytes < sizeof(words))
        game_fatal("Invalid level area record");
    area = malloc(sizeof(*area));
    if (area == NULL)
        game_fatal("Cannot allocate level area");
    for (i = 0; i < 7; ++i)
        words[i] = ((uint16)src[i * 2] << 8) | src[i * 2 + 1];
    area->rect.x = words[0];
    area->rect.y = words[1];
    area->rect.w = words[2] - words[0] + 1u;
    area->rect.h = words[3] - words[1] + 1u;
    area->code = words[5];
    area->id = words[6];
    prev = area_tail.prev;
    area_tail.prev = area;
    prev->next = area;
    area->prev = prev;
    area->next = &area_tail;
}

LEVEL_AREA *level_area_find(sint32 id)
{
    LEVEL_AREA *node = area_head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FD9C, "SLUS_005.10");
    while (next != NULL)
    {
        if (node->id == id)
            return node;
        node = next;
        next = node->next;
    }
    return NULL;
}

LEVEL_AREA *level_area_at(uint32 x, uint32 z)
{
    LEVEL_AREA *node = area_head.next, *next = node->next;
    FUNCTION_MARKER(0x8001FD08, "SLUS_005.10");
    x >>= 16;
    z >>= 16;
    while (next != NULL)
    {
        uint32 left = node->rect.x;
        if (x >= left)
        {
            uint32 top = node->rect.y;
            if (z >= top)
            {
                uint32 width = node->rect.w;
                if (x <= left + width)
                {
                    uint32 height = node->rect.h;
                    if (z <= top + height)
                        return node;
                }
            }
        }
        node = next;
        next = node->next;
    }
    return NULL;
}
