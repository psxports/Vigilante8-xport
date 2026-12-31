#ifndef TERRAIN_H
#define TERRAIN_H

#include <stddef.h>
#include "psx.h"
#include "fixed_math.h"
#include "texture.h"
#include "object.h"

typedef struct TERRAIN_ZONE
{
    uint16 height_light[64][64];
    uint8 material[64][64];
} TERRAIN_ZONE;

typedef struct TERRAIN_SURFACE_CORNER
{
    UV uv;
    uint16 page;
} TERRAIN_SURFACE_CORNER;

typedef struct TERRAIN_SURFACE
{
    TERRAIN_SURFACE_CORNER corner[4];
    uint16 properties[7];
    uint16 alternate;
} TERRAIN_SURFACE;

/* borrowed native owners, observed only at completed logic boundaries */
typedef struct TERRAIN_HD_SOURCE
{
    TERRAIN_ZONE *const *zones, *const *map;
    const TERRAIN_SURFACE *surfaces;
    uint32 tile_size;
} TERRAIN_HD_SOURCE;

TERRAIN_HD_SOURCE terrain_hd_source(void);

enum
{
    TERRAIN_WATER_FRAMES = 8,
    TERRAIN_WATER_SURFACES = 4
};

typedef struct TERRAIN_WATER_ANIMATION
{
    TERRAIN_SURFACE frame[TERRAIN_WATER_FRAMES][TERRAIN_WATER_SURFACES];
#if USE_NET
    TERRAIN_SURFACE_CORNER original[TERRAIN_WATER_SURFACES][4];
#endif
} TERRAIN_WATER_ANIMATION;

typedef uint8 TERRAIN_SURFACE_LAYOUT_CHECK[sizeof(TERRAIN_SURFACE) == 32 && offsetof(TERRAIN_SURFACE, properties) == 16 && offsetof(TERRAIN_SURFACE, alternate) == 30 ? 1 : -1];

enum
{
    TERRAIN_DEFORM_CELL_COUNT = 25,
    TERRAIN_DEFORM_RADIUS = 0x20000
};

typedef struct TERRAIN_DEFORMATION
{
    OBJECT object;
    uint16 delta[TERRAIN_DEFORM_CELL_COUNT];
    struct TERRAIN_DEFORMATION *next, **back;
} TERRAIN_DEFORMATION;

extern const OBJECT_TYPE terrain_deform_type;

#if USE_NET
TERRAIN_DEFORMATION **terrain_deform_head(void);
#endif

void terrain_deform(uint32 x, uint32 z, sint32 intensity);
void terrain_deform_reset(void);

void terrain_reset_surfaces(void);
TERRAIN_SURFACE *terrain_surface(uint32 idx);
const TERRAIN_SURFACE *terrain_surface_at(uint32 x, uint32 z);
uint32 terrain_surface_corner_word(const TERRAIN_SURFACE *surface, uint32 corner);
uint32 terrain_surface_callback_word(const TERRAIN_SURFACE *surface);
void terrain_apply_water_frame(const TERRAIN_SURFACE *frame);
TERRAIN_WATER_ANIMATION *terrain_build_water_frames(sint32 idx);

typedef struct TERRAIN_RENDER
{
    VECTOR3 camera_offset;
    uint16 fog_clut;
    sint32 peak_g3, peak_gt3, peak_gt4;
} TERRAIN_RENDER;

extern TERRAIN_RENDER terrain_render;
extern TEXTURE terrain_tex;
extern uint16 terrain_mode;
extern UV terrain_uv_layout[8][4];

void terrain_restore_uv_layout(void);

void terrain_reset(void);
void terrain_initialize(void);
uint32 terrain_load_zone(const uint8 *src, uint32 bytes);
uint32 terrain_load_map(const uint8 *src, uint32 bytes);
TERRAIN_ZONE *terrain_zone_at(uint32 x, uint32 z);
uint16 *terrain_height_cell(uint32 x, uint32 z);
uint32 terrain_height_val(uint32 x, uint32 z);
const TERRAIN_SURFACE *terrain_cell_surface(uint32 x, uint32 z);

sint16 *terrain_smooth_n(sint32 x, sint32 z, sint16 *output);
uint32 terrain_height_at(uint32 x, uint32 z);
sint16 *terrain_triangle_n(uint32 x, uint32 z, sint16 *output);
void terrain_draw(void);

#endif
