#include <stdlib.h>

#include "game.h"
#include "resource.h"
#include "object.h"
#include "asset_stream.h"

RESOURCE *res_library[RESOURCE_LIBRARY_CAPACITY];

/* references in file records stay relative; runtime views belong to the resource */
static const OBJECT_TEMPLATE *res_find_sibling_template(RESOURCE *res, uint32 idx, uint32 kind);

static uint8 *res_data_at(RESOURCE_DATA data, uint32 offset, uint32 count, uint32 stride)
{
    XASSERT(((((data.data != NULL) && (offset <= data.bytes)) && (stride != 0)) && (count <= (data.bytes - offset) / stride)) && ((stride <= 1) || ((offset & 3) == 0)));
    return data.data + offset;
}

static void *res_array(uint32 count, size_t stride)
{
    void *array = calloc(count, stride);
    XASSERT((count == 0) || (array != NULL));
    return array;
}

RESOURCE *res_create_bin(RESOURCE_DATA asset)
{
    FUNCTION_MARKER(0x8001A8FC, "SLUS_005.10");
    return res_create(asset, (RESOURCE_DATA){NULL, 0});
}

RESOURCE *res_read_stream(uint32 bytes, uint32 prepare)
{
    RESOURCE_DATA asset = {NULL, 0}, anim = {NULL, 0};
    SOUND_BANK *sound = NULL;
    RESOURCE *object;
    uint32 size, tag;
    uint32 header[2];
    FUNCTION_MARKER(0x8002263C, "SLUS_005.10");
    while (bytes != 0)
    {
        size = asset_read_chunk_header(header, &bytes);
        tag = header[0] >> 24 | header[0] >> 8 & 0xFF00 | header[0] << 8 & 0xFF0000 | header[0] << 24;
        if (tag == 0x42494E20)
        {
            asset.bytes = size;
            asset.data = malloc(size);
            XASSERT((size == 0) || (asset.data != NULL));
            asset_read_stream(asset.data, size);
        }
        else if (tag == 0x414E4D20)
        {
            anim.bytes = size;
            anim.data = malloc(size);
            XASSERT((size == 0) || (anim.data != NULL));
            asset_read_stream(anim.data, size);
        }
        else if (tag == 0x534E4420)
        {
            size += asset_stream_tell();
            sound = audio_bank_read_stream();
            asset_seek_stream(size, 0);
        }
    }
    object = res_create(asset, anim);
    if (prepare != 0)
        res_cache_materials(object);
    if (sound != 0)
        object->sound_bank = sound;
    return object;
}

