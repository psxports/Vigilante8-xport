#ifndef MODEL_H
#define MODEL_H

#include "psx.h"
#include "texture.h"

typedef struct RESOURCE RESOURCE;

typedef union MODEL_SOURCE_ARGUMENT
{
    uint16 idx;
    uint16 run_count;
} MODEL_SOURCE_ARGUMENT;

/* color.code carries the source primitive flags */
typedef struct MODEL_SOURCE_PRIM
{
    RGBC color;
    uint16 vertex[3];
    MODEL_SOURCE_ARGUMENT argument;
} MODEL_SOURCE_PRIM;

typedef struct MODEL_SOURCE_TEXTURED
{
    MODEL_SOURCE_PRIM base;
    UV uv[3];
    uint16 material;
} MODEL_SOURCE_TEXTURED;

typedef struct MODEL_SOURCE_G3
{
    MODEL_SOURCE_PRIM base;
    RGBC colors[2];
} MODEL_SOURCE_G3;

typedef struct MODEL_SOURCE_GT3
{
    MODEL_SOURCE_TEXTURED textured;
    RGBC colors[2];
} MODEL_SOURCE_GT3;

typedef struct MODEL_SOURCE_MULTI_INDEX
{
    RGBC color;
    uint16 vertex[3];
    uint16 extra_idx[3];
} MODEL_SOURCE_MULTI_INDEX;

typedef struct MODEL_SOURCE_MULTI_TEXTURED
{
    MODEL_SOURCE_MULTI_INDEX base;
    UV uv[3];
    uint16 material;
} MODEL_SOURCE_MULTI_TEXTURED;

typedef struct MODEL_SOURCE_HEIGHT
{
    MODEL_SOURCE_MULTI_INDEX base;
    uint16 material;
    uint8 base_v;
    uint8 height;
} MODEL_SOURCE_HEIGHT;

typedef struct MODEL_SOURCE_RUN_ENTRY
{
    uint16 parameter;
    uint16 material;
} MODEL_SOURCE_RUN_ENTRY;

/* binary references retain their serialized width until resource ownership migrates */
typedef struct MODEL_PART
{
    uint32 vertex_count;
    uint32 vertex_reference;
    uint32 n_count;
    uint32 n_reference;
    uint16 prim_count;
    uint16 material_base;
    uint32 prim_reference;
    uint8 scale;
    uint8 material_slots;
    uint16 radius;
} MODEL_PART;

typedef enum MODEL_PRIM_PREP
{
    MODEL_PREP_NONE,
    MODEL_PREP_GT3,
    MODEL_PREP_G3,
    MODEL_PREP_INDEX3,
    MODEL_PREP_INDEX3_5,
    MODEL_PREP_SET_BIT0,
    MODEL_PREP_SKIP_WORDS
} MODEL_PRIM_PREP;

typedef enum MODEL_PRIM_BUILD
{
    MODEL_BUILD_F3,
    MODEL_BUILD_GT3_MATERIAL,
    MODEL_BUILD_G3,
    MODEL_BUILD_GT3,
    MODEL_BUILD_F3_SPECIAL,
    MODEL_BUILD_FT3_MATERIAL_SPECIAL,
    MODEL_BUILD_LINE_F2,
    MODEL_BUILD_FT3_SPECIAL,
    MODEL_BUILD_G3_SPECIAL,
    MODEL_BUILD_GT3_MATERIAL_SPECIAL,
    MODEL_BUILD_FT4_RUN,
    MODEL_BUILD_GT3_SPECIAL,
    MODEL_BUILD_FT3_HEIGHT,
    MODEL_BUILD_FT3_UV,
    MODEL_BUILD_NONE,
    MODEL_BUILD_FT3,
    MODEL_BUILD_COUNT
} MODEL_PRIM_BUILD;

typedef struct MODEL_PRIM_FORMAT
{
    uint16 src_size;
    uint16 packet_size;
    MODEL_PRIM_PREP prep;
} MODEL_PRIM_FORMAT;

extern const MODEL_PRIM_FORMAT model_prim_formats[MODEL_BUILD_COUNT];

typedef struct HD_MODEL_STATE HD_MODEL_STATE;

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
    HD_MODEL_STATE *hd;
#if USE_NET
    RESOURCE *net_resource;
    uint32 net_index;
#endif
} MODEL;

MODEL *model_create(RESOURCE *res, uint32 idx);
MODEL *model_create_from_table(RESOURCE *res, uint32 idx);
void model_destroy(MODEL *model);
void model_draw(MODEL *model, const MATRIX *matrix, uint32 *ordering);

typedef enum MODEL_CLIP_MODE
{
    MODEL_CLIP_F3_LIT,
    MODEL_CLIP_F3,
    MODEL_CLIP_F3_UNCULLED,
    MODEL_CLIP_G3_LIT,
    MODEL_CLIP_G3,
    MODEL_CLIP_FT3_LIT,
    MODEL_CLIP_FT3,
    MODEL_CLIP_FT3_UNCULLED,
    MODEL_CLIP_GT3_LIT,
    MODEL_CLIP_GT3,
    MODEL_CLIP_MODE_COUNT
} MODEL_CLIP_MODE;

uint32 model_draw_prepare(void);

/* recursive SDK scratch remains a temporary boundary */
uint32 model_clip_triangle(MODEL_CLIP_MODE mode, const MODEL *model, const MODEL_SOURCE_PRIM *prim, const uint8 *packet, uint32 color, uint32 n_offset, uint32 ordering_base, uint32 ordering_shift, uint32 *host_ordering);

typedef struct HD_GROUND_STATE HD_GROUND_STATE;

typedef struct GROUND_MODEL
{
    MODEL *model;
    MATRIX matrix;
    sint32 scale_x;
    sint32 scale_z;
    HD_GROUND_STATE *hd;
} GROUND_MODEL;

GROUND_MODEL *ground_model_create(MODEL *model, sint32 x, sint32 z);
void ground_model_destroy(GROUND_MODEL *ground);
void ground_model_draw(GROUND_MODEL *ground);

#endif
