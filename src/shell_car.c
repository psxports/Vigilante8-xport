#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "game_diagnostics.h"
#include "xport.h"
#include "psx_gpu.h"
#include "object_lifecycle.h"
#include "psx.h"
#include "game.h"
#include "asset_stream.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "xport_trace.h"

static void shell_draw_opponents(const SHELL_IMAGE_SOURCE *resource, uint32 excluded, uint32 count, const PSX_RECT *rects);

uint32 shell_clear_scr(void)
{
    FUNCTION_MARKER(0x0000223C, "SHELL.DLL");
    video_draw_solid_rect(&shell_scr_rect, 0);
    return 0;
}

static uint32 shell_load_vehicle_models(void)
{
    FUNCTION_MARKER(0x00002264, "SHELL.DLL");
    uint8 *allocation;
    uint32 header[2], remaining = 0, dst = 0, tag;
    if (!asset_stream_open("Shell\\Vehicles.exp"))
        game_fatal("Shell\\Vehicles.exp");
    (void)asset_read_chunk(header, &remaining);
    remaining = header[1];
    if (header[1] != 0)
    {
        do
        {
            allocation = asset_read_chunk(header, &remaining);
            if (allocation != 0)
                free(allocation);
            else
            {
                tag = ((header[0] >> 24) & 255) | ((header[0] >> 8) & 0xFF00) | ((header[0] & 0xFF00) << 8) | (header[0] << 24);
                if (tag == 0x584F4246)
                {
                    if (dst >= RESOURCE_LIBRARY_CAPACITY)
                        game_fatal("Too many Shell vehicle resources");
                    resource_library[dst] = resource_read_stream(header[1], 0);
                    ++dst;
                }
            }
        } while (remaining != 0);
    }
    return asset_close_stream();
}

static uint32 shell_free_vehicle_models(void)
{
    FUNCTION_MARKER(0x00002334u, "SHELL.DLL");
    RESOURCE *object;
    uint32 idx;
    for (idx = 0u; idx < 14u; ++idx)
    {
        object = resource_library[idx];
        if (object != 0u)
            resource_destroy(object);
    }
    return 0u;
}

static void shell_draw_stat_bar(uint32 x, uint32 y, uint32 width, uint32 filled, SPRITE_PACKET *background, SPRITE_PACKET *foreground)
{
    int split = (sint32)filled < (sint32)width;
    FUNCTION_MARKER(0x00004C88u, "SHELL.DLL");
    foreground->spr.p[0].xy.x = (sint16)x;
    foreground->spr.p[0].xy.y = (sint16)y;
    foreground->spr.w = (sint16)(split ? filled : width);
    DrawPrimNative(foreground, sizeof(*foreground));
    if (split)
    {
        background->spr.p[0].xy.x = (sint16)(x + filled);
        background->spr.p[0].xy.y = (sint16)y;
        background->spr.w = (sint16)(width - filled);
        DrawPrimNative(background, sizeof(*background));
    }
}

static void set_model_pos(sint32 *dst, const VECTOR *src)
{
    uint32 a = src->vx, b = src->vy, c = src->vz;
    dst[0] = a;
    dst[1] = b;
    dst[2] = c;
}

