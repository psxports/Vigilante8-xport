#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "object_lifecycle.h"
#include "psx.h"
#include "game.h"
#include "movie.h"
#include "bitmap.h"
#include "asset_stream.h"
#include "game_diagnostics.h"
#include "psx_gpu.h"

static const SHELL_LOCATION *shell_quest_location(uint32 character, uint32 stage)
{
    const CAMPAIGN_STAGE *row = campaign_stage(character, stage);
    return shell_location(row->arena);
}

static uint32 shell_map_normalize_pair(const sint16 *input, sint16 *output)
{
    sint32 x = input[0];
    sint32 y = input[1];
    uint32 root = SquareRoot0(((x * x) + (uint32)(y * y)));
    sint32 numerator;
    uint32 quotient;

    x = input[0];
    numerator = ((uint32)x << 12u);
    quotient = root == 0u ? (numerator < 0 ? 1u : 0xFFFFFFFFu) : (uint32)((sint64)numerator / (sint32)root);
    output[0] = (uint16)quotient;
    y = input[1];
    numerator = ((uint32)y << 12u);
    quotient = root == 0u ? (numerator < 0 ? 1u : 0xFFFFFFFFu) : (uint32)((sint64)numerator / (sint32)root);
    output[1] = (uint16)quotient;
    return root;
}

