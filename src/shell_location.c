#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "object_lifecycle.h"
#include "game.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"
#include "psx_gpu.h"
#include "asset_stream.h"
#include "xport_trace.h"

// Registered packet addresses remain valid after the synchronous menu returns
typedef struct SHELL_LOCATION_PACKETS
{
    POLY_G4 masks[4];
    DR_TPAGE pages[2];
} SHELL_LOCATION_PACKETS;

static SHELL_LOCATION_PACKETS *shell_location_packet_storage(void)
{
    static SHELL_LOCATION_PACKETS packets;
    return &packets;
}

uint32 shell_select_location(uint32 excluded)
{
    uint32 capture_height, capture_width, capture_x, capture_y, ox, oy, oz, pad_bits0, pad_bits1;
    uint32 bitmap_bytes = 0u;
    uint8 *bitmap_data;
    SCREEN_CAPTURE *cursor = NULL;
    SCREEN_CAPTURE *map_frame;

    RESOURCE *asset;
    RESOURCE_DATA data, image;
    FONT *font, *heading;
    uint32 flags, idx;
    uint32 count = 0;
    uint32 locations[10];
    VRAM_NODE *title_frame;
    OBJECT *grp, *globe, *marker;
    uint32 sel = 0, state = 0, pos = 0xFFFF7000u, camera_x, camera_y, camera_z;
    OBJECT *object;
    uint32 input, val, frame, sound;
    const SHELL_LOCATION *location;
    uint32 *ordering;
    sint32 item, step, distance;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rect;
    POLY_G4 *packet;
    SHELL_LOCATION_PACKETS *packets = shell_location_packet_storage();
    FUNCTION_MARKER(0x00002BDCu, "SHELL.DLL");
    data.data = asset_read_file("Shell\\Locatns.BIN", &data.bytes);
    if (data.data == NULL)
        game_fatal("Shell\\Locatns.BIN");
    asset = resource_create_bin(data);
    bitmap_data = asset_read_file("Shell\\Map.bsd", &bitmap_bytes);
    if (bitmap_data == NULL)
        game_fatal("Shell\\Map.bsd");
    for (idx = 0; idx < 10; ++idx)
        if (idx >= 2 || (excluded & (1u << (14u - idx))) == 0)
            locations[count++] = idx;
    transition_stop(0);
    (void)SetDispMask(0);
    video_setup_bitmap_disp(1);
    shell_clear_scr();
    video_setup_bitmap_draw();
    bitmap_draw_img(bitmap_data, bitmap_bytes, 0u, 0u, NULL, 0u);
    free(bitmap_data);
    heading = shell_font_create(SHELL_FONT_TITLE, 1);
    heading->tint.r = 124;
    heading->tint.g = 96;
    heading->tint.b = 0;
    font_draw_aligned(heading, shell_menu_text.location_title, &shell_selection_layout.map_title, 0x444A, excluded, 0);
    (void)font_destroy(heading);
    shell_draw_footer(3, shell_footer_map);
    title_frame = vram_save_rect(&shell_selection_layout.map_details);
    capture_width = (uint16)shell_selection_layout.map_globe.w;
    capture_height = shell_selection_layout.map_globe.h;
    map_frame = scr_capture_create(&shell_selection_layout.map_globe, ((sint16)capture_width / 2), ((sint32)capture_height / 2), 0);
    idx = 0;
    while ((sint32)idx < (sint32)asset->material_count)
    {
        image = asset->material_images[idx];
        if (image.bytes < 8u)
            game_fatal("Invalid location texture header");
        memcpy(&flags, image.data + 4u, sizeof(flags));
        flags |= 16u;
        memcpy(image.data + 4u, &flags, sizeof(flags));
        ++idx;
    }
    (void)resource_cache_materials(asset);
    font = shell_font_create(SHELL_FONT_MENU, 1);
    (void)matrix_set_identity(&matrix);
    camera_x = shell_scene.map_camera.vx;
    camera_y = shell_scene.map_camera.vy;
    camera_z = shell_scene.map_camera.vz;
    translation.vx = camera_x;
    translation.vy = camera_y;
    translation.vz = camera_z;
    (void)TransMatrix(&matrix, &translation);
    (void)lighting_clear_color();
    lighting_set(1, shell_scene.key_light.v, 0xFFFFFFu);
    (void)camera_set(&matrix, 512);
    grp = object_allocate(&object_base_type);
    for (item = -3; item < (sint32)count + 3; ++item)
    {
        idx = locations[(item + count) % count];
        object = object_create_hierarchy(asset, shell_location(idx)->model, &object_base_type, 0);
        object->pos.x = 0;
        object->pos.y = pos;
        object->pos.z = 0xFFFF8000u;
        (void)object_update_matrix(object);
        (void)object_append_child(grp, object);
        pos += 12288u;
    }
    (void)object_update_extent(grp);
    memset(packets, 0, sizeof(*packets));
    if (!gpu_register_packet_range(packets, sizeof(*packets)))
    {
        GAME_DEBUG_FPRINTF(stderr, "Location menu packet registration failed\n");
        abort();
    }
    for (idx = 0; idx < 4; ++idx)
    {
        packet = &packets->masks[idx];
        packet->tag = 0x08000000;
        packet->p[0].rgbc.code = 0x3A;
        packet->p[0].rgbc.r = packet->p[0].rgbc.g = packet->p[0].rgbc.b = 255;
        packet->p[1].rgbc.r = packet->p[1].rgbc.g = packet->p[1].rgbc.b = 255;
        packet->p[0].xy.x = (uint16)(0);
        packet->p[2].xy.x = (uint16)(0);
        packet->p[3].xy.x = (uint16)(240);
        packet->p[1].xy.x = (uint16)(240);
        val = (idx & 2) != 0 ? 0 : 320;
        packet->p[1].xy.y = (uint16)(val);
        packet->p[0].xy.y = (uint16)(val);
        val = (idx & 2) != 0 ? 32 : 288;
        packet->p[3].xy.y = (uint16)(val);
        packet->p[2].xy.y = (uint16)(val);
    }
    packets->pages[0].tag = 0x01000000;
    packets->pages[0].code[0] = 0xE1000640u;
    packets->pages[1].tag = 0x01000000;
    packets->pages[1].code[0] = 0xE1000640u;
    globe = object_create_hierarchy(asset, 10, &object_base_type, 0);
    ox = shell_scene.map_globe_origin.vx;
    oy = shell_scene.map_globe_origin.vy;
    oz = shell_scene.map_globe_origin.vz;
    globe->pos.x = ox;
    globe->pos.y = oy;
    globe->pos.z = oz;
    (void)object_update_matrix(globe);
    (void)object_update_extent(globe);
    marker = object_create_hierarchy(asset, 11, &object_base_type, 0);
    memset(marker->pos.v, 0, sizeof(marker->pos.v));
    (void)object_update_matrix(marker);
    (void)object_update_extent(marker);
    font->tint.r = 0;
    font->tint.g = 128;
    font->tint.b = 0;
    font_draw_aligned(font, pad_text_glyph_89, &shell_selection_layout.map_preview, 2, 0, 0);
    font_draw_aligned(font, pad_text_glyph_8a, &shell_selection_layout.map_preview, 6, 0, 0);
    font->tint.r = 128;
    font->tint.g = 128;
    font->tint.b = 128;
    do
    {
        (void)video_swap_buffer();
        if (state == 0)
        {
            location = shell_location(locations[sel]);
            rect.x = location->map_x - 16;
            rect.y = location->map_y - 16;
            rect.w = rect.h = 32;
            cursor = scr_capture_create(&rect, 16, 16, 0xFFFFFFFFu);
            video_setup_bitmap_draw();
            capture_x = shell_selection_layout.map_details.x;
            capture_y = shell_selection_layout.map_details.y;
            state = 1;
            (void)vram_blit(title_frame, capture_x, capture_y);
            font_draw_aligned(font, shell_location(locations[sel])->name, &shell_selection_layout.map_details, 2, 0, 0);
            font_draw_aligned(font, shell_location(locations[sel])->region, &shell_selection_layout.map_details, 6, 0, 0);
            marker->rotation.y = 0;
        }
        if (state == 1)
        {
            pos = grp->pos.y;
            distance = ((-sel) * 12288u - pos);
            step = distance / 16;
            grp->pos.y = pos + step;
            if (step == 0)
                ++state;
            (void)object_update_matrix(grp);
            (void)model_draw_prepare();
            scr_capture_draw(map_frame, 0);
            (void)render_object(globe);
            (void)render_object(grp);
            frame = video_state.ot_buffer_idx;
            ordering = video_state.ordering;
            AddPrim(ordering, &packets->masks[frame]);
            frame = video_state.ot_buffer_idx;
            ordering = video_state.ordering;
            AddPrim(ordering, &packets->masks[frame + 2u]);
            frame = video_state.ot_buffer_idx;
            ordering = video_state.ordering;
            AddPrim(ordering, &packets->pages[frame]);
            DrawOTag(video_state.ordering + 4095u);
            (void)VSync(0);
            (void)DrawSync(0);
            (void)scr_capture_restore(map_frame);
            (void)video_select_buffer(video_state.ot_buffer_idx);
        }
        val = (uint16)marker->rotation.y;
        marker->rotation.y = val + 64u;
        (void)object_update_matrix(marker);
        scr_capture_draw(cursor, 0);
        (void)render_object(marker);
        DrawOTag(video_state.ordering + 4095u);
        if (state == 2)
            (void)VSync(0);
        (void)DrawSync(0);
        (void)scr_capture_restore(cursor);
        (void)input_poll();
        (void)SetDispMask(1);
        pad_bits0 = input_buttons.pad[0];
        pad_bits1 = input_buttons.pad[1];
        input = pad_bits0 | pad_bits1;
        if ((input & 0x58500000u) != 0)
        {
            sound = (input & 0x50000000u) != 0 ? 9 : 0;
            audio_play_effect(1, shell_session.sound_bank, sound);
            state = 0;
            scr_capture_draw(cursor, 0);
            val = scr_capture_restore(cursor);
            (void)scr_capture_destroy(cursor, val);
            if ((input & 0x40000000u) != 0)
            {
                if (++sel == count)
                {
                    pos = grp->pos.y;
                    sel = 0;
                    grp->pos.y = pos + count * 12288u;
                }
            }
            if ((input & 0x10000000u) != 0)
            {
                --sel;
                if ((sint32)sel < 0)
                {
                    pos = grp->pos.y;
                    sel = count - 1;
                    grp->pos.y = pos - count * 12288u;
                }
            }
        }
        (void)SetDispMask(1);
    } while ((input & 0x08500000u) == 0);
    sound = (input & 0x08400000u) != 0 ? 7 : 0;
    val = audio_start_effect(1, shell_session.sound_bank, sound);
    val = vram_release(title_frame, val);
    val = scr_capture_destroy(map_frame, val);
    object_destroy_tree(grp);
    object_destroy_tree(globe);
    object_destroy_tree(marker);
    (void)resource_destroy(asset);
    (void)font_destroy(font);
    (void)video_select_buffer(video_state.ot_buffer_idx);
    return locations[sel];
}

void shell_draw_image_rect(const SHELL_IMAGE_SOURCE *asset, uint32 x, uint32 y, const PSX_RECT *dst, uint32 flags)
{
    FUNCTION_MARKER(0x0000DC5Cu, "SHELL.DLL");
    (void)bitmap_draw_img(asset->data, asset->bytes, x, y, dst, flags);
}
