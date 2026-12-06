#include <stdlib.h>

#include "game.h"
#include "game_diagnostics.h"
#include "resource.h"
#include "object.h"
#include "asset_stream.h"

RESOURCE *resource_library[RESOURCE_LIBRARY_CAPACITY];

/* references in file records stay relative; runtime views belong to the resource */
static const OBJECT_TEMPLATE *resource_find_sibling_template(RESOURCE *resource, uint32 idx, uint32 kind);

static uint8 *resource_data_at(RESOURCE_DATA data, uint32 offset, uint32 count, uint32 stride)
{
    if (data.data == NULL || offset > data.bytes || stride == 0 || count > (data.bytes - offset) / stride || (stride > 1 && (offset & 3u) != 0))
        game_fatal("Invalid resource span");
    return data.data + offset;
}

static void *resource_array(uint32 count, size_t stride)
{
    void *array = calloc(count, stride);
    if (count != 0 && array == NULL)
        game_fatal("Cannot allocate resource views");
    return array;
}

RESOURCE *resource_create_bin(RESOURCE_DATA asset)
{
    FUNCTION_MARKER(0x8001A8FCu, "SLUS_005.10");
    return resource_create(asset, (RESOURCE_DATA){NULL, 0});
}

RESOURCE *resource_read_stream(uint32 bytes, uint32 prepare)
{
    RESOURCE_DATA asset = {NULL, 0}, animation = {NULL, 0};
    SOUND_BANK *sound = NULL;
    RESOURCE *object;
    uint32 size, tag;
    uint32 header[2];
    FUNCTION_MARKER(0x8002263C, "SLUS_005.10");
    while (bytes != 0)
    {
        size = asset_read_chunk_header(header, &bytes);
        tag = (header[0] >> 24) | ((header[0] >> 8) & 0xFF00u) | ((header[0] << 8) & 0xFF0000u) | (header[0] << 24);
        if (tag == 0x42494E20)
        {
            asset.bytes = size;
            asset.data = malloc(size);
            if (size != 0 && asset.data == NULL)
                game_fatal("Cannot allocate resource chunk");
            asset_read_stream(asset.data, size);
        }
        else if (tag == 0x414E4D20)
        {
            animation.bytes = size;
            animation.data = malloc(size);
            if (size != 0 && animation.data == NULL)
                game_fatal("Cannot allocate resource chunk");
            asset_read_stream(animation.data, size);
        }
        else if (tag == 0x534E4420)
        {
            size += asset_stream_tell();
            sound = audio_bank_read_stream();
            asset_seek_stream(size, 0);
        }
    }
    object = resource_create(asset, animation);
    if (prepare != 0)
        resource_cache_materials(object);
    if (sound != 0)
        object->sound_bank = sound;
    return object;
}

