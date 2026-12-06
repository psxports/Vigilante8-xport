#ifndef OBJECT_CALLBACK_H
#define OBJECT_CALLBACK_H

#include "object.h"

typedef struct TERRAIN_SURFACE TERRAIN_SURFACE;
typedef struct COLLISION_CONTACT COLLISION_CONTACT;

typedef enum OBJECT_EVENT_VALUE_KIND
{
    OBJECT_EVENT_SCALAR,
    OBJECT_EVENT_OBJECT
} OBJECT_EVENT_VALUE_KIND;

typedef union OBJECT_EVENT_VALUE
{
    uint32 scalar;
    OBJECT *object;
} OBJECT_EVENT_VALUE;

/* event arguments are borrowed only for this call */
typedef struct OBJECT_EVENT
{
    OBJECT_EVENT_VALUE_KIND val_kind;
    OBJECT_EVENT_VALUE val;
    COLLISION_CONTACT *contact;
    const TERRAIN_SURFACE *surface;
    const sint32 *point;
    RESOURCE_DATA animation;
} OBJECT_EVENT;

/* this method returns scalar event results; pointer queries remain outside it */
struct OBJECT_HANDLER
{
    uint32 (*event)(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
};

uint32 object_event(const OBJECT_HANDLER *handler, OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
uint32 object_default_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

uint32 object_apply_damage(OBJECT *object, uint32 damage);
uint32 object_count_damage_stages(const OBJECT *object);

extern const OBJECT_HANDLER object_default_handler, level_default_handler;
extern const OBJECT_HANDLER main_sun_lens_flare_handler;
extern const OBJECT_FACTORY main_sun_lens_flare_factory;

#endif
