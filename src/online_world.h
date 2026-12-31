#ifndef ONLINE_WORLD_H
#define ONLINE_WORLD_H

#include "online.h"

#if USE_NET
    #include "object.h"
    #include "navigation.h"

enum
{
    ONLINE_SOURCE_BYTES = 8,
    ONLINE_OBJECT_HEADER = 179,
    ONLINE_PATH_HEADER = 16,
    ONLINE_VEHICLE_HEADER = 150,
    ONLINE_CRITTER_HEADER = 40,
    ONLINE_BLIMP_HEADER = 37,
    ONLINE_QUAKE_BYTES = 8 + 32 * 32 * 5,
    ONLINE_SECRET_WAVE_BYTES = 4 + 32 * 32 * 5,
    ONLINE_SIMULATION_BYTES = 15 + NET_SESSION_CAPACITY * 24,
    ONLINE_FIXED_PAYLOAD_MAX = ONLINE_QUAKE_BYTES
};

enum
{
    ONLINE_WORLD_LIMIT = NET_SESSION_STATE_LIMIT
};

enum
{
    ONLINE_DATA_NONE,
    ONLINE_DATA_BIN,
    ONLINE_DATA_ANIM,
    ONLINE_DATA_ROAD
};

typedef struct ONLINE_OBJECT_SOURCE
{
    const OBJECT_TYPE *type;
    const OBJECT_FACTORY *factory;
    const OBJECT_HANDLER *handler;
    RESOURCE *resource;
} ONLINE_OBJECT_SOURCE;

typedef struct ONLINE_WORLD_BINDING
{
    uint32 local, tick, reset;
    const uint32 *cars, *tokens;
    OBJECT_REF *actors;
    uint32 present;
    sint32 bootstrap;
    struct FOLLOW_CAMERA *camera;
} ONLINE_WORLD_BINDING;

typedef struct ONLINE_DATA_REF
{
    uint32 kind, owner, offset, bytes;
} ONLINE_DATA_REF;

void online_world_begin(void);
void online_world_end(void);
void online_world_track(OBJECT *object);
void online_world_release(OBJECT *object);
sint32 online_world_actor(OBJECT *object, uint32 slot);
OBJECT *online_world_find(uint32 identity);
sint32 online_world_ok(void);
sint32 online_world_validate(void);
uint32 online_world_write(uint8 *data, uint32 capacity);
sint32 online_world_read(const uint8 *data, uint32 size, ONLINE_WORLD_BINDING *binding);
sint32 online_world_source_write(const OBJECT *object, uint8 *data, uint32 size);
sint32 online_world_source_read(const uint8 *data, uint32 size, ONLINE_OBJECT_SOURCE *source);
// null output with zero capacity measures a validated record
uint32 online_world_path_write(const NAV_PATH_STATE *path, uint8 *data, uint32 capacity);
sint32 online_world_path_read(NAV_PATH_STATE *path, const uint8 *data, uint32 size);
uint32 online_world_payload_write(const OBJECT *object, uint8 *data, uint32 capacity);
// controller restores require matching local map backing; global lists are separate
sint32 online_world_payload_read(OBJECT *object, const uint8 *data, uint32 size);
uint32 online_world_simulation_write(uint8 *data, uint32 capacity);
sint32 online_world_simulation_read(const uint8 *data, uint32 size);
uint32 online_world_order_write(uint8 *data, uint32 capacity);
// requires existing matching entities and immutable map topology
sint32 online_world_order_read(const uint8 *data, uint32 size);
uint32 online_world_navigation_write(uint8 *data, uint32 capacity);
sint32 online_world_navigation_read(const uint8 *data, uint32 size);
uint32 online_world_terrain_write(uint8 *data, uint32 capacity);
sint32 online_world_terrain_read(const uint8 *data, uint32 size);
uint32 online_world_globals_write(uint8 *data, uint32 capacity);
sint32 online_world_globals_read(const uint8 *data, uint32 size);
sint32 online_world_data_ref(const void *data, uint32 bytes, ONLINE_DATA_REF *reference);
sint32 online_world_data_view(const ONLINE_DATA_REF *reference, RESOURCE_DATA *view);
uint32 online_world_model_write(const MODEL *model, uint8 *data, uint32 capacity);
uint32 online_world_model_read(MODEL **model, const uint8 *data, uint32 size);
uint32 online_world_object_write(const OBJECT *object, uint8 *data, uint32 capacity);
sint32 online_world_object_read(OBJECT *object, const uint8 *data, uint32 size);
#endif
#endif