RESOURCE *resource_create(RESOURCE_DATA asset, RESOURCE_DATA animation)
{
    uint32 n_idx0, prim_code, run_count, vertex_idx0, vertex_idx1, vertex_idx2;
    RESOURCE *resource;
    const RESOURCE_BIN *header;
    const MODEL_PART *part;
    const uint32 *model_table, *shape_table, *material_table;
    uint32 idx, offset, part_offset, prim_count, prim_idx;
    uint32 prim_offset;
    uint32 flags, converted, n_idx, n_idx1, n_idx2, type, step;
    MODEL_PRIM_PREP prep;
    MODEL_SOURCE_PRIM *prim;
    MODEL_SOURCE_MULTI_INDEX *indexed;
    MODEL_SOURCE_G3 *prim_g3;
    MODEL_SOURCE_GT3 *prim_gt3;
    FUNCTION_MARKER(0x8001A640u, "SLUS_005.10");
    if (((uintptr)asset.data & 3u) != 0 || (animation.data != NULL && (((uintptr)animation.data & 3u) != 0 || animation.bytes < 4u)))
        game_fatal("Unaligned resource input");
    header = (const RESOURCE_BIN *)resource_data_at(asset, 0, 1, sizeof(*header));
    model_table = (const uint32 *)resource_data_at(asset, header->model_table_reference, header->model_count, sizeof(*model_table));
    shape_table = (const uint32 *)resource_data_at(asset, header->col_shape_table_reference, header->col_shape_count, sizeof(*shape_table));
    material_table = (const uint32 *)resource_data_at(asset, header->material_table_reference, header->material_count, sizeof(*material_table));
    resource = resource_array(1, sizeof(*resource));
    resource->bin = asset;
    resource->animation = animation;
    resource->model_count = header->model_count;
    resource->col_shape_count = header->col_shape_count;
    resource->material_count = header->material_count;
    resource->template_count = header->template_count;
    resource->templates = (OBJECT_TEMPLATE *)resource_data_at(asset, sizeof(*header), header->template_count, sizeof(OBJECT_TEMPLATE));
    resource->models = resource_array(resource->model_count, sizeof(*resource->models));
    resource->col_shapes = resource_array(resource->col_shape_count, sizeof(*resource->col_shapes));
    resource->material_images = resource_array(resource->material_count, sizeof(*resource->material_images));
    resource->materials = resource_array(resource->material_count, sizeof(*resource->materials));
    for (idx = 0; idx < resource->model_count; ++idx)
    {
        offset = model_table[idx];
        if (offset > asset.bytes - header->model_table_reference)
            game_fatal("Invalid model offset");
        part_offset = header->model_table_reference + offset;
        part = (const MODEL_PART *)resource_data_at(asset, part_offset, 1, sizeof(*part));
        resource->models[idx].rec = part;
        if (part->vertex_reference > asset.bytes - part_offset || part->n_reference > asset.bytes - part_offset || part->prim_reference > asset.bytes - part_offset)
            game_fatal("Invalid model data offset");
        resource->models[idx].vertices = (SVECTOR *)resource_data_at(asset, part_offset + part->vertex_reference, part->vertex_count, sizeof(SVECTOR));
        resource->models[idx].ns = (SVECTOR *)resource_data_at(asset, part_offset + part->n_reference, part->n_count, sizeof(SVECTOR));
        prim_offset = part_offset + part->prim_reference;
        resource->models[idx].prims = (MODEL_SOURCE_PRIM *)resource_data_at(asset, prim_offset, 0, 1);
        prim_count = part->prim_count;
        prim_idx = 0u;
        while (prim_idx < prim_count)
        {
            prim = (MODEL_SOURCE_PRIM *)resource_data_at(asset, prim_offset, 1, sizeof(*prim));
            flags = prim->color.code;
            converted = ((flags & 15u) << 2u) | ((flags & 0x80u) ? 0x40u : 0u);
            if ((flags & 0x10u) != 0u)
                converted |= 2u;
            if ((flags & 0x40u) != 0u)
                converted |= 0x80u;
            vertex_idx0 = prim->vertex[0];
            vertex_idx1 = prim->vertex[1];
            vertex_idx2 = prim->vertex[2];
            prim->color.code = converted;
            type = (converted >> 2u) & 15u;
            prim->vertex[0] = vertex_idx0 << 3u;
            prim->vertex[1] = vertex_idx1 << 3u;
            prim->vertex[2] = vertex_idx2 << 3u;
            prep = model_prim_formats[type].prep;
            switch (prep)
            {
                case MODEL_PREP_GT3:
                    prim_gt3 = (MODEL_SOURCE_GT3 *)resource_data_at(asset, prim_offset, 1, sizeof(*prim_gt3));
                    prim_gt3->colors[1].code = 0x34u;
                    prim_gt3->colors[0].code = 0x34u;
                    break;
                case MODEL_PREP_G3:
                    prim_g3 = (MODEL_SOURCE_G3 *)resource_data_at(asset, prim_offset, 1, sizeof(*prim_g3));
                    prim_g3->colors[1].code = 0x30u;
                    prim_g3->colors[0].code = 0x30u;
                    break;
                case MODEL_PREP_INDEX3:
                    n_idx = prim->argument.idx;
                    prim->argument.idx = n_idx << 3u;
                    break;
                case MODEL_PREP_INDEX3_5:
                    indexed = (MODEL_SOURCE_MULTI_INDEX *)resource_data_at(asset, prim_offset, 1, sizeof(*indexed));
                    n_idx0 = indexed->extra_idx[0];
                    n_idx1 = indexed->extra_idx[1];
                    n_idx2 = indexed->extra_idx[2];
                    indexed->extra_idx[0] = n_idx0 << 3u;
                    indexed->extra_idx[1] = n_idx1 << 3u;
                    indexed->extra_idx[2] = n_idx2 << 3u;
                    break;
                case MODEL_PREP_SET_BIT0:
                    prim_code = prim->color.code;
                    prim->color.code = prim_code | 1u;
                    break;
                case MODEL_PREP_SKIP_WORDS:
                    run_count = prim->argument.run_count;
                    prim_offset += run_count << 2u;
                    break;
                case MODEL_PREP_NONE:
                    break;
            }
            flags = prim->color.code;
            step = model_prim_formats[(flags & 0x3Cu) >> 2].src_size;
            prim_count = part->prim_count;
            prim_idx += 1u;
            prim_offset += step;
        }
    }
    for (idx = 0; idx < resource->col_shape_count; ++idx)
    {
        offset = shape_table[idx];
        if (offset > asset.bytes - header->col_shape_table_reference)
            game_fatal("Invalid collision data offset");
        offset += header->col_shape_table_reference;
        resource->col_shapes[idx].recs = (const COLLISION_SHAPE *)resource_data_at(asset, offset, 1, sizeof(COLLISION_SHAPE));
        resource->col_shapes[idx].bytes = asset.bytes - offset;
    }
    for (idx = 0; idx < resource->material_count; ++idx)
    {
        offset = material_table[idx];
        if (offset > asset.bytes - header->material_table_reference)
            game_fatal("Invalid material offset");
        offset += header->material_table_reference;
        resource->material_images[idx].data = resource_data_at(asset, offset, 0, 1);
        resource->material_images[idx].bytes = asset.bytes - offset;
    }
    return resource;
}

