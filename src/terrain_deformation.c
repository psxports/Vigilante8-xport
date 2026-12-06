#include "game.h"
#include "terrain.h"
#include "object_lifecycle.h"

/* both ballistic callers use a two-cell radius */
enum
{
    TERRAIN_DEFORM_CELL_COUNT = 25
};

typedef struct TERRAIN_DEFORMATION
{
    OBJECT object;
    uint16 delta[TERRAIN_DEFORM_CELL_COUNT];
    struct TERRAIN_DEFORMATION *next, **back;
} TERRAIN_DEFORMATION;

static TERRAIN_DEFORMATION *deforms;

static void terrain_deform_release(OBJECT *object)
{
    TERRAIN_DEFORMATION *deform = (TERRAIN_DEFORMATION *)object;
    *deform->back = deform->next;
    if (deform->next != NULL)
        deform->next->back = deform->back;
}

static const OBJECT_TYPE terrain_deform_type = {sizeof(TERRAIN_DEFORMATION), terrain_deform_release};

void terrain_deform_reset(void)
{
    while (deforms != NULL)
    {
        OBJECT *object = &deforms->object;
        if ((object->flags & 1u) != 0u)
            (void)object_cancel_schedule(object);
        object_dispose(object);
    }
}

static uint32 terrain_deform_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 x, z, radius, first_x, last_x, first_z, last_z;
    uint32 grid_x, grid_z, counter, val, active = 0;
    uint16 *cell;
    TERRAIN_DEFORMATION *deform = (TERRAIN_DEFORMATION *)object;
    FUNCTION_MARKER(0x80033C74, "SLUS_005.10");
    if (mode != 2)
        return 0;
    x = object->pos.x;
    radius = object->extent;
    z = object->pos.z;
    first_x = (x - radius + 65535) >> 16;
    last_x = (x + radius) >> 16;
    first_z = (z - radius + 65535) >> 16;
    last_z = (z + radius) >> 16;
    counter = 0;
    for (grid_x = first_x; grid_x <= last_x; ++grid_x)
    {
        for (grid_z = first_z; grid_z <= last_z; ++grid_z)
        {
            XASSERT(counter < TERRAIN_DEFORM_CELL_COUNT);
            if (counter >= TERRAIN_DEFORM_CELL_COUNT)
                game_fatal("Terrain deformation storage exceeded");
            val = deform->delta[counter++];
            if (val != 0)
            {
                val = deform->delta[counter - 1];
                deform->delta[counter - 1] = val - 1;
                cell = terrain_height_cell(grid_x, grid_z);
                val = *cell;
                active = 1;
                *cell = val - 1;
            }
        }
    }
    road_surface_resample_area(x, z, radius);
    if (active == 0)
    {
        object_dispose(object);
        return 0xFFFFFFFF;
    }
    object_schedule(object, 60);
    return 0;
}

static const OBJECT_HANDLER terrain_deform_handler = {terrain_deform_callback};

void terrain_deform(uint32 x, uint32 z, sint32 intensity)
{
    uint32 first_x, last_x, first_z, last_z, grid_x, grid_z;
    OBJECT *object;
    TERRAIN_DEFORMATION *deform;
    const uint32 radius = 0x20000;
    uint32 counter, val, radius_sq, row_sq, distance_sq;
    uint32 numerator, amount;
    uint16 *cell;
    sint32 scale;
    FUNCTION_MARKER(0x80033DB4, "SLUS_005.10");
    val = x - radius + 65535;
    first_x = (sint32)val / 65536;
    val = x + radius;
    last_x = (sint32)val / 65536;
    val = z - radius + 65535;
    first_z = (sint32)val / 65536;
    val = z + radius;
    last_z = (sint32)val / 65536;
    object = object_allocate(&terrain_deform_type);
    deform = (TERRAIN_DEFORMATION *)object;
    deform->next = deforms;
    deform->back = &deforms;
    if (deforms != NULL)
        deforms->back = &deform->next;
    deforms = deform;
    object->pos.x = x;
    object->pos.z = z;
    object->handler = &terrain_deform_handler;
    val = (sint32)radius >> 8;
    radius_sq = val * val;
    counter = 0;
    object->extent = radius;
    scale = intensity / 2048;
    for (grid_x = first_x; grid_x <= last_x; ++grid_x)
    {
        if (first_z > last_z)
            continue;
        val = (sint32)((grid_x << 16) - x) >> 8;
        row_sq = val * val;
        for (grid_z = first_z; grid_z <= last_z; ++grid_z)
        {
            XASSERT(counter < TERRAIN_DEFORM_CELL_COUNT);
            if (counter >= TERRAIN_DEFORM_CELL_COUNT)
                game_fatal("Terrain deformation storage exceeded");
            if ((sint16)terrain_cell_surface(grid_x, grid_z)->properties[3] != 0)
            {
                deform->delta[counter] = 0;
            }
            else
            {
                val = (sint32)((grid_z << 16) - z) >> 8;
                distance_sq = row_sq + val * val;
                if ((sint32)radius_sq < (sint32)distance_sq)
                {
                    deform->delta[counter] = 0;
                }
                else
                {
                    numerator = (radius_sq - distance_sq) * scale;
                    if (radius_sq == 0)
                        amount = (sint32)numerator < 0 ? 1 : 0xFFFFFFFF;
                    else if (radius_sq == 0xFFFFFFFF && numerator == 0x80000000)
                        amount = numerator;
                    else
                        amount = (sint32)numerator / (sint32)radius_sq;
                    cell = terrain_height_cell(grid_x, grid_z);
                    val = *cell;
                    *cell = (val + amount) & 2047;
                    deform->delta[counter] = amount;
                }
            }
            ++counter;
        }
    }
    road_surface_resample_area(x, z, radius);
    (void)object_schedule(object, 60);
}
