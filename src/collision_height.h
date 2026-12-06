#ifndef COLLISION_HEIGHT_H
#define COLLISION_HEIGHT_H

#include "psx.h"
#include "collision_format.h"
#include "object.h"

typedef struct TERRAIN_SURFACE TERRAIN_SURFACE;

void col_rotate_height_vector(const MATRIX *matrix, sint32 *vector, uint32 transpose);

uint32 object_col_height(const OBJECT *object, uint32 height, const sint32 *point, sint16 *n);
sint32 object_ground_height(const OBJECT *object, const sint32 *point, sint16 *n, const TERRAIN_SURFACE **surface_out);

#endif
