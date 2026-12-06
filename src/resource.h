#ifndef RESOURCE_H
#define RESOURCE_H

#include "xport.h"
#include "audio_device.h"
#include "model_format.h"
#include "vector_math.h"
#include "texture.h"
#include "collision_format.h"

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

typedef struct TEMPLATE_ROTATION
{
    sint16 x, y, z;
} TEMPLATE_ROTATION;

typedef struct OBJECT_TEMPLATE
{
    uint16 model;
    sint16 col_shape;
    VECTOR3 pos;
    TEMPLATE_ROTATION rotation;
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
    RESOURCE_DATA animation;
    SOUND_BANK *sound_bank;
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

extern RESOURCE *resource_library[RESOURCE_LIBRARY_CAPACITY];

/* input buffers transfer ownership; views and materials live until resource destruction */
RESOURCE *resource_create(RESOURCE_DATA asset, RESOURCE_DATA animation);
RESOURCE *resource_create_bin(RESOURCE_DATA asset);
RESOURCE *resource_read_stream(uint32 bytes, uint32 prepare);
void resource_cache_materials(RESOURCE *resource);
uint32 resource_clear_materials(RESOURCE *resource);
uint32 resource_destroy(RESOURCE *resource);
RESOURCE_DATA resource_animation_stream(RESOURCE *resource, uint32 idx);
TEXTURE *resource_get_tex(RESOURCE *resource, uint32 idx);
TEXTURE *resource_acquire_tex(RESOURCE *resource, uint32 idx);

const OBJECT_TEMPLATE *resource_find_child_template(RESOURCE *resource, uint32 idx, uint32 kind);

uint32 object_find_effect_template(const OBJECT *object);
const OBJECT_TEMPLATE *object_find_template(const OBJECT *object, uint32 kind);

TEXTURE *object_acquire_hud_tex(const OBJECT *object);

#endif
