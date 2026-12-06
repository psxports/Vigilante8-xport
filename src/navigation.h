#ifndef NAVIGATION_H
#define NAVIGATION_H

#include "psx.h"
#include "object.h"

typedef struct NAV_PATH_POINT
{
    sint16 x, z;
} NAV_PATH_POINT;

typedef struct NAV_PATH_STATE
{
    sint16 status;
    uint16 idx;
    NAV_PATH_POINT *points;
    sint32 target_x, target_z;
} NAV_PATH_STATE;

typedef uint8 NAV_PATH_POINT_LAYOUT_CHECK[sizeof(NAV_PATH_POINT) == sizeof(uint32) && offsetof(NAV_PATH_POINT, z) == sizeof(sint16) ? 1 : -1];

typedef struct NAV_MAP_RECORD NAV_MAP_RECORD;

void navigation_reset(void);
void navigation_load_map(const uint8 *src, uint32 bytes);
void navigation_release_map(void);
uint32 navigation_cell_flags(uint32 x, uint32 z);
uint32 navigation_fill_area(const PSX_RECT *rect, uint32 flags);
NAV_PATH_POINT *navigation_find_path(const sint32 *src, const sint32 *target, uint32 range, uint32 flags);
uint32 navigation_set_path(NAV_PATH_STATE *state, NAV_PATH_POINT *path);
void navigation_repath(NAV_PATH_STATE *state, const sint32 *src, const sint32 *target, uint32 range, uint32 flags);
void navigation_release_path(NAV_PATH_STATE *state);
uint32 navigation_local_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 distance);
uint32 navigation_world_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 step);

#endif