uint32 shell_select_car(uint32 excluded, uint32 confirm)
{
    SCREEN_CAPTURE *heading;

    SHELL_IMAGE_TABLE resource;
    uint32 entry = 0u;
    FONT *font;
    VEHICLE *vehicle;
    OBJECT *model;
    MODEL *ground;
    const OBJECT_HANDLER *callback;
    FONT *overlay;
    uint32 input, idx, val, result;
    const SHELL_CHARACTER_INFO *info;
    SPRITE_PACKET packet_a, packet_b;
    TEXTURE tex_a, tex_b;
    sint32 bars[3] = {0, 0, 0};
    MATRIX matrix;
    FUNCTION_MARKER(0x00004D24u, "SHELL.DLL");
    shell_image_table_load(&resource, "Shell\\CharSel1.tbl", 20u);
    (void)shell_load_vehicle_models();
    transition_stop(0u);
    SetDispMask(0);
    video_setup_bitmap_disp(0u);
    video_draw_solid_rect(&shell_scr_rect, 0u);
    shell_image_spr(&packet_a, &resource.image[13], &tex_a, 374u, 100u);
    DrawPrimNative(&packet_a, sizeof(packet_a));
    (void)tex_release(&tex_a);
    shell_image_spr(&packet_a, &resource.image[14], &tex_a, 0u, 0u);
    shell_image_spr(&packet_b, &resource.image[15], &tex_b, entry, 0u);
    fallback_tex.page = 256u;
restart:
    video_setup_bitmap_draw();
    font = shell_font_create(SHELL_FONT_TITLE, 1u);

    font->tint.r = 124u;
    font->tint.g = 96u;
    font->tint.b = 0u;
    video_draw_solid_rect(&shell_selection_layout.character_title, 0u);
    font_draw_aligned(font, shell_menu_text.player_title, &shell_selection_layout.character_title, 10u, 0u, 0u);
    (void)font_destroy(font);
    shell_draw_footer(4u, shell_footer_characters);
    (void)lighting_clear_color();
    lighting_set(0u, shell_scene.key_light.v, 0xFFFFFFu);
    (void)matrix_set_identity(&matrix);
    matrix.t[0] = shell_scene.selection_camera.vx;
    matrix.t[1] = shell_scene.selection_camera.vy;
    matrix.t[2] = shell_scene.selection_camera.vz;
    (void)camera_set(&matrix, 512u);
    (void)model_draw_prepare();
select_entry:
    (void)resource_clear_materials(resource_library[13u]);
    heading = scr_capture_create(&shell_selection_layout.character_preview, 184u, 0xFFFFFFECu, 0u);
    scr_capture_draw(heading, 0u);
    idx = entry == 12u ? 72u : ((sint32)entry < 6 ? 68u : 64u);
    bitmap_draw(resource.image[idx / 4u].data, resource.image[idx / 4u].bytes, &heading->saved->area, &heading->saved->area, 0u);
    shell_draw_footer(4u, shell_footer_characters);
    info = &shell_characters[entry];
    {
        uint32 item = info->badge_idx;
        if (item != 255u)
        {
            VRAM_NODE *dst = heading->saved;
            uint32 dx = info->badge_x, dy = info->badge_y;
            const SHELL_IMAGE_SOURCE *badge_image = &resource.image[item];
            uint32 rect_x = (((sint16)(uint16)dst->area.x));
            uint32 rect_y = (((sint16)(uint16)dst->area.y));
            bitmap_draw_img(badge_image->data, badge_image->bytes, rect_x + dx, rect_y + dy, NULL, 0u);
        }
    }
    DrawSync(0);
    VSync(0);
    result = scr_capture_restore(heading);
    (void)scr_capture_destroy(heading, result);
    heading = scr_capture_create(&shell_selection_layout.character_confirm_preview, 184u, 0xFFFFFFECu, 0u);
    overlay = shell_font_create(SHELL_FONT_MENU, 1u);
    video_setup_bitmap_draw();
    video_draw_solid_rect(&shell_selection_layout.character_name, 0u);
    overlay->tint.r = 128u;
    overlay->tint.g = 128u;
    overlay->tint.b = 128u;
    font_draw_aligned(overlay, info->vehicle_name, &shell_selection_layout.character_name, 2u, 0u, 0u);
    font_draw_aligned(overlay, info->name, &shell_selection_layout.character_status, 2u, 0u, 0u);
    overlay->tint.r = 124u;
    overlay->tint.g = 99u;
    overlay->tint.b = 22u;
    font_draw_aligned(overlay, pad_text_glyph_87, &shell_selection_layout.character_name, 0u, 0u, 0u);
    font_draw_aligned(overlay, pad_text_glyph_88, &shell_selection_layout.character_name, 1u, 0u, 0u);
    vehicle = vehicle_create_from_variant(entry & 65535u);
    if ((sint32)entry < 12)
    {
        vehicle->rigid.object.flags = vehicle->rigid.object.flags | 8u;
        ground = model_create_from_table(resource_library[13u], 11u);
        object_create_ground_model(&vehicle->rigid.object, ground);
    }
    set_model_pos(vehicle->rigid.object.pos.v, &shell_scene.vehicle_origin);
    (void)object_update_matrix(&vehicle->rigid.object);
    (void)object_update_extent(&vehicle->rigid.object);
    model = object_create_hierarchy(resource_library[13u], 10u, &object_base_type, 0u);
    model->model->render_flags = 64u;
    model->rotation.x = 0xFC00u;
    set_model_pos(model->pos.v, &shell_scene.marker_origin);
    (void)object_update_extent(model);
    (void)object_update_matrix(model);
    audio_play_effect(1u, shell_session.sound_bank, 4u);
frame:
    (void)video_swap_buffer();
    (void)RotMatrixY(16, &vehicle->rigid.object.transform.sdk);
    callback = vehicle->rigid.object.handler;
    if (callback != NULL)
        (void)object_event(callback, &vehicle->rigid.object, 0, NULL);
    if ((vehicle->rigid.object.flags & 0x01100000u) == 0x00100000u)
    {
        val = vehicle->rigid.mass;
        idx = val <= 5120u ? 3u : (val <= 8192u ? 1u : 2u);
        audio_play_effect(1u, shell_session.sound_bank, idx);
        vehicle->rigid.object.flags = vehicle->rigid.object.flags | 0x01000000u;
    }
    vehicle->rigid.object.transform.t[2] = 0x04000000u;
    vehicle->rigid.object.transform.t[0] = 0x04000000u;
    video_setup_bitmap_draw();
    for (idx = 0u; idx < VEHICLE_DISP_STAT_COUNT; ++idx)
    {
        sint32 delta = ((vehicle_tuning[entry].disp_stats[idx] << 1u) - (uint32)bars[idx]);
        sint32 next = bars[idx] + (uint32)(delta < -1 ? -1 : (delta > 1 ? 1 : delta));
        uint32 half = (next / 2);
        bars[idx] = next;
        shell_draw_stat_bar(408u, 106u + 28u * idx, 98u, half * 5u, &packet_a, &packet_b);
    }

    scr_capture_draw(heading, 0u);
    (void)render_object(&vehicle->rigid.object);
    (void)render_object(model);
    DrawOTag(video_state.ordering + 4095u);
    VSync(0);
    DrawSync(0);
    result = scr_capture_restore(heading);
    (void)input_poll();
    SetDispMask(1);
    input = input_buttons.pad[0];
    if ((input & 0xA8D00000u) == 0u)
        goto frame;
    if (confirm != 0u && (input & 0x08400000u) != 0u)
    {
        val = vehicle->ground_offset;
        vehicle->rigid.object.pos.x = 0x04000000u;
        vehicle->rigid.object.pos.y = 0x002FF800u - val;
        vehicle->rigid.object.pos.z = 0x04000000u;
        vehicle->rigid.object.rotation.y = 1251u;
        (void)object_update_matrix(&vehicle->rigid.object);
        (void)video_swap_buffer();
        scr_capture_draw(heading, 0u);
        (void)render_object(&vehicle->rigid.object);
        (void)render_object(model);
        DrawOTag(video_state.ordering + 4095u);
        DrawSync(0);
        result = scr_capture_restore(heading);
    }
    (void)object_destroy_tree(model);
    (void)resource_clear_materials(vehicle->rigid.object.resource);
    object_destroy(&vehicle->rigid.object);
    result = font_destroy(overlay);
    (void)scr_capture_destroy(heading, result);
    input = input_buttons.pad[0];
    do
    {
        entry = (entry + ((input >> 29u) & 1u) + ((input & 0x80000000u) != 0u ? 12u : 13u)) % 13u;
    } while ((excluded & (1u << (entry & 31u))) != 0u);
    input = input_buttons.pad[0];
    if ((input & 0x08D00000u) == 0u)
        goto select_entry;
    idx = (input & 0x08400000u) != 0u ? shell_characters[entry].confirmation_sound : 0u;
    (void)audio_start_effect(2u, shell_session.sound_bank, idx);
    if (confirm != 0u && (input_buttons.pad[0] & 0x08400000u) != 0u)
    {
        video_setup_bitmap_draw();
        font = shell_font_create(SHELL_FONT_TITLE, 1u);
        font->tint.r = 124u;
        font->tint.g = 96u;
        font->tint.b = 0u;
        video_draw_solid_rect(&shell_selection_layout.character_title, 0u);
        font_draw_aligned(font, shell_menu_text.enemy_title, &shell_selection_layout.character_title, 10u, 0u, 0u);
        (void)font_destroy(font);
        val = 19u;
        shell_draw_opponents(&resource.image[val], 1u << entry, SHELL_SINGLE_OPPONENT_COUNT, shell_single_opponent_rects);
        if ((input_buttons.pad[0] & 0x00100000u) != 0u)
            goto restart;
    }
    shell_image_table_release(&resource);
    shell_free_vehicle_models();
    (void)video_select_buffer(video_state.ot_buffer_idx);
    return entry;
}