void resource_cache_materials(RESOURCE *resource)
{
    uint32 idx;
    FUNCTION_MARKER(0x8001A91Cu, "SLUS_005.10");
    for (idx = 0; idx < resource->material_count; ++idx)
        (void)resource_acquire_tex(resource, idx & 0xFFFFu);
}

uint32 resource_clear_materials(RESOURCE *resource)
{
    uint32 idx = 0, val = 0;
    FUNCTION_MARKER(0x8001A994u, "SLUS_005.10");
    while (idx < resource->material_count)
    {
        (void)tex_release(&resource->materials[idx]);
        ++idx;
        val = idx < resource->material_count;
    }
    return val;
}

static uint32 resource_free_desc(RESOURCE *resource)
{
    uint32 result;
    FUNCTION_MARKER(0x8001AA0Cu, "SLUS_005.10");
    result = resource_clear_materials(resource);
    free(resource->models);
    free(resource->col_shapes);
    free(resource->material_images);
    free(resource->materials);
    free(resource);
    return result;
}

uint32 resource_destroy(RESOURCE *resource)
{
    RESOURCE_DATA bin = resource->bin;
    uint32 result;
    FUNCTION_MARKER(0x8001AA38u, "SLUS_005.10");
    free(resource->animation.data);
    if (resource->sound_bank != 0)
        audio_bank_destroy(resource->sound_bank);
    result = resource_free_desc(resource);
    free(bin.data);
    return result;
}

RESOURCE_DATA resource_animation_stream(RESOURCE *resource, uint32 idx)
{
    RESOURCE_DATA result = {0};
    const uint32 *table;
    uint32 offset;
    FUNCTION_MARKER(0x8001AB98u, "SLUS_005.10");
    if (resource->animation.data == NULL)
        return result;
    idx &= 0xFFFFu;
    table = (const uint32 *)resource_data_at(resource->animation, 4, idx + 1, sizeof(uint32));
    offset = table[idx];
    if (offset == 0)
        return result;
    result.data = resource_data_at(resource->animation, offset, 1, 1);
    result.bytes = resource->animation.bytes - offset;
    return result;
}

TEXTURE *resource_get_tex(RESOURCE *resource, uint32 idx)
{
    TEXTURE *tex;
    RESOURCE_DATA image;
    FUNCTION_MARKER(0x8001B36Cu, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->material_count)
        game_fatal("Invalid material index");
    tex = &resource->materials[idx];
    if (tex->ready == 0)
    {
        image = resource->material_images[idx];
        tex_load_data(image.data, image.bytes, tex);
    }
    return tex;
}

