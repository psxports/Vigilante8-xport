#ifndef ROAD_H
#define ROAD_H

#include "model.h"
#include "fixed_math.h"

typedef struct ROAD_JUNCTION ROAD_JUNCTION;
typedef struct ROAD_CURVE ROAD_CURVE;

struct ROAD_JUNCTION
{
    VECTOR3 pos;
    RESOURCE *res;
    MODEL *model;
    SVECTOR *vertices;
    ROAD_CURVE **curves;
    uint16 flags, curve_count, model_idx, angle;
};

struct ROAD_CURVE
{
    ROAD_JUNCTION *endpoint[2];
    uint16 kind, terrain_idx, flags;
    uint32 tangent[2][2];
};

typedef struct ROAD_GRAPH
{
    uint32 junction_count;
    ROAD_JUNCTION **junctions;
} ROAD_GRAPH;

extern ROAD_GRAPH road_graph;

void road_graph_allocate(uint32 count);
void road_graph_release(void);
ROAD_JUNCTION *road_graph_junction(uint32 idx);
uint32 road_curve_evaluate(const ROAD_CURVE *curve, sint32 parameter, sint32 *pos, VECTOR *dir);
ROAD_CURVE *road_curve_next(ROAD_CURVE *curve, uint32 *dir);
uint32 road_curve_nearest_parameter(const ROAD_CURVE *curve, const sint32 *pos, sint32 *subcurve);
ROAD_CURVE *road_curve_nearest(const sint32 *pos, sint32 type);

#include "texture.h"
#include "fixed_math.h"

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
    SVECTOR3 pos;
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