uint32 shell_select_quest(uint32 character)
{
    uint32 bitmap_bytes = 0u;
    uint8 *bitmap_data;
    SCREEN_CAPTURE *heading;
    SCREEN_CAPTURE *raw = NULL;

    FUNCTION_MARKER(0x00003544, "SHELL.DLL");
    uint16 color;

    RESOURCE *model_asset;
    RESOURCE_DATA data, image;
    uint32 stage = 0u, state = 0u, flags, count, val;
    FONT *font;
    VRAM_NODE *saved_rect;
    FONT *name_font;
    FONT *description_font;
    OBJECT *objects[8], *cursor, *marker;
    const CAMPAIGN_STAGE *route, *rec;
    const CAMPAIGN_CHARACTER *table;
    uint32 idx;
    uint32 input;
    sint32 bit;
    uint32 result = 0u;
    uint32 slot;
    const SHELL_LOCATION *level, *prev_level;
    sint32 movement;
    uint32 pos;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rect;
    static POLY_F4 polygon;
    static uint32 polygon_registered;
    uint32 level_idx;
    OBJECT *object;
    uint32 initialized_objects = 0;
    sint32 heading_width, heading_height, rect_x, rect_y;
    sint16 pair[2];
    uint16 first_x, first_y, last_x, last_y;
    sint32 offset_x, offset_y;

    flags = campaign_progress.stage_bits[character];
    if (flags == 0u)
        campaign_progress.stage_bits[character] = (uint8)(1u);
    count = campaign_character(character)->stage_count;
    flags = campaign_progress.stage_bits[character];
    if ((sint32)flags < (sint32)(1u << (count & 31u)))
        stage = 31u - Lzc(flags);
    else
        while ((sint32)stage < (sint32)(count - 1u) && ((flags >> (stage & 31u)) & 1u) != 0u)
            ++stage;
    data.data = asset_read_file("Shell\\Locatns.BIN", &data.bytes);
    if (data.data == NULL)
        game_fatal("Shell\\Locatns.BIN");
    model_asset = resource_create_bin(data);
    bitmap_data = asset_read_file("Shell\\Map.bsd", &bitmap_bytes);
    if (bitmap_data == NULL)
        game_fatal("Shell\\Map.bsd");
    transition_stop(0u);
    SetDispMask(0);
    video_setup_bitmap_disp(0u);
    shell_clear_scr();
    video_setup_bitmap_draw();
    bitmap_draw_img(bitmap_data, bitmap_bytes, 0u, 0u, NULL, 0u);
    free(bitmap_data);
    font = shell_font_create(SHELL_FONT_TITLE, 1u);
    font->tint.r = 124u;
    font->tint.g = 96u;
    font->tint.b = 0u;
    font_draw_aligned(font, shell_menu_text.quest_title, &shell_selection_layout.campaign_title, 0x444Au, 0u, 0u);
    (void)font_destroy(font);
    shell_draw_footer(4u, shell_footer_menu);
    heading_width = shell_selection_layout.campaign_preview.w;
    heading_height = shell_selection_layout.campaign_preview.h;
    heading = scr_capture_create(&shell_selection_layout.campaign_preview, heading_width / 2, heading_height / 2, 0u);
    saved_rect = vram_save_rect(&shell_selection_layout.campaign_description);
    name_font = shell_font_create(SHELL_FONT_MENU, 0u);
    description_font = shell_font_create(SHELL_FONT_DETAIL, 0u);
    idx = 0u;
    while ((sint32)idx < (sint32)model_asset->material_count)
    {
        image = model_asset->material_images[idx];
        if (image.bytes < 8u)
            game_fatal("Invalid location texture header");
        memcpy(&val, image.data + 4u, sizeof(val));
        val |= 16u;
        memcpy(image.data + 4u, &val, sizeof(val));
        ++idx;
    }
    (void)matrix_set_identity(&matrix);
    translation = shell_scene.map_camera;
    (void)TransMatrix(&matrix, &translation);
    (void)lighting_clear_color();
    lighting_set(1u, shell_scene.campaign_light.v, 0xFFFFFFu);
    (void)camera_set(&matrix, 512u);
    if (polygon_registered == 0u)
    {
        if (!gpu_register_packet_range(&polygon, sizeof(polygon)))
        {
            GAME_DEBUG_FPRINTF(stderr, "V8: cannot register route polygon\n");
            abort();
        }
        polygon_registered = 1u;
    }
    polygon.tag = (polygon.tag & 0x00FFFFFFu) | 0x05000000u;
    polygon.rgbc.code = 40u;
    for (idx = 0u; (sint32)idx < (sint32)campaign_character(character)->stage_count; ++idx)
    {
        level = shell_quest_location(character, idx);
        object = object_create_hierarchy(model_asset, level->model, &object_base_type, 0u);
        if (idx >= 8u)
        {
            GAME_DEBUG_FPRINTF(stderr, "V8: route object frame overflow\n");
            abort();
        }
        objects[idx] = object;
        initialized_objects = idx + 1u;
        count = campaign_character(character)->stage_count;
        objects[idx]->pos.x = 0u;
        objects[idx]->pos.y = ((idx * 2u - count + 1u) * 3u) << 11u;
        objects[idx]->pos.z = 0xFFFF8000u;
        (void)object_update_matrix(objects[idx]);
        if (idx != 0u)
        {
            table = campaign_character(character);
            route = &table->stages[idx];
            level_idx = route[-1].arena;
            prev_level = shell_location(level_idx);
            first_x = prev_level->map_x;
            route = &table->stages[idx];
            level_idx = route[-1].arena;
            table = campaign_character(character);
            prev_level = shell_location(level_idx);
            first_y = prev_level->map_y;
            route = &table->stages[idx];
            level_idx = route->arena;
            level = shell_location(level_idx);
            last_x = level->map_x;
            route = &table->stages[idx];
            level_idx = route->arena;
            level = shell_location(level_idx);
            last_y = level->map_y;
            pair[0] = ((uint16)(last_x - first_x));
            pair[1] = ((uint16)(last_y - first_y));
            (void)shell_map_normalize_pair(pair, pair);
            offset_x = pair[1] / 1024;
            offset_y = pair[0] / 1024;
            polygon.p[0].x = (uint16)(first_x + offset_x);
            polygon.p[0].y = (uint16)(first_y - offset_y);
            polygon.p[1].x = (uint16)(first_x - offset_x);
            polygon.p[1].y = (uint16)(first_y + offset_y);
            polygon.p[2].x = (uint16)(last_x + offset_x);
            polygon.p[2].y = (uint16)(last_y - offset_y);
            polygon.p[3].x = (uint16)(last_x - offset_x);
            polygon.p[3].y = (uint16)(last_y + offset_y);
            flags = campaign_progress.stage_bits[character];
            color = (uint16)((sint32)flags < (sint32)(1u << (idx & 31u)) ? 255u : 0xFF00u);
            polygon.rgbc.rgbc = (polygon.rgbc.rgbc & 0xFFFF0000u) | color;
            polygon.rgbc.b = 0u;
            DrawPrimNative(&polygon, sizeof(polygon));
        }
    }
    cursor = object_create_hierarchy(model_asset, 10u, &object_base_type, 0u);
    count = campaign_character(character)->stage_count;
    cursor->pos.x = 0u;
    cursor->pos.y = ((stage * 2u - count + 1u) * 3u) << 11u;
    cursor->pos.z = 0xFFFF8000u;
    (void)object_update_extent(cursor);
    marker = object_create_hierarchy(model_asset, 11u, &object_base_type, 0u);
    marker->pos.x = 0u;
    marker->pos.y = 0u;
    marker->pos.z = 0u;
    (void)object_update_matrix(marker);
    (void)object_update_extent(marker);
frame:
    (void)video_swap_buffer();
    if (state == 0u)
    {
        table = campaign_character(character);
        route = &table->stages[stage];
        level = shell_location(route->arena);
        rect.x = ((uint16)(level->map_x - 16u));
        route = &table->stages[stage];
        level = shell_location(route->arena);
        rect.y = ((uint16)(level->map_y - 16u));
        rect.w = 32;
        rect.h = 32;
        flags = campaign_progress.stage_bits[character] >> (stage & 31u);
        raw = scr_capture_create(&rect, 16u, 16u, 0xFFFFFFFFu);
        video_setup_bitmap_draw();
        rect_x = shell_selection_layout.campaign_description.x;
        rect_y = shell_selection_layout.campaign_description.y;
        (void)vram_blit(saved_rect, rect_x, rect_y);
        level = shell_quest_location(character, stage);
        font_draw_aligned(name_font, level->name, &shell_selection_layout.campaign_description, 2u, 0u, 0u);
        level = shell_quest_location(character, stage);
        font_draw_aligned(description_font, level->region, &shell_selection_layout.campaign_description, 6u, 0u, 0u);
        video_draw_solid_rect(&shell_selection_layout.campaign_status, 0u);
        font_draw_aligned(name_font, flags == 0u ? shell_menu_text.quest_status[0] : (flags == 1u ? shell_menu_text.quest_status[1] : ((flags & 1u) != 0u ? shell_menu_text.quest_status[2] : shell_menu_text.quest_status[3])), &shell_selection_layout.campaign_status, 2u, 0u, 0u);
        ++state;
        marker->rotation.y = 0u;
    }
    if (state == 1u)
    {
        count = campaign_character(character)->stage_count;
        pos = cursor->pos.y;
        val = (((stage * 2u - count + 1u) * 3u) << 11u) - pos;
        movement = (sint32)val / 16;
        cursor->pos.y = pos + movement;
        if (movement == 0)
            ++state;
        (void)object_update_matrix(cursor);
        (void)model_draw_prepare();
        scr_capture_draw(heading, 0u);
        (void)render_object(cursor);
        for (idx = 0u; (sint32)idx < (sint32)campaign_character(character)->stage_count; ++idx)
        {
            flags = campaign_progress.stage_bits[character];
            val = (sint32)flags < (sint32)(1u << (idx & 31u)) ? 0u : 128u;
            SetBackColor(val, val, val);
            if (idx >= initialized_objects)
            {
                GAME_DEBUG_FPRINTF(stderr, "V8: uninitialized route object frame entry\n");
                abort();
            }
            render_node_tree(objects[idx], &camera_view.view);
        }
        DrawOTag(video_state.ordering + 4095u);
        DrawSync(0);
        result = scr_capture_restore(heading);
        video_select_buffer(video_state.ot_buffer_idx);
    }
    if (state == 1u || state == 2u)
    {
        marker->rotation.y = (uint16)((uint16)marker->rotation.y + 64u);
        (void)object_update_matrix(marker);
        scr_capture_draw(raw, 0u);
        (void)render_object(marker);
        DrawOTag(video_state.ordering + 4095u);
        DrawSync(0);
        VSync(0);
        result = scr_capture_restore(raw);
    }
    (void)input_poll();
    SetDispMask(1);
    input = input_buttons.pad[0];
    if ((input & 0x58D00000u) != 0u)
    {
        audio_play_effect(1u, shell_session.sound_bank, (input & 0x50000000u) != 0u ? 9u : 0u);
        scr_capture_draw(raw, 0u);
        result = scr_capture_restore(raw);
        state = 0u;
        (void)scr_capture_destroy(raw, result);
        input = input_buttons.pad[0];
        if ((input & 0x40000000u) != 0u && (sint32)stage < (sint32)(campaign_character(character)->stage_count - 1u))
            ++stage;
        if ((input_buttons.pad[0] & 0x10000000u) != 0u && stage != 0u)
            --stage;
    }
    SetDispMask(1);
    if ((input_buttons.pad[0] & 0x08400000u) != 0u)
    {
        flags = campaign_progress.stage_bits[character];
        bit = 1u << (stage & 31u);
        if ((sint32)flags < bit)
            (void)audio_start_effect(1u, shell_session.sound_bank, 11u);
        if ((input_buttons.pad[0] & 0x08400000u) != 0u && campaign_progress.stage_bits[character] >= bit)
            goto cleanup;
    }
    if ((input_buttons.pad[0] & 0x00900000u) == 0u)
        goto frame;
cleanup:
    input = input_buttons.pad[0];
    result = audio_start_effect(1u, shell_session.sound_bank, (input & 0x08400000u) != 0u ? 7u : 0u);
    result = vram_release(saved_rect, result);
    result = scr_capture_destroy(heading, result);
    idx = 0u;
    count = campaign_character(character)->stage_count;
    result = count;
    if ((sint32)count > 0)
    {
        do
        {
            if (idx >= initialized_objects)
            {
                GAME_DEBUG_FPRINTF(stderr, "V8: uninitialized route cleanup frame entry\n");
                abort();
            }
            (void)object_destroy_tree(objects[idx]);
            count = campaign_character(character)->stage_count;
            ++idx;
            result = (sint32)idx < (sint32)count;
        } while (result != 0u);
    }
    object_destroy_tree(cursor);
    object_destroy_tree(marker);
    resource_destroy(model_asset);
    (void)font_destroy(name_font);
    (void)font_destroy(description_font);
    (void)video_select_buffer(video_state.ot_buffer_idx);
    match_state.campaign_stage = stage;
    slot = 0u;
    idx = 0u;
    for (;;)
    {
        rec = campaign_stage(character, stage);
        if ((sint32)idx >= rec->spawn_count)
            break;
        val = (rec->spawns[idx].kind);
        if (val != 0xFFFFFFFFu)
        {
            match_state.cars[2 + slot] = (uint8)(val & 127u);
            match_state.opponent_flags[slot] = (uint8)(1u);
            ++slot;
        }
        ++idx;
        if (slot >= 6u)
            break;
    }
    while (slot < 6u)
    {
        match_state.cars[2 + slot] = (uint8)(255u);
        ++slot;
    }
    return campaign_stage(character, stage)->arena;
}