TEXTURE *resource_acquire_tex(RESOURCE *resource, uint32 idx)
{
    TEXTURE *tex;
    RESOURCE_DATA image;
    uint32 count;
    FUNCTION_MARKER(0x8001B3D4u, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->material_count)
        game_fatal("Invalid material index");
    tex = &resource->materials[idx];
    count = tex->ready + 1u;
    tex->ready = count;
    if ((count & 0xFFFFu) == 1u)
    {
        image = resource->material_images[idx];
        tex_load_data(image.data, image.bytes, tex);
    }
    return tex;
}

const OBJECT_TEMPLATE *resource_find_child_template(RESOURCE *resource, uint32 idx, uint32 kind)
{
    const OBJECT_TEMPLATE *parent;
    FUNCTION_MARKER(0x8001AFFCu, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->template_count)
        game_fatal("Invalid template index");
    parent = &resource->templates[idx];
    return resource_find_sibling_template(resource, parent->child, kind & 0xFFFFu);
}

static const OBJECT_TEMPLATE *resource_find_sibling_template(RESOURCE *resource, uint32 idx, uint32 kind)
{
    const OBJECT_TEMPLATE *entry;
    FUNCTION_MARKER(0x8001AFA0u, "SLUS_005.10");
    idx &= 0xFFFFu;
    kind &= 0xFFFFu;
    while (idx != 0xFFFFu)
    {
        if (idx >= resource->template_count)
            game_fatal("Invalid sibling template index");
        entry = &resource->templates[idx];
        if (entry->model == kind)
            return entry;
        idx = entry->next;
    }
    return NULL;
}

static const OBJECT_TEMPLATE *object_find_material_template(const OBJECT *object)
{
    RESOURCE *resource;
    uint32 idx;
    const OBJECT_TEMPLATE *node;
    FUNCTION_MARKER(0x8001B1F8u, "SLUS_005.10");
    resource = object->resource;
    idx = object->template_idx;
    if (idx >= resource->template_count)
        game_fatal("Invalid material template parent index");
    node = &resource->templates[idx];
    idx = node->child;
    while (idx != 0xFFFFu)
    {
        if (idx >= resource->template_count)
            game_fatal("Invalid material template index");
        node = &resource->templates[idx];
        if ((node->model >> 12) == 11u)
            return node;
        idx = node->next;
    }
    return NULL;
}

TEXTURE *object_acquire_hud_tex(const OBJECT *object)
{
    const OBJECT_TEMPLATE *entry;
    RESOURCE *owner;
    const RESOURCE_MODEL *model;
    const MODEL_SOURCE_TEXTURED *prim;
    TEXTURE *tex;
    uint32 idx, prim_offset, material_base, material_idx;
    FUNCTION_MARKER(0x8001B270u, "SLUS_005.10");
    entry = object_find_material_template(object);
    if (entry == NULL)
        return NULL;
    owner = object->resource;
    idx = entry->model;
    if ((idx & 0xFFFu) >= owner->model_count)
        game_fatal("Invalid HUD texture model");
    model = &owner->models[idx & 0xFFFu];
    prim_offset = (uint32)((const uint8 *)model->prims - owner->bin.data);
    prim = (const MODEL_SOURCE_TEXTURED *)resource_data_at(owner->bin, prim_offset, 1, sizeof(*prim));
    material_idx = prim->material & 0x3FFFu;
    material_base = model->rec->material_base;
    tex = resource_acquire_tex(owner, (material_base + material_idx) & 0xFFFFu);
    tex->page = (uint16)(tex->page | 0x20u);
    return tex;
}

const OBJECT_TEMPLATE *object_find_template(const OBJECT *object, uint32 kind)
{
    RESOURCE *resource;
    const OBJECT_TEMPLATE *parent;
    uint32 idx;
    FUNCTION_MARKER(0x8001B038u, "SLUS_005.10");
    resource = object->resource;
    idx = object->template_idx;
    if (idx >= resource->template_count)
        game_fatal("Invalid object template index");
    parent = &resource->templates[idx];
    return resource_find_sibling_template(resource, parent->child, kind & 0xFFFFu);
}
