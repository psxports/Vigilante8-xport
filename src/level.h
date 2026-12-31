#ifndef LEVEL_H
#define LEVEL_H

#include "object.h"
#include "psx.h"
#include "xport.h"

typedef struct VEHICLE VEHICLE;

enum PLAYER_SLOT
{
    PLAYER_SLOT_0,
    PLAYER_SLOT_1,
    PLAYER_SLOT_COUNT
};

typedef struct LEVEL_LIGHT
{
    OBJECT object;
    RGBC color;
    uint32 min_distance, max_distance;
    uint16 inner_angle, outer_angle, power;
} LEVEL_LIGHT;

typedef struct LEVEL_OBJECTS
{
    OBJECT_LIST lights, pending;
    const OBJECT_CLASS_TABLE *classes;
    OBJECT *controller, *sun_lens_flare;
    const OBJECT_HANDLER *handler;
    uint32 destruction_capacity, destruction_progress;
    VEHICLE *player[PLAYER_SLOT_COUNT];
    RESOURCE *pickup_res;
} LEVEL_OBJECTS;

extern LEVEL_OBJECTS level_objects;
extern const OBJECT_TYPE level_light_type;

sint32 level_point_callback(const OBJECT_HANDLER *callback, OBJECT *object, const sint32 *point);
sint32 level_surface_callback(const OBJECT_HANDLER *callback, OBJECT *object, const TERRAIN_SURFACE *surface);

typedef struct LEVEL_AREA
{
    struct LEVEL_AREA *next, *prev;
    uint16 code;
    sint16 id;
    PSX_RECT rect;
#if USE_NET
    struct LEVEL_AREA *net_next;
    uint32 net_source;
#endif
} LEVEL_AREA;

#if USE_NET
typedef struct LEVEL_AREA_VIEW
{
    LEVEL_AREA *head, *tail;
    uint32 count;
} LEVEL_AREA_VIEW;

LEVEL_AREA_VIEW level_area_view(void);
LEVEL_AREA *level_area_source(uint32 source);
#endif

void level_area_remove(LEVEL_AREA *area);
void level_areas_reset(void);
void level_areas_release(void);
void level_area_load(const uint8 *src, uint32 bytes);
LEVEL_AREA *level_area_find(sint32 id);
LEVEL_AREA *level_area_at(uint32 x, uint32 z);

uint32 level_release(void);
void level_enter(const char *message, const uint8 *text, uint32 flags);
void level_prepare_res(uint32 mask);

#endif
