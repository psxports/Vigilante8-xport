#ifndef LEVEL_OBJECTS_H
#define LEVEL_OBJECTS_H

#include "object_classes.h"
#include "object_registry.h"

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
    RESOURCE *pickup_resource;
} LEVEL_OBJECTS;

extern LEVEL_OBJECTS level_objects;
extern const OBJECT_TYPE level_light_type;

uint32 level_point_callback(const OBJECT_HANDLER *callback, OBJECT *object, const sint32 *point);
uint32 level_surface_callback(const OBJECT_HANDLER *callback, OBJECT *object, const TERRAIN_SURFACE *surface);

#endif