static VEHICLE *shell_create_opponent_preview(uint32 slot)
{
    uint32 character, flags, y;
    VEHICLE *object;
    MODEL *mesh;
    character = ((sint8)match_state.cars[2 + slot]) & 0xFFFFu;
    object = vehicle_create_from_variant(character);
    flags = object->rigid.object.flags;
    object->rigid.object.flags = flags | 8u;
    mesh = model_create_from_table(resource_library[13u], 11);
    object_create_ground_model(&object->rigid.object, mesh);
    (void)object_update_extent(&object->rigid.object);
    y = object->rigid.object.pos.y;
    object->rigid.object.pos.z = 0x04000000u;
    object->rigid.object.pos.x = 0x04000000u;
    object->rigid.object.rotation.y = 1251;
    object->rigid.object.pos.y = y + 0x002FF800u;
    (void)object_update_matrix(&object->rigid.object);
    return object;
}

static void shell_draw_opponents(const SHELL_IMAGE_SOURCE *resource, uint32 excluded, uint32 count, const PSX_RECT *rects)
{
    uint32 pad_bits0, pad_bits1, row_height, row_y;
    PSX_RECT label_area = shell_selection_layout.opponent_label_default;
    SCREEN_CAPTURE *preview;

    uint32 idx, scan, candidate, capture_x, capture_y, flags;
    FONT *font;
    VEHICLE *object;
    uint32 val;
    const SOUND_BANK *bank;
    VRAM_NODE *captures[4];
    uint32 pos = 0;
    uint32 slot;
    const PSX_RECT *row;
    uint32 active;
    const uint8 *label;
    const OBJECT_HANDLER *callback;
    uint32 input;
    sint32 dir, changed;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x000042D4u, "SHELL.DLL");
    XASSERT(count > 0 && count <= 4);
    for (idx = 0; idx < 6; ++idx)
    {
        match_state.opponent_flags[idx] = (uint8)(idx < count);
        if (idx < count)
        {
            do
            {
                do
                {
                    candidate = (random_next() * 12u) >> 15;
                } while ((excluded & (1u << candidate)) != 0);
                for (scan = 0; scan < idx; ++scan)
                    if ((sint8)match_state.cars[2 + scan] == (sint32)candidate)
                        break;
            } while (scan < idx);
            match_state.cars[2 + idx] = (uint8)(candidate);
        }
        else
            match_state.cars[2 + idx] = (uint8)(255);
    }
    flags = match_state.cheats;
    if ((flags & 32u) != 0)
        excluded = 0;
    bitmap_draw_img(resource->data, resource->bytes, 0, 0, NULL, 0);
    shell_draw_footer(4, shell_footer_opponents);
    (void)model_draw_prepare();
    (void)matrix_set_identity(&matrix);
    translation.vx = shell_scene.selection_camera.vx;
    translation.vy = shell_scene.selection_camera.vy;
    translation.vz = shell_scene.selection_camera.vz;
    (void)TransMatrix(&matrix, &translation);
    preview = scr_capture_create(rects, 112, 0xFFFFFFF3u, 0xFFFFFFFFu);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    (void)scr_capture_destroy(preview, 0u);
    font->tint.r = 128;
    font->tint.g = 128;
    font->tint.b = 128;
    for (idx = 0; idx < count; ++idx)
    {
        row = &rects[idx];
        row_y = (uint16)row->y;
        row_height = (uint16)row->h;
        label_area.y = ((uint16)(row_y + row_height));
        preview = scr_capture_create(row, 112, 0xFFFFFFF3u, 0xFFFFFFFFu);
        captures[idx] = vram_save_rect(&label_area);
        video_setup_bitmap_draw();
        active = (sint8)match_state.opponent_flags[idx];
        label = shell_menu_text.opponent[active];
        font_draw_aligned(font, label, &label_area, 10, 0, 0);
        object = shell_create_opponent_preview(idx);
        (void)camera_set(&matrix, 256);
        scr_capture_draw(preview, 0);
        (void)video_swap_buffer();
        (void)render_object(&object->rigid.object);
        DrawOTag(video_state.ordering + 4095u);
        (void)DrawSync(0);
        val = scr_capture_restore(preview);
        (void)scr_capture_destroy(preview, val);
        (void)resource_clear_materials(object->rigid.object.resource);
        (void)object_destroy(&object->rigid.object);
    }

    do
    {
        slot = pos / 2u;
        row = &rects[slot];
        row_y = (uint16)row->y;
        row_height = (uint16)row->h;
        label_area.y = ((uint16)(row_y + row_height));
        (void)video_swap_buffer();
        video_setup_bitmap_draw();
        shell_draw_image_rect(resource, 0, 0, row, 0);
        preview = scr_capture_create(row, 112, 0xFFFFFFF3u, 0xFFFFFFFFu);
        object = shell_create_opponent_preview(slot);
        (void)camera_set(&matrix, 256);
        (void)model_draw_prepare();
        for (;;)
        {
            video_setup_bitmap_draw();
            capture_x = label_area.x;
            capture_y = label_area.y;
            (void)vram_blit(captures[slot], capture_x, capture_y);
            font->tint.r = 128;
            font->tint.g = 128;
            font->tint.b = 128;
            active = (sint8)match_state.opponent_flags[slot];
            label = shell_menu_text.opponent[active];
            font_draw_aligned(font, label, &label_area, 10, 0, 0);
            font->tint.r = 124;
            font->tint.g = 95;
            font->tint.b = 22;
            if ((pos & 1u) != 0)
            {
                font_draw_aligned(font, pad_text_glyph_87, &label_area, 8, 0, 0);
                font_draw_aligned(font, pad_text_glyph_88, &label_area, 9, 0, 0);
            }
            do
            {
                (void)video_swap_buffer();
                scr_capture_draw(preview, 0);
                if ((pos & 1u) == 0)
                {
                    font_draw_aligned(font, pad_text_glyph_87, &shell_selection_layout.opponent_controls, 8, 0, 0);
                    font_draw_aligned(font, pad_text_glyph_88, &shell_selection_layout.opponent_controls, 9, 0, 0);
                }
                (void)camera_set(&matrix, 256);
                if ((sint8)match_state.opponent_flags[slot] != 0)
                    (void)render_object(&object->rigid.object);
                DrawOTag(video_state.ordering + 4095u);
                (void)RotMatrixY(16, &object->rigid.object.transform.sdk);
                callback = object->rigid.object.handler;
                if (callback != 0)
                    (void)object_event(callback, &object->rigid.object, 0, NULL);
                object->rigid.object.transform.t[2] = 0x04000000u;
                object->rigid.object.transform.t[0] = 0x04000000u;
                (void)VSync(0);
                (void)DrawSync(0);
                (void)scr_capture_restore(preview);
                (void)SetDispMask(1);
                (void)input_poll();
                pad_bits0 = input_buttons.pad[0];
                pad_bits1 = input_buttons.pad[1];
                input = pad_bits0 | pad_bits1;
            } while ((input & 0xF8D00000u) == 0);

            (void)audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000u) != 0 ? 8 : 0);
            dir = ((input >> 29) & 1u) - (input >> 31);
            if ((pos & 1u) != 0)
            {
                changed = (sint8)match_state.opponent_flags[slot] + dir + 4;
                match_state.opponent_flags[slot] = (uint8)(changed % 4);
            }
            else if (dir != 0)
            {
                do
                {
                    changed = (sint8)match_state.cars[2 + slot] + dir + 12;
                    changed %= 12;
                    match_state.cars[2 + slot] = (uint8)(changed);
                } while ((excluded & (1u << (changed & 31u))) != 0);
                break;
            }
            pos = (pos + ((input >> 30) & 1u) + 2u * count - ((input & 0x10000000u) != 0 ? 1u : 0u)) % (2u * count);
            if (pos / 2u != slot || (input & 0x08D00000u) != 0)
                break;
        }
        scr_capture_draw(preview, 0);
        (void)camera_set(&matrix, 256);
        (void)video_swap_buffer();
        if ((sint8)match_state.opponent_flags[slot] != 0)
            (void)render_object(&object->rigid.object);
        DrawOTag(video_state.ordering + 4095u);
        (void)DrawSync(0);
        (void)scr_capture_restore(preview);
        (void)resource_clear_materials(object->rigid.object.resource);
        object_destroy(&object->rigid.object);
        (void)scr_capture_destroy(preview, val);
        video_setup_bitmap_draw();
        font->tint.r = 128;
        font->tint.g = 128;
        font->tint.b = 128;
        capture_x = label_area.x;
        capture_y = label_area.y;
        (void)vram_blit(captures[slot], capture_x, capture_y);
        active = (sint8)match_state.opponent_flags[slot];
        label = shell_menu_text.opponent[active];
        font_draw_aligned(font, label, &label_area, 10, 0, 0);
        if ((input & 0x08400000u) != 0)
        {
            for (scan = 0; scan < count; ++scan)
                if ((sint8)match_state.opponent_flags[scan] != 0)
                    break;
            if (scan == count)
            {
                if ((sint8)match_state.mode == 1 && (match_state.cheats & 4u) != 0)
                    match_state.mode = (uint8)(2);
                else
                {
                    bank = shell_session.sound_bank;
                    input = 0;

                    (void)audio_start_effect(1, bank, 11);
                }
            }
        }
    } while ((input & 0x08D00000u) == 0);
    val = 0;
    for (idx = 0; idx < count; ++idx)
        val = vram_release(captures[idx], val);
    (void)font_destroy(font);
}

