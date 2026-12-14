#ifndef SCENE_H
#define SCENE_H

#include "psx.h"
#include "texture.h"
#include "level.h"
#include "model.h"
#include "xport.h"

typedef struct BACKGROUND_PACKETS
{
    POLY_FT4 backdrop[2][2];
    POLY_F4 horizon[2][2];
    uint32 flash[6];
} BACKGROUND_PACKETS;

extern BACKGROUND_PACKETS background_packets;
extern TEXTURE background_tex;
extern uint32 scene_flash_color;
extern SVECTOR background_vertices[2][3];

void scene_draw_background(void);

void scene_initialize_flash(void);
void scene_link_flash(uint32 *ordering);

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

void flare_initialize(void);
void flare_discard(void);
void flare_enqueue(uint32 scr, uint32 *ordering, const MODEL_SOURCE_PRIM *src, POLY_FT4 *packets);
void flare_flush(sint32 x, sint32 y, uint32 *ordering);

typedef struct SCENE_FLARES SCENE_FLARES;
struct GpuRasterState;
void flare_snapshot_free(SCENE_FLARES *snapshot);
SCENE_FLARES *flare_snapshot_copy(const SCENE_FLARES *source, const struct GpuRasterState *raster);
sint32 flare_snapshot_draw(SCENE_FLARES *snapshot);
sint32 flare_snapshot_flash(const SCENE_FLARES *snapshot);

void scene_draw(void);
uint32 scene_init(uint32 mode);

#endif
