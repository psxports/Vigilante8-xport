#ifndef ROAD_SURFACE_H
#define ROAD_SURFACE_H

#include "texture.h"
#include "vector_math.h"

typedef union ROAD_PACKETS
{
    POLY_GT4 *gt;
    POLY_FT4 *ft;
} ROAD_PACKETS;

typedef struct ROAD_MATERIAL
{
    TEXTURE tex;
    ROAD_PACKETS prims, subdiv_prims;
    uint32 prim_count, prim_cursor, subdiv_count, subdiv_cursor;
    uint32 width, step;
    uint16 flags, near_depth, fade_depth;
} ROAD_MATERIAL;

typedef struct ROAD_VERTEX
{
    VECTOR3_SHORT pos;
    uint16 shade;
} ROAD_VERTEX;

/* the final halfword is shade data, not vector padding */
typedef uint8 ROAD_VERTEX_LAYOUT_CHECK[sizeof(ROAD_VERTEX) == 8 && offsetof(ROAD_VERTEX, shade) == 6 ? 1 : -1];

typedef struct ROAD_STRIP
{
    struct ROAD_STRIP *next, *prev;
    ROAD_MATERIAL *material;
    VECTOR3 pos;
    uint32 radius, seg_count;
    ROAD_VERTEX v[];
} ROAD_STRIP;

typedef struct ROAD_SURFACE
{
    uint32 material_count;
    ROAD_MATERIAL *materials;
    ROAD_STRIP *head, *tail;
} ROAD_SURFACE;

extern ROAD_SURFACE road_surface;

void scene_allocate_storage(uint32 material_count, uint32 junction_count);
void scene_release_storage(void);
ROAD_MATERIAL *road_surface_material(uint32 idx);
ROAD_STRIP *road_strip_create(uint32 count);
void road_surface_resample_area(uint32 x, uint32 z, uint32 radius);
void road_surface_draw(void);

#endif
