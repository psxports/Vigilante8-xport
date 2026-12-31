#ifndef NAVIGATION_H
#define NAVIGATION_H

#include "psx.h"
#include "object.h"

typedef struct NAV_PATH_POINT
{
    sint16 x, z;
} NAV_PATH_POINT;

enum
{
    NAV_PATH_LIMIT = 1025
};

typedef struct NAV_PATH
{
    NAV_PATH_POINT *points;
    uint32 count;
} NAV_PATH;

typedef struct NAV_PATH_STATE
{
    sint16 status;
    uint16 idx;
    NAV_PATH_POINT *points;
    uint32 count;
    sint32 target_x, target_z;
} NAV_PATH_STATE;

typedef uint8 NAV_PATH_POINT_LAYOUT_CHECK[sizeof(NAV_PATH_POINT) == sizeof(uint32) && offsetof(NAV_PATH_POINT, z) == sizeof(sint16) ? 1 : -1];

typedef struct NAV_MAP_RECORD
{
    uint16 parent_delta;
    uint16 entry[4];
} NAV_MAP_RECORD;

#if USE_NET
typedef struct NAV_MAP_VIEW
{
    NAV_MAP_RECORD *records;
    uint32 count;
} NAV_MAP_VIEW;

NAV_MAP_VIEW navigation_map_view(void);
#endif

void navigation_reset(void);
void navigation_load_map(const uint8 *src, uint32 bytes);
void navigation_release_map(void);
uint32 navigation_cell_flags(uint32 x, uint32 z);
uint32 navigation_fill_area(const PSX_RECT *rect, uint32 flags);
NAV_PATH navigation_find_path(const sint32 *src, const sint32 *target);
uint32 navigation_set_path(NAV_PATH_STATE *state, NAV_PATH path);
void navigation_repath(NAV_PATH_STATE *state, const sint32 *src, const sint32 *target);
void navigation_release_path(NAV_PATH_STATE *state);
uint32 navigation_local_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 distance);
uint32 navigation_world_heading(const OBJECT *object, NAV_PATH_STATE *state, uint32 step);

#endif
