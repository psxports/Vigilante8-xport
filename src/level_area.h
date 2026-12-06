#ifndef LEVEL_AREA_H
#define LEVEL_AREA_H
#include "psx.h"

typedef struct LEVEL_AREA
{
    struct LEVEL_AREA *next, *prev;
    uint16 code;
    sint16 id;
    PSX_RECT rect;
} LEVEL_AREA;

void level_areas_reset(void);
void level_areas_release(void);
void level_area_load(const uint8 *src, uint32 bytes);
LEVEL_AREA *level_area_find(sint32 id);
LEVEL_AREA *level_area_at(uint32 x, uint32 z);

#endif