uint32 shell_select_dual_cars(uint32 excluded)
{
    uint32 capture_x, capture_y, ox, oy, pad_bits0, pad_bits1;
    SCREEN_CAPTURE *initial_preview;
    SCREEN_CAPTURE *preview;

    uint32 sel[2] = {0, 6};
    uint32 state[2] = {0, 0};
    VEHICLE *objects[2];
    VRAM_NODE *captures[4];
    sint32 bars[2][3] = {{0, 0, 0}, {0, 0, 0}};
    SPRITE_PACKET background, foreground;
    TEXTURE tex_a, tex_b;
    DR_TPAGE mode_packet = {.tag = 0x01000000u, .code = {0}};
    SPRT spr = {.tag = 0x04000000u, .rgbc = {.rgbc = 0x67000000u}};
    SHELL_IMAGE_TABLE resource;
    const SOUND_BANK *resources;
    FONT *font;
    FONT *heading;
    OBJECT *common;
    MODEL *mesh;
    VEHICLE *object;
    const OBJECT_HANDLER *callback;
    VRAM_NODE *allocation;
    const PSX_RECT *row;
    uint32 player, idx, val, capture_width, capture_height, oz, x, y, offset;
    uint32 input;
    uint32 color;
    uint32 result;
    uint32 ticks;
    sint32 deadline;
    sint32 delta;
    uint32 inc;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x00005660u, "SHELL.DLL");
    shell_image_table_load(&resource, "Shell\\CharSel2.tbl", 19u);
    (void)shell_load_vehicle_models();
    transition_stop(0);
    (void)SetDispMask(0);
    video_setup_bitmap_disp(1);
    video_setup_bitmap_draw();
    offset = 16u;
    bitmap_draw(resource.image[offset].data, resource.image[offset].bytes, &shell_scr_rect, &shell_scr_rect, 0);
    heading = shell_font_create(SHELL_FONT_TITLE, 1);
    heading->tint.r = 124;
    heading->tint.g = 96;
    heading->tint.b = 0;
    font_draw_aligned(heading, shell_menu_text.dual_title[0], &shell_selection_layout.dual_title, 0x4442, 0, 0);
    font_draw_aligned(heading, shell_menu_text.dual_title[1], &shell_selection_layout.dual_title, 0x4446, 0, 0);
    heading->tint.r = 124;
    heading->tint.g = 96;
    heading->tint.b = 0;
    (void)font_destroy(heading);
    shell_draw_footer(4, shell_footer_characters);
    initial_preview = scr_capture_create(&shell_dual_layout.vehicle_preview[0], 160, 0, 0);
    common = object_create_hierarchy(resource_library[13u], 10, &object_base_type, 0);
    mesh = common->model;
    mesh->render_flags = 64;
    common->rotation.x = 0xFC00u;
    common->pos.x = 0x04000000u;
    common->pos.y = 0x002FF800u;
    common->pos.z = 0x04000000u;
    (void)object_update_extent(common);
    (void)object_update_matrix(common);
    offset = 13u;
    (void)shell_image_spr(&background, &resource.image[offset], &tex_a, 94, 170);
    DrawPrimNative(&background, sizeof(background));
    background.spr.p[0].xy.x = (sint16)(414);
    DrawPrimNative(&background, sizeof(background));
    (void)tex_release(&tex_a);
    offset = 14u;
    (void)shell_image_spr(&background, &resource.image[offset], &tex_a, 0, 0);
    offset = 15u;
    (void)shell_image_spr(&foreground, &resource.image[offset], &tex_b, 0, 0);
    (void)DrawSync(0);
    for (idx = 0; idx < 4; ++idx)
    {
        row = idx < 2u ? &shell_dual_layout.character_name[idx] : &shell_dual_layout.portrait[idx - 2u];
        captures[idx] = vram_save_rect(row);
    }
    font = shell_font_create(SHELL_FONT_MENU, 1);
    (void)scr_capture_destroy(initial_preview, 0u);
    (void)lighting_clear_color();
    (void)matrix_set_identity(&matrix);
    for (;;)
    {
        ticks = game_clock.vblank_tick;
        (void)input_poll();
        for (player = 0; player < 2; ++player)
        {
            (void)video_swap_buffer();
            if (state[player] == 0)
            {
                row = &shell_dual_layout.portrait[player];
                capture_width = row->w;
                capture_height = row->h;
                allocation = vram_allocate(capture_width, capture_height, 64, 256, 256, 256);
                video_setup_bitmap_draw();
                capture_x = row->x;
                capture_y = row->y;
                (void)vram_blit(captures[player + 2u], capture_x, capture_y);
                x = allocation->area.x;
                offset = sel[player];
                y = allocation->area.y;
                bitmap_draw_img(resource.image[offset].data, resource.image[offset].bytes, x, y, NULL, 2);
                y = (uint16)allocation->area.y;
                x = (uint16)allocation->area.x;
                mode_packet.code[0] = ((y & 0x100u) >> 4) | ((x & 0x3FFu) >> 6) | 0x120u | ((y & 0x200u) << 2) | 0xE1000600u;
                DrawPrimNative(&mode_packet, sizeof(mode_packet));
                val = (uint8)allocation->area.x;
                spr.p[0].uv.u = val & 63u;
                val = (uint8)allocation->area.y;
                spr.p[0].uv.v = val;
                val = (uint16)row->x;
                spr.p[0].xy.x = (sint16)(val);
                val = (uint16)row->y;
                spr.p[0].xy.y = (sint16)(val);
                val = (uint16)row->w;
                spr.w = (sint16)(val);
                val = row->h;
                spr.h = (sint16)(val);
                DrawPrimNative(&spr, sizeof(spr));
                result = DrawSync(0);
                (void)vram_release(allocation, result);
                row = &shell_dual_layout.character_name[player];
                capture_x = row->x;
                capture_y = row->y;
                (void)vram_blit(captures[player], capture_x, capture_y);
                font_draw_aligned(font, shell_characters[sel[player]].name, row, 10, 0, 0);
                color = shell_dual_layout.vehicle_background[player];
                row = &shell_dual_layout.vehicle_label[player];
                video_draw_solid_rect(row, color);
                font_draw_aligned(font, shell_characters[sel[player]].vehicle_name, row, 2, 0, 0);
                color = font->tint.rgbc;
                val = shell_dual_layout.stats_color[player];
                font->tint.rgbc = (color & 0xFF000000u) | val;
                font_draw_aligned(font, pad_text_glyph_87, row, 0, 0, 0);
                font_draw_aligned(font, pad_text_glyph_88, row, 1, 0, 0);
                font->tint.r = 128;
                font->tint.g = 128;
                font->tint.b = 128;
                preview = scr_capture_create(&shell_dual_layout.vehicle_preview[0], 0, 0, 0);
                objects[player] = vehicle_create_from_variant(sel[player] & 0xFFFFu);
                object = objects[player];
                if ((sint32)sel[player] < 12)
                {
                    val = object->rigid.object.flags;
                    object->rigid.object.flags = val | 8u;
                    mesh = model_create_from_table(resource_library[13u], 11);
                    object_create_ground_model(&objects[player]->rigid.object, mesh);
                }
                ox = shell_scene.vehicle_origin.vx;
                oy = shell_scene.vehicle_origin.vy;
                oz = shell_scene.vehicle_origin.vz;
                objects[player]->rigid.object.pos.x = ox;
                objects[player]->rigid.object.pos.y = oy;
                objects[player]->rigid.object.pos.z = oz;
                (void)object_update_matrix(&objects[player]->rigid.object);
                (void)object_update_extent(&objects[player]->rigid.object);
                (void)scr_capture_destroy(preview, 0);
                audio_play_effect(player + 1u, shell_session.sound_bank, 4);
                ++state[player];
            }
            else if (state[player] == 1 || state[player] == 2)
            {
                if (state[player] == 1)
                {
                    fallback_tex.page = (((320u - (player << 8)) & 0x3FFu) >> 6) | 0x110u;
                    color = shell_dual_layout.vehicle_background[player];
                    preview = scr_capture_create(&shell_dual_layout.vehicle_preview[player], 160, 0xFFFFFFE4u, color);
                    scr_capture_draw(preview, 0);
                    lighting_set(0, shell_scene.key_light.v, 0xFFFFFFu);
                    translation.vx = shell_scene.preview_camera.vx;
                    translation.vy = shell_scene.preview_camera.vy;
                    translation.vz = shell_scene.preview_camera.vz;
                    (void)TransMatrix(&matrix, &translation);
                    (void)camera_set(&matrix, 512);
                    (void)model_draw_prepare();
                    (void)RotMatrixY(32, &objects[player]->rigid.object.transform.sdk);
                    object = objects[player];
                    callback = object->rigid.object.handler;
                    if (callback != 0)
                    {
                        (void)object_event(callback, &object->rigid.object, 0, NULL);
                        object = objects[player];
                        callback = object->rigid.object.handler;
                    }
                    if (callback != 0)
                        (void)object_event(callback, &object->rigid.object, 0, NULL);
                    object = objects[player];
                    if ((object->rigid.object.flags & 0x01100000u) == 0x00100000u)
                    {
                        val = object->rigid.mass;
                        idx = val < 0x1401u ? 3 : (val < 0x2001u ? 1 : 2);
                        audio_play_effect(player + 1u, shell_session.sound_bank, idx);
                        object = objects[player];
                        val = object->rigid.object.flags;
                        object->rigid.object.flags = val | 0x01000000u;
                    }
                    object = objects[player];
                    object->rigid.object.transform.t[2] = 0x04000000u;
                    object->rigid.object.transform.t[0] = 0x04000000u;
                    (void)render_object(&objects[player]->rigid.object);
                    (void)render_object(common);
                    DrawOTag(video_state.ordering + 4095u);
                    (void)DrawSync(0);
                    result = scr_capture_restore(preview);
                    (void)scr_capture_destroy(preview, result);
                }
                video_setup_bitmap_draw();
                for (idx = 0; idx < 3; ++idx)
                {
                    val = vehicle_tuning[sel[player]].disp_stats[idx];
                    delta = (val - bars[player][idx]);
                    inc = delta < -1 ? -1 : (delta > 1 ? 1 : delta);
                    bars[player][idx] = (bars[player][idx] + inc);
                    shell_draw_stat_bar(player != 0 ? 448 : 128, 176u + idx * 28u, 98, bars[player][idx] * 5u, &background, &foreground);
                }
            }
            input = input_buttons.pad[player];
            if ((input & 0xA8D00000u) != 0 || (input_buttons.pad[0] & 0x00900000u) != 0)
            {
                (void)audio_start_effect(player + 1u, shell_session.sound_bank, 0);
                if (state[player] != 2)
                {
                    input = input_buttons.pad[player];
                    if ((input & 0x08400000u) != 0 && sel[1u - player] == sel[player] && (match_state.cheats & 32u) == 0)
                    {
                        (void)audio_start_effect(player + 1u, shell_session.sound_bank, 11);
                        continue;
                    }
                    if (sel[player] != sel[1u - player])
                        (void)resource_clear_materials(objects[player]->rigid.object.resource);
                    (void)object_destroy(&objects[player]->rigid.object);
                }
                input = input_buttons.pad[player];
                if ((input & 0x08400000u) != 0)
                {
                    if (state[player] != 2)
                    {
                        resources = shell_session.sound_bank;
                        val = shell_characters[sel[player]].confirmation_sound;
                        (void)audio_start_effect(player + 3u, resources, val);
                        if (state[1u - player] != 2)
                        {
                            color = shell_dual_layout.vehicle_background[player];
                            row = &shell_dual_layout.vehicle_label[player];
                            video_draw_solid_rect(row, color);
                            font_draw_aligned(font, shell_menu_text.waiting, row, 2, 0, 0);
                        }
                        state[player] = 2;
                    }
                }
                else
                {
                    state[player] = 0;
                    do
                    {
                        input = input_buttons.pad[player];
                        sel[player] = (sel[player] + ((input >> 29) & 1u) + ((input & 0x80000000u) != 0 ? 12u : 13u)) % 13u;
                    } while ((excluded & (1u << sel[player])) != 0);
                }
            }
            (void)SetDispMask(1);
        }
        video_setup_bitmap_draw();
        deadline = ticks + 2u;
        if ((sint32)game_clock.vblank_tick < deadline)
            do
            {
                (void)VSync(0);
            } while ((sint32)game_clock.vblank_tick < deadline);
        if (state[0] == 2 && state[1] == 2)
            break;
        pad_bits0 = input_buttons.pad[0];
        pad_bits1 = input_buttons.pad[1];
        if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0)
            break;
    }
    pad_bits0 = input_buttons.pad[0];
    pad_bits1 = input_buttons.pad[1];
    if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0)
        (void)audio_start_effect(1, shell_session.sound_bank, 8);
    for (idx = 0; idx < 6; ++idx)
        match_state.cars[2 + idx] = (uint8)(255);
    result = 0;
    for (idx = 0; idx < 4; ++idx)
        result = vram_release(captures[idx], result);
    (void)object_destroy_tree(common);
    (void)font_destroy(font);
    shell_free_vehicle_models();
    (void)video_select_buffer(video_state.ot_buffer_idx);
    shell_image_table_release(&resource);
    return sel[0] | (sel[1] << 8);
}

