#ifndef RESOURCE_H
#define RESOURCE_H

#include "xport.h"
#include "audio.h"
#include "model.h"
#include "fixed_math.h"
#include "texture.h"
#include "collision.h"

typedef struct OBJECT OBJECT;

/* binary references are offsets before relocation and encoded addresses afterward */
typedef struct RESOURCE_BIN
{
    uint32 model_count;
    uint32 model_table_reference;
    uint32 col_shape_count;
    uint32 col_shape_table_reference;
    uint32 material_count;
    uint32 material_table_reference;
    uint32 template_count;
} RESOURCE_BIN;

typedef struct OBJECT_TEMPLATE
{
    uint16 model;
    sint16 col_shape;
    VECTOR3 pos;
    SVECTOR3 rot;
    sint16 id;
    uint16 next;
    uint16 child;
} OBJECT_TEMPLATE;

typedef struct RESOURCE_DATA
{
    uint8 *data;
    uint32 bytes;
} RESOURCE_DATA;

typedef struct RESOURCE_MODEL
{
    const MODEL_PART *rec;
    SVECTOR *vertices;
    SVECTOR *ns;
    MODEL_SOURCE_PRIM *prims;
} RESOURCE_MODEL;

typedef struct RESOURCE
{
    RESOURCE_DATA bin;
    RESOURCE_DATA anim;
    SOUND_BANK *sound_bank;
#if USE_NET
    SOUND_BANK *engine_bank;
#endif
    uint32 model_count;
    RESOURCE_MODEL *models;
    uint32 col_shape_count;
    COLLISION_VIEW *col_shapes;
    uint32 material_count;
    RESOURCE_DATA *material_images;
    TEXTURE *materials;
    uint32 template_count;
    OBJECT_TEMPLATE *templates;
} RESOURCE;

enum
{
    RESOURCE_LIBRARY_CAPACITY = 64
};

extern RESOURCE *res_library[RESOURCE_LIBRARY_CAPACITY];

/* input buffers transfer ownership; views and materials live until resource destruction */
RESOURCE *res_create(RESOURCE_DATA asset, RESOURCE_DATA anim);
RESOURCE *res_create_bin(RESOURCE_DATA asset);
RESOURCE *res_read_stream(uint32 bytes, uint32 prepare);
void res_cache_materials(RESOURCE *res);
uint32 res_clear_materials(RESOURCE *res);
uint32 res_destroy(RESOURCE *res);
RESOURCE_DATA res_anim_stream(RESOURCE *res, uint32 idx);
TEXTURE *res_get_tex(RESOURCE *res, uint32 idx);
TEXTURE *res_acquire_tex(RESOURCE *res, uint32 idx);

const OBJECT_TEMPLATE *res_find_child_template(RESOURCE *res, uint32 idx, uint32 kind);

uint32 object_find_effect_template(const OBJECT *object);
const OBJECT_TEMPLATE *object_find_template(const OBJECT *object, uint32 kind);

TEXTURE *object_acquire_hud_tex(const OBJECT *object);

#endif