RESOURCE *res_create(RESOURCE_DATA asset, RESOURCE_DATA anim)
{
    RESOURCE *res;
    const RESOURCE_BIN *header;
    const MODEL_PART *part;
    const uint32 *model_table, *shape_table, *material_table;
    uint32 idx, offset, part_offset, prim_count, prim_idx;
    uint32 prim_offset;
    uint32 flags, converted;
    MODEL_PRIM_PREP prep;
    MODEL_SOURCE_PRIM *prim;
    MODEL_SOURCE_MULTI_INDEX *indexed;
    MODEL_SOURCE_G3 *prim_g3;
    MODEL_SOURCE_GT3 *prim_gt3;
    FUNCTION_MARKER(0x8001A640, "SLUS_005.10");
    XASSERT((((uintptr)asset.data & 3u) == 0) && ((anim.data == NULL) || ((((uintptr)anim.data & 3u) == 0) && (anim.bytes >= 4))));
    header = (const RESOURCE_BIN *)res_data_at(asset, 0, 1, sizeof(*header));
    model_table = (const uint32 *)res_data_at(asset, header->model_table_reference, header->model_count, sizeof(*model_table));
    shape_table = (const uint32 *)res_data_at(asset, header->col_shape_table_reference, header->col_shape_count, sizeof(*shape_table));
    material_table = (const uint32 *)res_data_at(asset, header->material_table_reference, header->material_count, sizeof(*material_table));
    res = res_array(1, sizeof(*res));
    res->bin = asset;
    res->anim = anim;
    res->model_count = header->model_count;
    res->col_shape_count = header->col_shape_count;
    res->material_count = header->material_count;
    res->template_count = header->template_count;
    res->templates = (OBJECT_TEMPLATE *)res_data_at(asset, sizeof(*header), header->template_count, sizeof(OBJECT_TEMPLATE));
    res->models = res_array(res->model_count, sizeof(*res->models));
    res->col_shapes = res_array(res->col_shape_count, sizeof(*res->col_shapes));
    res->material_images = res_array(res->material_count, sizeof(*res->material_images));
    res->materials = res_array(res->material_count, sizeof(*res->materials));
    for (idx = 0; idx < res->model_count; ++idx)
    {
        offset = model_table[idx];
        XASSERT(offset <= asset.bytes - header->model_table_reference);
        part_offset = header->model_table_reference + offset;
        part = (const MODEL_PART *)res_data_at(asset, part_offset, 1, sizeof(*part));
        res->models[idx].rec = part;
        XASSERT(((part->vertex_reference <= asset.bytes - part_offset) && (part->n_reference <= asset.bytes - part_offset)) && (part->prim_reference <= asset.bytes - part_offset));
        res->models[idx].vertices = (SVECTOR *)res_data_at(asset, part_offset + part->vertex_reference, part->vertex_count, sizeof(SVECTOR));
        res->models[idx].ns = (SVECTOR *)res_data_at(asset, part_offset + part->n_reference, part->n_count, sizeof(SVECTOR));
        prim_offset = part_offset + part->prim_reference;
        res->models[idx].prims = (MODEL_SOURCE_PRIM *)res_data_at(asset, prim_offset, 0, 1);
        prim_count = part->prim_count;
        prim_idx = 0;
        while (prim_idx < prim_count)
        {
            prim = (MODEL_SOURCE_PRIM *)res_data_at(asset, prim_offset, 1, sizeof(*prim));
            flags = prim->color.code;
            converted = (flags & 15) << 2 | ((flags & 0x80) ? 0x40 : 0);
            if ((flags & 0x10) != 0)
                converted |= 2;
            if ((flags & 0x40) != 0)
                converted |= 0x80;
            prim->color.code = converted;
            prim->vertex[0] = (uint32)prim->vertex[0] << 3;
            prim->vertex[1] = (uint32)prim->vertex[1] << 3;
            prim->vertex[2] = (uint32)prim->vertex[2] << 3;
            prep = model_prim_formats[(converted >> 2 & 15)].prep;
            switch (prep)
            {
                case MODEL_PREP_GT3:
                    prim_gt3 = (MODEL_SOURCE_GT3 *)res_data_at(asset, prim_offset, 1, sizeof(*prim_gt3));
                    prim_gt3->colors[1].code = 0x34;
                    prim_gt3->colors[0].code = 0x34;
                    break;
                case MODEL_PREP_G3:
                    prim_g3 = (MODEL_SOURCE_G3 *)res_data_at(asset, prim_offset, 1, sizeof(*prim_g3));
                    prim_g3->colors[1].code = 0x30;
                    prim_g3->colors[0].code = 0x30;
                    break;
                case MODEL_PREP_INDEX3:
                    prim->argument.idx = (uint32)prim->argument.idx << 3;
                    break;
                case MODEL_PREP_INDEX3_5:
                    indexed = (MODEL_SOURCE_MULTI_INDEX *)res_data_at(asset, prim_offset, 1, sizeof(*indexed));
                    indexed->extra_idx[0] = (uint32)indexed->extra_idx[0] << 3;
                    indexed->extra_idx[1] = (uint32)indexed->extra_idx[1] << 3;
                    indexed->extra_idx[2] = (uint32)indexed->extra_idx[2] << 3;
                    break;
                case MODEL_PREP_SET_BIT0:
                    prim->color.code |= 1;
                    break;
                case MODEL_PREP_SKIP_WORDS:
                    prim_offset += (uint32)prim->argument.run_count << 2;
                    break;
                case MODEL_PREP_NONE:
                    break;
            }
            prim_count = part->prim_count;
            prim_idx += 1;
            prim_offset += model_prim_formats[((uint32)prim->color.code & 0x3C) >> 2].src_size;
        }
    }
    for (idx = 0; idx < res->col_shape_count; ++idx)
    {
        offset = shape_table[idx];
        XASSERT(offset <= asset.bytes - header->col_shape_table_reference);
        offset += header->col_shape_table_reference;
        res->col_shapes[idx].recs = (const COLLISION_SHAPE *)res_data_at(asset, offset, 1, sizeof(COLLISION_SHAPE));
        res->col_shapes[idx].bytes = asset.bytes - offset;
    }
    for (idx = 0; idx < res->material_count; ++idx)
    {
        offset = material_table[idx];
        XASSERT(offset <= asset.bytes - header->material_table_reference);
        offset += header->material_table_reference;
        res->material_images[idx].data = res_data_at(asset, offset, 0, 1);
        res->material_images[idx].bytes = asset.bytes - offset;
    }
    return res;
}

void res_cache_materials(RESOURCE *res)
{
    uint32 idx;
    FUNCTION_MARKER(0x8001A91C, "SLUS_005.10");
    for (idx = 0; idx < res->material_count; ++idx)
    {
        res_acquire_tex(res, idx & 0xFFFF);
    }
}

uint32 res_clear_materials(RESOURCE *res)
{
    uint32 idx = 0, val = 0;
    FUNCTION_MARKER(0x8001A994, "SLUS_005.10");
    while (idx < res->material_count)
    {
        tex_release(&res->materials[idx]);
        ++idx;
        val = idx < res->material_count;
    }
    return val;
}

static uint32 res_free_desc(RESOURCE *res)
{
    uint32 result;
    FUNCTION_MARKER(0x8001AA0C, "SLUS_005.10");
    result = res_clear_materials(res);
    free(res->models);
    free(res->col_shapes);
    free(res->material_images);
    free(res->materials);
    free(res);
    return result;
}

