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
} LEVEL_AREA;

void level_areas_reset(void);
void level_areas_release(void);
void level_area_load(const uint8 *src, uint32 bytes);
LEVEL_AREA *level_area_find(sint32 id);
LEVEL_AREA *level_area_at(uint32 x, uint32 z);

uint32 level_release(void);
void level_enter(const char *message, const uint8 *text, uint32 flags);
void level_prepare_res(uint32 mask);

#endif
