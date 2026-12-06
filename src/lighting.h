#ifndef LIGHTING_H
#define LIGHTING_H

#include "level_objects.h"

#include "psx.h"

typedef struct LEVEL_COLORS
{
    RGBC horizon[2];
    RGBC fog;
    RGBC ambient;
    RGBC light[3];
} LEVEL_COLORS;

extern LEVEL_COLORS level_colors;
extern SVECTOR level_sun_dir;
extern MATRIX level_color_matrix;
extern const MATRIX level_light_matrix;

typedef struct LIGHTING_STATE
{
    MATRIX world;
    MATRIX camera_product;
    MATRIX color;
} LIGHTING_STATE;

extern LIGHTING_STATE lighting;

void lighting_clear_color(void);
void lighting_set(uint32 light, const sint16 *vector, uint32 color);

#endif