uint32 res_destroy(RESOURCE *res)
{
    RESOURCE_DATA bin = res->bin;
    uint32 result;
    FUNCTION_MARKER(0x8001AA38, "SLUS_005.10");
    free(res->anim.data);
    if (res->sound_bank != 0)
        audio_bank_destroy(res->sound_bank);
#if USE_NET
    if (res->engine_bank != NULL)
        audio_bank_destroy(res->engine_bank);
#endif
    result = res_free_desc(res);
    free(bin.data);
    return result;
}

RESOURCE_DATA res_anim_stream(RESOURCE *res, uint32 idx)
{
    RESOURCE_DATA result = {0};
    const uint32 *table;
    uint32 offset;
    FUNCTION_MARKER(0x8001AB98, "SLUS_005.10");
    if (res->anim.data == NULL)
        return result;
    idx &= 0xFFFF;
    table = (const uint32 *)res_data_at(res->anim, 4, idx + 1, sizeof(uint32));
    offset = table[idx];
    if (offset == 0)
        return result;
    result.data = res_data_at(res->anim, offset, 1, 1);
    result.bytes = res->anim.bytes - offset;
    return result;
}

TEXTURE *res_get_tex(RESOURCE *res, uint32 idx)
{
    TEXTURE *tex;
    RESOURCE_DATA image;
    FUNCTION_MARKER(0x8001B36C, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->material_count);
    tex = &res->materials[idx];
    if (tex->ready == 0)
    {
        image = res->material_images[idx];
        tex_load_data(image.data, image.bytes, tex);
    }
    return tex;
}

TEXTURE *res_acquire_tex(RESOURCE *res, uint32 idx)
{
    TEXTURE *tex;
    RESOURCE_DATA image;
    uint32 count;
    FUNCTION_MARKER(0x8001B3D4, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->material_count);
    tex = &res->materials[idx];
#if USE_NET
    // snapshot models must not wrap a resident texture into a reload
    if (input_players_active() && tex->ready == 0xFFFF)
        return tex;
#endif
    count = tex->ready + 1;
    tex->ready = count;
    if ((count & 0xFFFF) == 1)
    {
        image = res->material_images[idx];
        tex_load_data(image.data, image.bytes, tex);
    }
    return tex;
}

const OBJECT_TEMPLATE *res_find_child_template(RESOURCE *res, uint32 idx, uint32 kind)
{
    const OBJECT_TEMPLATE *parent;
    FUNCTION_MARKER(0x8001AFFC, "SLUS_005.10");
    idx &= 0xFFFF;
    XASSERT(idx < res->template_count);
    parent = &res->templates[idx];
    return res_find_sibling_template(res, parent->child, kind & 0xFFFF);
}

static const OBJECT_TEMPLATE *res_find_sibling_template(RESOURCE *res, uint32 idx, uint32 kind)
{
    const OBJECT_TEMPLATE *entry;
    FUNCTION_MARKER(0x8001AFA0, "SLUS_005.10");
    idx &= 0xFFFF;
    kind &= 0xFFFF;
    while (idx != 0xFFFF)
    {
        XASSERT(idx < res->template_count);
        entry = &res->templates[idx];
        if (entry->model == kind)
            return entry;
        idx = entry->next;
    }
    return NULL;
}

static const OBJECT_TEMPLATE *object_find_material_template(const OBJECT *object)
{
    RESOURCE *res;
    uint32 idx;
    const OBJECT_TEMPLATE *node;
    FUNCTION_MARKER(0x8001B1F8, "SLUS_005.10");
    res = object->res;
    idx = object->tpl;
    XASSERT(idx < res->template_count);
    node = &res->templates[idx];
    idx = node->child;
    while (idx != 0xFFFF)
    {
        XASSERT(idx < res->template_count);
        node = &res->templates[idx];
        if (node->model >> 12 == 11)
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
    uint32 idx, prim_offset;
    FUNCTION_MARKER(0x8001B270, "SLUS_005.10");
    entry = object_find_material_template(object);
    if (entry == NULL)
        return NULL;
    owner = object->res;
    idx = entry->model;
    XASSERT((idx & 0xFFF) < owner->model_count);
    model = &owner->models[idx & 0xFFF];
    prim_offset = (uint32)((const uint8 *)model->prims - owner->bin.data);
    prim = (const MODEL_SOURCE_TEXTURED *)res_data_at(owner->bin, prim_offset, 1, sizeof(*prim));
    tex = res_acquire_tex(owner, model->rec->material_base + (prim->material & 0x3FFF) & 0xFFFF);
    tex->page = (uint16)(tex->page | 0x20);
    return tex;
}

const OBJECT_TEMPLATE *object_find_template(const OBJECT *object, uint32 kind)
{
    RESOURCE *res;
    const OBJECT_TEMPLATE *parent;
    uint32 idx;
    FUNCTION_MARKER(0x8001B038, "SLUS_005.10");
    res = object->res;
    idx = object->tpl;
    XASSERT(idx < res->template_count);
    parent = &res->templates[idx];
    return res_find_sibling_template(res, parent->child, kind & 0xFFFF);
}