uint32 shell_select_cooperative_cars(uint32 excluded)
{
    uint32 capture_x, capture_y, ox, oy, pad_bits0, pad_bits1;
    SCREEN_CAPTURE *initial_preview;
    SCREEN_CAPTURE *preview;

    uint32 sel[2] = {0, 6};
    uint32 state[2] = {0, 0};
    VEHICLE *objects[2];
    VRAM_NODE *captures[4];
    sint32 bars[2][3] = {{0, 0, 0}, {0, 0, 0}};
    SPRITE_PACKET background, foreground;
    TEXTURE tex_a, tex_b;
    DR_TPAGE mode_packet = {.tag = 0x01000000u, .code = {0}};
    SPRT spr = {.tag = 0x04000000u, .rgbc = {.rgbc = 0x67000000u}};
    SHELL_IMAGE_TABLE resource;
    const SOUND_BANK *resources;
    FONT *font;
    FONT *heading;
    OBJECT *common;
    MODEL *mesh;
    VEHICLE *object;
    const OBJECT_HANDLER *callback;
    VRAM_NODE *allocation;
    const PSX_RECT *row;
    uint32 player, idx, val, capture_width, capture_height, oz, x, y, offset;
    uint32 input;
    uint32 color;
    uint32 result;
    uint32 ticks;
    sint32 deadline;
    sint32 delta;
    uint32 inc;
    MATRIX matrix;
    VECTOR translation;
    FUNCTION_MARKER(0x000063E4u, "SHELL.DLL");
    shell_image_table_load(&resource, "Shell\\CharSel2.tbl", 19u);
    (void)shell_load_vehicle_models();
    transition_stop(0);
    (void)SetDispMask(0);
    for (;;)
    {
        (void)resource_clear_materials(resource_library[13u]);
        state[1] = 0;
        state[0] = 0;
        video_setup_bitmap_disp(1);
        video_setup_bitmap_draw();
        offset = 17u;
        bitmap_draw(resource.image[offset].data, resource.image[offset].bytes, &shell_scr_rect, &shell_scr_rect, 0);
        heading = shell_font_create(SHELL_FONT_TITLE, 1);
        heading->tint.r = 124;
        heading->tint.g = 96;
        heading->tint.b = 0;
        font_draw_aligned(heading, shell_menu_text.cooperative_title, &shell_selection_heading_rect, 0x444A, 0, 0);
        (void)font_destroy(heading);
        shell_draw_footer(4, shell_footer_characters);
        initial_preview = scr_capture_create(&shell_cooperative_layout.vehicle_preview[0], 160, 0, 0);
        common = object_create_hierarchy(resource_library[13u], 10, &object_base_type, 0);
        mesh = common->model;
        mesh->render_flags = 64;
        common->rotation.x = 0xFC00u;
        common->pos.x = 0x04000000u;
        common->pos.y = 0x002FF800u;
        common->pos.z = 0x04000000u;
        (void)object_update_extent(common);
        (void)object_update_matrix(common);
        for (idx = 0; idx < 4; ++idx)
        {
            row = idx < 2u ? &shell_cooperative_layout.character_name[idx] : &shell_cooperative_layout.portrait[idx - 2u];
            captures[idx] = vram_save_rect(row);
        }
        offset = 13u;
        (void)shell_image_spr(&background, &resource.image[offset], &tex_a, 188, 68);
        DrawPrimNative(&background, sizeof(background));
        background.spr.p[0].xy.y = (sint16)(280);
        DrawPrimNative(&background, sizeof(background));
        (void)tex_release(&tex_a);
        offset = 14u;
        (void)shell_image_spr(&background, &resource.image[offset], &tex_a, 0, 0);
        offset = 15u;
        (void)shell_image_spr(&foreground, &resource.image[offset], &tex_b, 0, 0);
        (void)DrawSync(0);

        font = shell_font_create(SHELL_FONT_MENU, 1);
        (void)scr_capture_destroy(initial_preview, 0u);
        (void)lighting_clear_color();
        (void)matrix_set_identity(&matrix);
        for (;;)
        {
            ticks = game_clock.vblank_tick;
            (void)input_poll();
            for (player = 0; player < 2; ++player)
            {
                (void)video_swap_buffer();
                if (state[player] == 0)
                {
                    row = &shell_cooperative_layout.portrait[player];
                    capture_width = row->w;
                    capture_height = row->h;
                    allocation = vram_allocate(capture_width, capture_height, 64, 256, 256, 256);
                    video_setup_bitmap_draw();
                    capture_x = row->x;
                    capture_y = row->y;
                    (void)vram_blit(captures[player + 2u], capture_x, capture_y);
                    x = allocation->area.x;
                    offset = sel[player];
                    y = allocation->area.y;
                    bitmap_draw_img(resource.image[offset].data, resource.image[offset].bytes, x, y, NULL, 2);
                    y = (uint16)allocation->area.y;
                    x = (uint16)allocation->area.x;
                    mode_packet.code[0] = ((y & 0x100u) >> 4) | ((x & 0x3FFu) >> 6) | 0x120u | ((y & 0x200u) << 2) | 0xE1000600u;
                    DrawPrimNative(&mode_packet, sizeof(mode_packet));
                    val = (uint8)allocation->area.x;
                    spr.p[0].uv.u = val & 63u;
                    val = (uint8)allocation->area.y;
                    spr.p[0].uv.v = val;
                    val = (uint16)row->x;
                    spr.p[0].xy.x = (sint16)(val);
                    val = (uint16)row->y;
                    spr.p[0].xy.y = (sint16)(val);
                    val = (uint16)row->w;
                    spr.w = (sint16)(val);
                    val = row->h;
                    spr.h = (sint16)(val);
                    DrawPrimNative(&spr, sizeof(spr));
                    result = DrawSync(0);
                    (void)vram_release(allocation, result);
                    video_setup_bitmap_draw();
                    row = &shell_cooperative_layout.character_name[player];
                    capture_x = row->x;
                    capture_y = row->y;
                    (void)vram_blit(captures[player], capture_x, capture_y);
                    font_draw_aligned(font, shell_characters[sel[player]].name, row, 10, 0, 0);
                    color = shell_cooperative_layout.vehicle_background[player];
                    row = &shell_cooperative_layout.vehicle_label[player];
                    video_draw_solid_rect(row, color);
                    font_draw_aligned(font, shell_characters[sel[player]].vehicle_name, row, 2, 0, 0);
                    color = font->tint.rgbc;
                    val = shell_cooperative_layout.stats_color[player];
                    font->tint.rgbc = (color & 0xFF000000u) | val;
                    font_draw_aligned(font, pad_text_glyph_87, row, 0, 0, 0);
                    font_draw_aligned(font, pad_text_glyph_88, row, 1, 0, 0);
                    font->tint.r = 128;
                    font->tint.g = 128;
                    font->tint.b = 128;
                    preview = scr_capture_create(&shell_cooperative_layout.vehicle_preview[0], 0, 0, 0);
                    objects[player] = vehicle_create_from_variant(sel[player] & 0xFFFFu);
                    object = objects[player];
                    if ((sint32)sel[player] < 12)
                    {
                        val = object->rigid.object.flags;
                        object->rigid.object.flags = val | 8u;
                        mesh = model_create_from_table(resource_library[13u], 11);
                        object_create_ground_model(&objects[player]->rigid.object, mesh);
                    }
                    ox = shell_scene.vehicle_origin.vx;
                    oy = shell_scene.vehicle_origin.vy;
                    oz = shell_scene.vehicle_origin.vz;
                    objects[player]->rigid.object.pos.x = ox;
                    objects[player]->rigid.object.pos.y = oy;
                    objects[player]->rigid.object.pos.z = oz;
                    (void)object_update_matrix(&objects[player]->rigid.object);
                    (void)object_update_extent(&objects[player]->rigid.object);
                    (void)scr_capture_destroy(preview, 0);
                    audio_play_effect(player + 1u, shell_session.sound_bank, 4);
                    ++state[player];
                }
                else if (state[player] == 1 || state[player] == 2)
                {
                    if (state[player] == 1)
                    {
                        val = (uint16)shell_cooperative_layout.vehicle_preview[0].w;
                        fallback_tex.page = (((320u - (player << 8)) & 0x3FFu) >> 6) | 0x110u;
                        color = shell_cooperative_layout.vehicle_background[player];
                        preview = scr_capture_create(&shell_cooperative_layout.vehicle_preview[player], (sint16)val / 2, 0xFFFFFFE4u, color);
                        scr_capture_draw(preview, 0);
                        lighting_set(0, shell_scene.key_light.v, 0xFFFFFFu);
                        translation.vx = shell_scene.preview_camera.vx;
                        translation.vy = shell_scene.preview_camera.vy;
                        translation.vz = shell_scene.preview_camera.vz;
                        (void)TransMatrix(&matrix, &translation);
                        (void)camera_set(&matrix, 512);
                        (void)model_draw_prepare();
                        (void)RotMatrixY(32, &objects[player]->rigid.object.transform.sdk);
                        object = objects[player];
                        callback = object->rigid.object.handler;
                        if (callback != 0)
                        {
                            (void)object_event(callback, &object->rigid.object, 0, NULL);
                            object = objects[player];
                            callback = object->rigid.object.handler;
                        }
                        if (callback != 0)
                            (void)object_event(callback, &object->rigid.object, 0, NULL);
                        object = objects[player];
                        if ((object->rigid.object.flags & 0x01100000u) == 0x00100000u)
                        {
                            val = object->rigid.mass;
                            idx = val < 0x1401u ? 3 : (val < 0x2001u ? 1 : 2);
                            audio_play_effect(player + 1u, shell_session.sound_bank, idx);
                            object = objects[player];
                            val = object->rigid.object.flags;
                            object->rigid.object.flags = val | 0x01000000u;
                        }
                        object = objects[player];
                        object->rigid.object.transform.t[2] = 0x04000000u;
                        object->rigid.object.transform.t[0] = 0x04000000u;
                        (void)render_object(&objects[player]->rigid.object);
                        (void)render_object(common);
                        DrawOTag(video_state.ordering + 4095u);
                        (void)DrawSync(0);
                        result = scr_capture_restore(preview);
                        (void)scr_capture_destroy(preview, result);
                    }
                    video_setup_bitmap_draw();
                    for (idx = 0; idx < 3; ++idx)
                    {
                        val = vehicle_tuning[sel[player]].disp_stats[idx];
                        delta = (val - bars[player][idx]);
                        inc = delta < -1 ? -1 : (delta > 1 ? 1 : delta);
                        bars[player][idx] = (bars[player][idx] + inc);
                        shell_draw_stat_bar(222, (player != 0 ? 286u : 74u) + idx * 28u, 98, bars[player][idx] * 5u, &background, &foreground);
                    }
                }
                input = input_buttons.pad[player];
                if ((input & 0xA8D00000u) != 0 || (input_buttons.pad[0] & 0x00900000u) != 0)
                {
                    (void)audio_start_effect(player + 1u, shell_session.sound_bank, 0);
                    if (state[player] != 2)
                    {
                        input = input_buttons.pad[player];
                        if ((input & 0x08400000u) != 0 && sel[1u - player] == sel[player] && (match_state.cheats & 32u) == 0)
                        {
                            (void)audio_start_effect(player + 1u, shell_session.sound_bank, 11);
                            continue;
                        }
                        if (sel[player] != sel[1u - player] || state[1u - player] == 2)
                            (void)resource_clear_materials(objects[player]->rigid.object.resource);
                        (void)object_destroy(&objects[player]->rigid.object);
                    }
                    input = input_buttons.pad[player];
                    if ((input & 0x08400000u) != 0)
                    {
                        if (state[player] != 2)
                        {
                            resources = shell_session.sound_bank;
                            val = shell_characters[sel[player]].confirmation_sound;
                            (void)audio_start_effect(player + 3u, resources, val);
                            if (state[1u - player] != 2)
                            {
                                color = shell_cooperative_layout.vehicle_background[player];
                                row = &shell_cooperative_layout.vehicle_label[player];
                                video_draw_solid_rect(row, color);
                                font_draw_aligned(font, shell_menu_text.waiting, row, 2, 0, 0);
                            }
                            state[player] = 2;
                        }
                    }
                    else
                    {
                        state[player] = 0;
                        do
                        {
                            input = input_buttons.pad[player];
                            sel[player] = (sel[player] + ((input >> 29) & 1u) + ((input & 0x80000000u) != 0 ? 12u : 13u)) % 13u;
                        } while ((excluded & (1u << sel[player])) != 0);
                    }
                }
                (void)SetDispMask(1);
            }
            video_setup_bitmap_draw();
            deadline = ticks + 2u;
            if ((sint32)game_clock.vblank_tick < deadline)
                do
                {
                    (void)VSync(0);
                } while ((sint32)game_clock.vblank_tick < deadline);
            if (state[0] == 2 && state[1] == 2)
                break;
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            if (((pad_bits0 | pad_bits1) & 0x00900000u) != 0)
                break;
        }
        color = shell_cooperative_layout.vehicle_background[0];
        video_draw_solid_rect(&shell_cooperative_layout.vehicle_label[0], color);
        font_draw_aligned(font, shell_menu_text.player[0], &shell_cooperative_layout.vehicle_label[0], 2, 0, 0);
        color = shell_cooperative_layout.vehicle_background[1];
        video_draw_solid_rect(&shell_cooperative_layout.vehicle_label[1], color);
        font_draw_aligned(font, shell_menu_text.player[1], &shell_cooperative_layout.vehicle_label[1], 2, 0, 0);
        result = tex_release(&tex_a);
        result = tex_release(&tex_b);
        for (idx = 0; idx < 4; ++idx)
            result = vram_release(captures[idx], result);
        (void)object_destroy_tree(common);
        (void)font_destroy(font);
        pad_bits0 = input_buttons.pad[0];
        pad_bits1 = input_buttons.pad[1];
        if (((pad_bits0 | pad_bits1) & 0x08400000u) == 0)
        {
            (void)audio_start_effect(1, shell_session.sound_bank, 0);
            break;
        }
        video_setup_bitmap_draw();
        color = shell_cooperative_layout.vehicle_background[0];
        video_draw_solid_rect(&shell_cooperative_opponent_clear[0], color);
        color = shell_cooperative_layout.vehicle_background[1];
        video_draw_solid_rect(&shell_cooperative_opponent_clear[1], color);
        heading = shell_font_create(SHELL_FONT_TITLE, 1);
        heading->tint.r = 124;
        heading->tint.g = 96;
        heading->tint.b = 0;
        offset = 17u;
        bitmap_draw(resource.image[offset].data, resource.image[offset].bytes, &shell_scr_rect, &shell_selection_heading_rect, 0);
        font_draw_aligned(heading, shell_menu_text.enemy_title, &shell_selection_heading_rect, 0x444A, 0, 0);
        (void)font_destroy(heading);
        (void)resource_clear_materials(resource_library[13u]);
        offset = 18u;
        shell_draw_opponents(&resource.image[offset], (1u << sel[0]) | (1u << sel[1]), SHELL_COOPERATIVE_OPPONENT_COUNT, shell_cooperative_opponent_rects);
        pad_bits0 = input_buttons.pad[0];
        pad_bits1 = input_buttons.pad[1];
        if (((pad_bits0 | pad_bits1) & 0x00100000u) == 0)
            break;
    }
    shell_free_vehicle_models();
    (void)video_select_buffer(video_state.ot_buffer_idx);
    shell_image_table_release(&resource);
    return sel[0] | (sel[1] << 8);
}
