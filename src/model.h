#ifndef MODEL_H
#define MODEL_H

#include "resource.h"

typedef struct MODEL
{
    uint16 flags;
    uint16 packet_bytes;
    uint32 vertex_count;
    SVECTOR *vertices;
    uint32 n_count;
    SVECTOR *ns;
    uint32 prim_count;
    MODEL_SOURCE_PRIM *prims;
    uint32 prim_bytes;
    uint8 *packets[2];
    uint32 packet_capacity;
    uint16 radius;
    uint16 scale;
    uint16 render_flags;
    uint16 material_base;
    uint32 material_count;
    TEXTURE **materials;
} MODEL;

MODEL *model_create(RESOURCE *resource, uint32 idx);
MODEL *model_create_from_table(RESOURCE *resource, uint32 idx);
void model_destroy(MODEL *model);
void model_draw(MODEL *model, const MATRIX *matrix, uint32 *ordering);

#endif
