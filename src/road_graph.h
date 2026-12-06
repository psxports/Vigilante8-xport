#ifndef ROAD_GRAPH_H
#define ROAD_GRAPH_H

#include "model.h"
#include "vector_math.h"

typedef struct ROAD_JUNCTION ROAD_JUNCTION;
typedef struct ROAD_CURVE ROAD_CURVE;

struct ROAD_JUNCTION
{
    VECTOR3 pos;
    RESOURCE *resource;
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

#endif
