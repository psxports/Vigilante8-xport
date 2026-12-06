#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "ski_resort.h"
#include "object_lifecycle.h"
#include "game.h"
#include "asset_stream.h"
#include "shell_resources.h"
#include "movie.h"
#include "bitmap.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "xport.h"

static VRAM_NODE *options_heading;

/* Host rectangle closure for the original immediate TILE operation */

static uint32 shell_show_difficulty(uint32 active);
static void shell_show_scr_offset(uint32 active);
static void shell_show_audio(uint32 active);
static uint32 shell_show_pad(uint32 active, uint32 player);
static uint32 shell_show_profile(uint32 mode);

static void shell_restore_footer(uint32 count, const uint8 *const *text)
{
    uint32 height;
    VRAM_NODE *heading;
    PSX_RECT rect = {224, 420, 416, 60};
    FUNCTION_MARKER(0x00007470u, "SHELL.DLL");
    video_setup_bitmap_draw();
    height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
    heading = options_heading;
    (void)vram_blit(heading, 0u, 442u - (height >> 1u));
    video_draw_solid_rect(&rect, 0u);
    shell_draw_footer(count, text);
}

/* Replace only the card row with direct Save and Load actions */
static void shell_draw_options(uint32 active, uint32 sel)
{
    FONT *font;
    uint32 height, idx, color;
    const uint8 *text;
    PSX_RECT row, cursor;
    font = shell_font_create(SHELL_FONT_MENU, 1u);
    height = font->glyph_height + 2u;
    row.x = 32;
    row.y = 128;
    row.w = 0;
    row.h = (sint16)height;
    cursor.x = 16;
    cursor.y = (sint16)(128u + sel * height);
    cursor.w = 16;
    cursor.h = (sint16)height;
    video_setup_bitmap_draw();
    for (idx = 0u; idx < 9u; ++idx)
    {
        color = font->tint.rgbc & 0xFF000000u;
        font->tint.rgbc = color | (active != 0u ? 0x576044u : (idx == sel ? 0x808080u : 0x607Cu));
        text = shell_option_items[idx].label;
        font_draw_aligned(font, text, &row, 8u, 0u, sel);
        row.y = (sint16)((uint16)row.y + height);
    }
    if (active == 0u)
    {
        font->tint.r = 128u;
        font->tint.g = 128u;
        font->tint.b = 128u;
    }
    font_draw_aligned(font, shell_options_cursor, &cursor, 8u, 0u, sel);
    (void)font_destroy(font);
}

/* Save actions need one new press and never enter card or slot selection */
static void shell_profile_file_action(uint32 load)
{
    uint32 pad_bits0, input;
    sint32 result;
    for (;;)
    {
        (void)video_swap_buffer();
        DrawOTag(video_state.ordering + 4095u);
        (void)VSync(0);
        (void)DrawSync(0);
        input_poll();
        pad_bits0 = input_buttons.pad[0];
        input = pad_bits0 | input_buttons.pad[1];
        if ((input & 0x00400000u) != 0u)
        {
            result = load != 0u ? profile_load() : profile_save();
            if (load != 0u && result > 0)
            {
                shell_session.locked_characters = game_shell_locked_characters();
                options_apply_video();
            }
            if (result < 0)
                GAME_DEBUG_FPRINTF(stderr, "V8: profile %s failed\n", load != 0u ? "load" : "save");
        }
        if ((input & 0x50900000u) != 0u)
            return;
    }
}

void shell_show_options(void)
{
    PSX_RECT row_area = shell_options_layout.cursor_strip;
    RESOURCE_DATA asset, animation;
    RESOURCE *object;
    uint32 color, gray, idx, offsets[20], offset;
    uint8 *colors;
    uint16 pal_color;
    TIM_IMAGE options_image;
    SHELL_OPTIONS_RESOURCES *resources = &shell_session.options_resources;
    uint32 sel = 0;
    uint32 height;
    VRAM_NODE *rows[9];
    uint32 pad_bits0;
    uint32 input;
    uint32 x, y, width;
    sint32 result;
    MATRIX matrix;
    VECTOR translation;
    PSX_RECT rect;
    FUNCTION_MARKER(0x0000C1C4, "SHELL.DLL");
    asset.data = asset_read_file("Shell\\Options.BIN", &asset.bytes);
    if (asset.data == NULL)
        game_fatal("Shell\\Options.BIN");
    animation.data = asset_read_file("Shell\\Options.ANM", &animation.bytes);
    if (animation.data == NULL)
        game_fatal("Shell\\Options.ANM");
    object = resource_create(asset, animation);
    shell_session.options_model = object;
    resources->data = asset_read_file("Shell\\OptTable.tbl", &resources->bytes);
    if (resources->data == NULL || resources->bytes < 4u + sizeof(offsets))
        game_fatal("Invalid options resource table");
    memcpy(offsets, resources->data + 4u, sizeof(offsets));
    for (idx = 0u; idx < 20u; ++idx)
        if (offsets[idx] > resources->bytes)
            game_fatal("Invalid options resource offset");
    offset = offsets[0];
    tex_parse_data(&options_image, resources->data + offset, resources->bytes - offset);
    if ((options_image.flags & 8u) == 0u)
        game_fatal("Missing options palette");
    if (options_image.pal_rect.w > 0 && (uint32)options_image.pal_rect.w > options_image.pal_bytes / 2u)
        game_fatal("Invalid options palette span");
    colors = resources->data + (options_image.pal_pix - resources->data);
    for (idx = 0; (sint32)idx < options_image.pal_rect.w; ++idx)
    {
        memcpy(&pal_color, colors + idx * 2u, sizeof(pal_color));
        color = pal_color;
        gray = (29 * (color & 31) + 150 * ((color >> 5) & 31) + 29 * ((color >> 10) & 31)) / 256;
        pal_color = (uint16)(1057 * gray);
        memcpy(colors + idx * 2u, &pal_color, sizeof(pal_color));
    }
    for (idx = 0u; idx < SHELL_OPTIONS_TEXTURE_COUNT; ++idx)
    {
        offset = offsets[idx];
        tex_parse_data(&resources->texs[idx], resources->data + offset, resources->bytes - offset);
    }
    resources->background = resources->data + offsets[19];
    resources->background_bytes = resources->bytes - offsets[19];
    for (;;)
    {
        /* keep the menu track across options transitions */
        /* (void)audio_play_music(0); */
        transition_stop(0);
        (void)SetDispMask(0);
        video_setup_bitmap_disp(1);
        shell_clear_scr();
        (void)lighting_clear_color();
        lighting_set(0, shell_scene.key_light.v, 0xFFFFFF);
        lighting_set(1, shell_scene.options_fill_light.v, 0x404080);
        (void)matrix_set_identity(&matrix);
        translation.vx = shell_scene.selection_camera.vx;
        translation.vy = shell_scene.selection_camera.vy;
        translation.vz = shell_scene.selection_camera.vz;
        (void)TransMatrix(&matrix, &translation);
        (void)camera_set(&matrix, 512);
        (void)model_draw_prepare();
        video_setup_bitmap_draw();
        bitmap_draw_img(resources->background, resources->background_bytes, 0, 0, NULL, 0);
        height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
        options_heading = vram_save_region(0, 442 - (height >> 1), 224, height);

        height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
        row_area.h = ((uint16)(9 * (height + 2)));
        for (idx = 0; idx < 9; ++idx)
        {
            height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
            x = row_area.x;
            y = row_area.y;
            width = row_area.w;
            rows[idx] = vram_save_region(x, y + idx * (height + 2), width, height);
        }
        for (;;)
        {
            shell_restore_footer(4, shell_footer_menu);
            shell_draw_options(0, sel);
            (void)resource_clear_materials(shell_session.options_model);
            rect.x = 224;
            rect.y = 48;
            rect.w = 416;
            rect.h = 372;
            video_draw_solid_rect(&rect, 0);
            (void)SetDispMask(1);
            result = 0;
            switch (shell_option_items[sel].action)
            {
                case SHELL_OPTION_PROFILE:
                    result = shell_show_profile(0);
                    break;
                case SHELL_OPTION_SAVE:
                    shell_profile_file_action(0);
                    break;
                case SHELL_OPTION_DIFFICULTY:
                    (void)shell_show_difficulty(0);
                    break;
                case SHELL_OPTION_CONTROLLER_1:
                    (void)shell_show_pad(0, 0);
                    break;
                case SHELL_OPTION_CONTROLLER_2:
                    (void)shell_show_pad(0, 1);
                    break;
                case SHELL_OPTION_AUDIO:
                    (void)shell_show_audio(0);
                    break;
                case SHELL_OPTION_SCREEN:
                    (void)shell_show_scr_offset(0);
                    break;
                case SHELL_OPTION_CREDITS:
                    result = shell_show_credits();
                    /* credits owns its soundtrack until the player closes */
                    (void)audio_play_music(0);
                    break;
                case SHELL_OPTION_LOAD:
                    shell_profile_file_action(1);
                    break;
                default:
                    GAME_DEBUG_FPRINTF(stderr, "V8: unresolved Shell options action %u\n", (unsigned)shell_option_items[sel].action);
                    abort();
            }
            if (result < 0)
            {
                (void)vram_release(rows[8], 0);
                break;
            }
            pad_bits0 = input_buttons.pad[0];
            input = pad_bits0 | input_buttons.pad[1];
            video_setup_bitmap_draw();
            height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
            y = row_area.y;
            x = row_area.x;
            (void)vram_blit(rows[sel], x, y + sel * (height + 2));
            if ((input & 0x10000000) != 0 && sel > 0)
                --sel;
            if ((input & 0x40000000) != 0 && sel < 8)
                ++sel;
            if ((input & 0x900000) != 0)
            {
                for (idx = 0; idx < 9; ++idx)
                    (void)vram_release(rows[idx], 0);
                (void)vram_release(options_heading, 0);
                options_heading = NULL;
                (void)resource_destroy(shell_session.options_model);
                free(resources->data);
                tex_forget_src();
                shell_session.options_model = 0u;
                memset(resources, 0, sizeof(*resources));
                return;
            }
        }
    }
}

static uint32 shell_show_difficulty(uint32 active)
{
    SCREEN_CAPTURE *handle;

    uint32 saved;
    VRAM_NODE *allocation;
    FONT *font;
    OBJECT *model0, *model1;
    uint32 x, y, z, desired, angle, tick, pad_bits0, input, sound, val, result;
    sint32 step;
    FUNCTION_MARKER(0x00008348u, "SHELL.DLL");
    XASSERT(game_options.difficulty < 3u);
    if (game_options.difficulty >= 3u)
        game_fatal("Invalid difficulty setting");
    handle = scr_capture_create(&shell_options_layout.difficulty_capture, 184u, 24u, 0u);
    saved = game_options.difficulty;
    allocation = vram_allocate(16u, 8u, 1u, 1u, 1u, 1u);
    font = shell_font_create(SHELL_FONT_TITLE, 1u);
    font->tint.r = 50u;
    font->tint.g = 115u;
    font->tint.b = 100u;
    font_draw_aligned(font, shell_settings_text.difficulty_title, &shell_options_layout.title, 2u, 0u, 0u);
    (void)font_destroy(font);
    model0 = object_create_hierarchy(shell_session.options_model, 0u, &object_base_type, 0u);
    model0->model->render_flags = 64u;
    x = shell_scene.marker_origin.vx;
    y = shell_scene.marker_origin.vy;
    z = shell_scene.marker_origin.vz;
    model0->pos.x = x;
    model0->pos.y = y;
    model0->pos.z = z;
    (void)object_update_extent(model0);
    (void)object_update_matrix(model0);
    model1 = object_create_hierarchy(shell_session.options_model, 1u, &object_base_type, 8u);
    desired = ((uint32)(sint8)game_options.difficulty << 12u) / 3u;
    x = shell_scene.marker_origin.vx;
    y = shell_scene.marker_origin.vy;
    z = shell_scene.marker_origin.vz;
    model1->pos.x = x;
    model1->pos.y = y;
    model1->pos.z = z;
    model1->rotation.y = (uint16)desired;
    (void)object_update_extent(model1);
    font = shell_font_create(SHELL_FONT_MENU, 1u);
    for (;;)
    {
        val = font->tint.rgbc & 0xFF000000u;
        font->tint.rgbc = val | (active != 0u ? 0x808080u : 0x404040u);
        video_draw_solid_rect(&shell_options_layout.difficulty_val, 0u);
        val = ((sint8)game_options.difficulty);
        font_draw_aligned(font, shell_settings_text.difficulty[val], &shell_options_layout.difficulty_val, 10u, 0u, 0u);
        if (active != 0u)
        {
            font->tint.r = 0u;
            font->tint.g = 128u;
            font->tint.b = 0u;
            font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.difficulty_val, 8u, 0u, 0u);
            font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.difficulty_val, 9u, 0u, 0u);
        }
        do
        {
            desired = ((uint32)(sint8)game_options.difficulty << 12u) / 3u;
            angle = (uint16)model1->rotation.y;
            step = (sint16)((desired - angle) << 4u);
            model1->rotation.y = (uint16)(angle + (step / 256));
            (void)video_swap_buffer();
            tick = game_clock.anim_tick;
            game_clock.anim_tick = ((uint16)(tick + 1u));
            (void)object_animate_tree(model1, ((sint32)(sint16)tick));
            (void)object_update_matrix(model1);
            scr_capture_draw(handle, 0u);
            (void)render_object(model1);
            (void)render_object(model0);
            DrawOTag(video_state.ordering + 4095u);
            (void)VSync(0);
            (void)DrawSync(0);
            (void)scr_capture_restore(handle);
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            input = pad_bits0 | input_buttons.pad[1];
        } while ((input & (active != 0u ? 0xA8D00000u : 0x58D00000u)) == 0u);
        video_setup_bitmap_draw();
        if (active != 0u)
        {
            sound = (input & 0x900000u) != 0u ? 13u : ((input & 0x8400000u) != 0u ? 8u : 9u);
            audio_play_effect(1u, shell_session.sound_bank, sound);
            if ((sint32)input < 0)
                game_options.difficulty = ((uint8)(game_options.difficulty - 1u));
            if ((input & 0x20000000u) != 0u)
                game_options.difficulty = ((uint8)(game_options.difficulty + 1u));
            if ((input & 0x900000u) != 0u)
                game_options.difficulty = ((uint8)saved);
            if ((input & 0x8500000u) != 0u)
            {
                active = 0u;
                shell_restore_footer(4u, shell_footer_menu);
                shell_draw_options(0u, 2u);
            }
            val = (((sint8)game_options.difficulty) + 3u) % 3u;
            game_options.difficulty = ((uint8)val);
        }
        else
        {
            (void)audio_start_effect(1u, shell_session.sound_bank, (input & 0x8500000u) != 0u ? 8u : 0u);
            if ((input & 0x50100000u) != 0u)
            {
                val = 0x08400000u;
                break;
            }
            if ((input & 0x8400000u) != 0u)
            {
                active = 1u;
                shell_draw_options(1u, 2u);
            }
        }
        if ((input & 0x800000u) != 0u)
        {
            val = 0x00800000u;
            break;
        }
    }
    result = scr_capture_destroy(handle, val);
    object_destroy_tree(model0);
    (void)object_destroy_tree(model1);
    result = font_destroy(font);
    return vram_release(allocation, result);
}

static void shell_show_scr_offset(uint32 active)
{
    SCREEN_CAPTURE *handle;

    OBJECT *object;
    FONT *font;
    uint32 saved_x, saved_y, x, y, z;
    uint32 tick, pad_bits0, input, angle_x, angle_y, raw, result;
    sint32 pos;
    FUNCTION_MARKER(0x0000A0D4u, "SHELL.DLL");
    handle = scr_capture_create(&shell_options_layout.scr_offset_capture, 184u, 0xFFFFFFECu, 0u);
    object = object_create_hierarchy(shell_session.options_model, 5u, &object_base_type, 8u);
    font = shell_font_create(SHELL_FONT_TITLE, 1u);
    saved_x = (uint8)game_options.scr_x;
    saved_y = (uint8)game_options.scr_y;
    x = shell_scene.scr_origin.vx;
    y = shell_scene.scr_origin.vy;
    z = shell_scene.scr_origin.vz;
    object->pos.x = x;
    object->pos.y = y;
    object->pos.z = z;
    (void)object_update_extent(object);
    font->tint.r = 50u;
    font->tint.g = 115u;
    font->tint.b = 100u;
    font_draw_aligned(font, shell_settings_text.scr_title, &shell_options_layout.title, 2u, 0u, 0u);
    (void)font_destroy(font);
    for (;;)
    {
        (void)video_swap_buffer();
        tick = game_clock.anim_tick;
        game_clock.anim_tick = ((uint16)(tick + 1u));
        (void)object_animate_tree(object, ((sint32)(sint16)tick));
        angle_y = (uint16)object->rotation.y;
        angle_x = (uint16)object->rotation.x;
        object->rotation.y = (uint16)(angle_y + 17u);
        object->rotation.x = (uint16)(angle_x + 13u);
        (void)object_update_matrix(object);
        scr_capture_draw(handle, 0u);
        (void)render_object(object);
        DrawOTag(video_state.ordering + 4095u);
        (void)VSync(0);
        (void)DrawSync(0);
        (void)scr_capture_restore(handle);
        input_poll();
        pad_bits0 = input_buttons.pad[0];
        input = pad_bits0 | input_buttons.pad[1];
        video_setup_bitmap_draw();
        if (active != 0u)
        {
            if ((input & 0xF0000000u) != 0u)
                audio_play_effect(1u, shell_session.sound_bank, 9u);
            if ((input & 0x1000u) != 0u)
            {
                pos = game_options.scr_y;
                raw = (uint8)game_options.scr_y;
                if (pos > 0)
                    game_options.scr_y = ((uint8)(raw - 1u));
            }
            if ((input & 0x4000u) != 0u)
            {
                pos = game_options.scr_y;
                raw = (uint8)game_options.scr_y;
                if (pos < 16)
                    game_options.scr_y = ((uint8)(raw + 1u));
            }
            if ((input & 0x8000u) != 0u)
            {
                pos = game_options.scr_x;
                raw = (uint8)game_options.scr_x;
                if (pos >= -10)
                    game_options.scr_x = ((uint8)(raw - 1u));
            }
            if ((input & 0x2000u) != 0u)
            {
                pos = game_options.scr_x;
                raw = (uint8)game_options.scr_x;
                if (pos < 16)
                    game_options.scr_x = ((uint8)(raw + 1u));
            }
            if ((input & 0x900000u) != 0u)
            {
                game_options.scr_x = ((uint8)saved_x);
                game_options.scr_y = ((uint8)saved_y);
            }
            options_apply_video();
            if ((input & 0x8D00000u) != 0u)
            {
                (void)audio_start_effect(1u, shell_session.sound_bank, (input & 0x900000u) != 0u ? 13u : 8u);
                video_draw_solid_rect(&shell_options_layout.scr_offset_notice, 0u);
                active = 0u;
                shell_restore_footer(4u, shell_footer_menu);
                shell_draw_options(0u, 6u);
            }
        }
        else
        {
            if ((input & 0x50100000u) != 0u)
                break;
            if ((input & 0x8400000u) != 0u)
            {
                font = shell_font_create(SHELL_FONT_MENU, 1u);
                (void)audio_start_effect(1u, shell_session.sound_bank, 8u);
                font_draw_aligned(font, shell_menu_text.scr_notice, &shell_options_layout.scr_offset_notice, 2u, 0u, 0u);
                (void)font_destroy(font);
                active = 1u;
                shell_draw_options(1u, 6u);
            }
        }
        if ((input & 0x800000u) != 0u)
            break;
    }
    result = audio_start_effect(1u, shell_session.sound_bank, (input & 0x900000u) != 0u ? 8u : 0u);
    result = scr_capture_destroy(handle, result);
    object_destroy_tree(object);
}

/* Typed host-text closure of the original width calculation */

/* Flags10 assign both coordinates before rendering a local formatted string */
static void draw_centered_text(FONT *font, const char *text, const PSX_RECT *rect)
{
    uint32 width, x, y, rect_coord, rect_extent, height, delta, adjusted;
    width = font_measure(font, (const uint8 *)text);
    rect_extent = (rect->w);
    rect_coord = (rect->x);
    x = rect_coord + ((rect_extent - width) >> 1u);

    rect_extent = (rect->h);
    height = font->glyph_height;
    rect_coord = (rect->y);
    delta = rect_extent - height;
    adjusted = delta + (delta >> 31u);
    y = rect_coord + ((adjusted >> 1u) | (adjusted & 0x80000000u));
    font_draw(font, (const uint8 *)text, x, y);
}

static void shell_show_audio(uint32 active)
{
    SCREEN_CAPTURE *handle;

    OBJECT *object, *child;
    FONT *font;
    uint32 sel = 0u, initialized = 0u;
    uint32 saved_music, saved_effects, saved_mono, mono, music, effects;
    uint32 x, y, z, pad_bits0, input, val, result, carrier, angle;
    VECTOR3 pos[3];
    sint32 kind, coefficient, volume, product_y, product_z, step, change;
    char text[32];
    FUNCTION_MARKER(0x000097E0u, "SHELL.DLL");
    handle = scr_capture_create(&shell_options_layout.audio_capture, 184u, 128u, 0u);
    object = object_create_hierarchy(shell_session.options_model, 60u, &object_base_type, 0u);
    saved_music = audio_settings.music_volume;
    saved_mono = audio_settings.mono;

    saved_effects = audio_settings.effects_volume;
    font = shell_font_create(SHELL_FONT_TITLE, 1u);
    font->tint.r = 50u;
    font->tint.g = 115u;
    font->tint.b = 100u;
    font_draw_aligned(font, shell_settings_text.audio_title, &shell_options_layout.title, 2u, 0u, 0u);
    (void)font_destroy(font);
    font = shell_font_create(SHELL_FONT_MENU, 1u);
    child = object->child;
    while (child != NULL)
    {
        kind = child->id;
        XASSERT(kind >= 0);
        if (kind < 3)
        {
            pos[kind] = child->pos;
            initialized |= 1u << (uint32)kind;
        }
        child = child->next;
    }
    (void)initialized;
    x = shell_scene.audio_origin.vx;
    y = shell_scene.audio_origin.vy;
    z = shell_scene.audio_origin.vz;
    object->pos.x = x;
    object->pos.y = y;
    object->pos.z = z;
    (void)object_update_extent(object);
    object->rotation.x = 170u;
    for (;;)
    {
        video_setup_bitmap_draw();
        font->tint.r = 128u;
        font->tint.g = 128u;
        font->tint.b = 128u;
        (void)VSync(0);
        video_draw_solid_rect(&shell_options_layout.audio_clear, 0u);
        if (active != 0u)
        {
            if (sel < 2u)
            {
                volume = (sint16)(sel == 0u ? audio_settings.music_volume : audio_settings.effects_volume);
                (void)snprintf(text, sizeof(text), "%i", ((100 * volume + 8192) / 16384));
            }
            else
            {
                mono = audio_settings.mono;
                (void)snprintf(text, sizeof(text), "%s", (mono != 0u ? shell_settings_text.mono : shell_settings_text.stereo));
            }
            font_draw_aligned(font, shell_settings_text.audio_label[sel], &shell_options_layout.audio_label, 10u, 0u, 0u);
            draw_centered_text(font, text, &shell_options_layout.audio_val);
            font->tint.r = 0u;
            font->tint.g = 128u;
            font->tint.b = 0u;
            font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.audio_label, 8u, 0u, 0u);
            font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.audio_label, 9u, 0u, 0u);
            font_draw_aligned(font, pad_text_glyph_89, &shell_options_layout.audio_val, 2u, 0u, 0u);
            font_draw_aligned(font, pad_text_glyph_8a, &shell_options_layout.audio_val, 6u, 0u, 0u);
        }
        for (;;)
        {
            (void)video_swap_buffer();
            child = object->child;
            while (child != NULL)
            {
                child->model->render_flags = 0xFFFCu;
                kind = child->id;
                if (kind == 0 || kind == 1)
                {
                    XASSERT((initialized & (1u << (uint32)kind)) != 0u);
                    coefficient = child->transform.m[1][2];
                    volume = (sint16)(kind == 0 ? audio_settings.music_volume : audio_settings.effects_volume);
                    product_y = coefficient * volume;
                    product_z = child->transform.m[2][2] * volume;
                    y = pos[kind].y;
                    child->pos.y = y + (product_y / 4096);
                    z = pos[kind].z;
                    child->pos.z = z + (product_z / 4096);
                }
                else if (kind == 2)
                    child->rotation.x = audio_settings.mono != 0u ? (uint16)-682 : 682u;
                (void)object_update_matrix(child);
                child = child->next;
            }
            angle = (uint16)object->rotation.y;
            volume = object->rotation.y;
            if (active != 0u)
            {
                step = (sint16)((-angle) << 4u);
                val = volume + (uint32)(step / 256);
            }
            else
                val = volume + 17u;
            object->rotation.y = (uint16)val;
            (void)object_update_matrix(object);
            scr_capture_draw(handle, 0u);
            (void)render_object(object);
            DrawOTag(video_state.ordering + 4095u);
            (void)VSync(0);
            (void)DrawSync(0);
            (void)scr_capture_restore(handle);
            (void)input_poll();
            pad_bits0 = input_buttons.pad[0];
            input = pad_bits0 | input_buttons.pad[1];
            if ((input & 0x50000000u) != 0u || (active != 0u && sel < 2u && (input & 0x5000u) != 0u) || (input & 0xA8D00000u) != 0u)
                break;
        }
        if (active != 0u)
        {
            if (sel < 2u)
            {
                volume = (sint16)(sel == 0u ? audio_settings.music_volume : audio_settings.effects_volume);
                change = ((input >> 12u) & 1u);
                if ((input & 0x4000u) != 0u)
                    --change;
                volume += change * 256;
                if (volume < 0)
                    volume = 0;
                if (volume > 16383)
                    volume = 16383;
                if (sel == 0u)
                    audio_settings.music_volume = (uint16)volume;
                else
                    audio_settings.effects_volume = (uint16)volume;
                if (sel == 1u)
                {
                    val = ((sint16)audio_settings.effects_volume);
                    (void)audio_set_voice_volume(2u, (val << 16u) + val, val);
                }
            }
            else if ((input & 0x50000000u) != 0u)
                audio_settings.mono = (input & 0x10000000u) != 0u;
            music = audio_settings.music_volume;
            mono = audio_settings.mono;
            effects = audio_settings.effects_volume;
            (void)audio_set_settings(mono == 0u, music, effects);
            if ((sint32)input < 0)
                --sel;
            sel += (input & 0x20000000u) != 0u ? 4u : 3u;
            sel %= 3u;
            if ((input & 0x8500000u) != 0u)
            {
                active = 0u;
                shell_restore_footer(4u, shell_footer_menu);
                shell_draw_options(0u, 5u);
            }
            if ((input & 0xA8D00000u) != 0u || (sel >= 2u && (input & 0x50000000u) != 0u))
            {
                val = (input & 0x900000u) != 0u ? 13u : ((input & 0x8400000u) != 0u ? 8u : 0u);
                result = audio_start_effect(1u, shell_session.sound_bank, val);
                (void)audio_stop_voice(2u, result);
            }
        }
        else
        {
            (void)audio_start_effect(1u, shell_session.sound_bank, (input & 0x8500000u) != 0u ? 8u : 0u);
            if ((input & 0x50100000u) != 0u)
                break;
            if ((input & 0x8400000u) != 0u)
            {
                active = 1u;
                shell_draw_options(1u, 5u);
            }
        }
        carrier = 0x80060000u;
        if ((input & 0x900000u) != 0u)
        {
            audio_settings.mono = (uint8)saved_mono;
            audio_settings.music_volume = (uint16)saved_music;
            audio_settings.effects_volume = (uint16)saved_effects;
            carrier = audio_set_settings(saved_mono == 0u, saved_music, saved_effects);
        }
        if (active != 0u && sel == 1u && (input & 0xA8400000u) != 0u)
            (void)audio_start_effect(2u, shell_session.sound_bank, 15u);
        else if (active == 0u || sel != 1u)
            (void)audio_stop_voice(2u, active == 0u ? carrier : 0x800000u);
        if ((input & 0x800000u) != 0u)
            break;
    }
    result = font_destroy(font);
    result = scr_capture_destroy(handle, result);
    object_destroy_tree(object);
}

static uint32 shell_show_pad(uint32 active, uint32 player)
{
    SCREEN_CAPTURE *handle;

    OBJECT *indicator, *pad = NULL, *child;
    MODEL *indicator_model;
    const OBJECT_TEMPLATE *marker = NULL;
    FONT *font, *title_font;
    uint32 type = 0xFFFFFFFFu, detected, dual = 0u, control_mask = 0u;
    const SHELL_CONTROLLER_INFO *type_entry;
    const uint8 *const *options;
    const uint8 *text;
    uint32 option_count;
    const PAD_REPORT *raw;
    uint32 sel = 0u, mask, map_low = 0u, map_high = 0u, axis_map = 0u;
    uint32 val, pad_bits0, input, x, y, z, flags, shift, tick;
    uint32 calibrating = 0u, minimum = 0u, maximum = 0u, axis_idx, sample;
    uint32 target, angle, result, up, down, dir_mask, commit, exit_v0;
    sint32 binding, kind, axis, step;
    uint64 packed, bits;
    PSX_RECT heading = {224, 48, 416, 56}, range;
    FUNCTION_MARKER(0x000088B4u, "SHELL.DLL");
    handle = scr_capture_create(&shell_options_layout.pad_capture, 184u, 128u, 0u);
    indicator = object_create_hierarchy(shell_session.options_model, 86u, &object_base_type, 8u);
    font = shell_font_create(SHELL_FONT_MENU, 1u);

    flags = indicator->flags;
    raw = &input_queue.live[player];
    indicator_model = indicator->model;
    indicator->flags = flags | 0x410u;
    indicator_model->render_flags = 0xFFF8u;
    for (;;)
    {
        detected = input_pad_type(player);
        if (detected != type || (pad_rumble[player].init_state == 2u) != dual)
        {
            title_font = shell_font_create(SHELL_FONT_TITLE, 1u);
            title_font->tint.r = 50u;
            title_font->tint.g = 115u;
            title_font->tint.b = 100u;
            font->tint.r = 50u;
            font->tint.g = 115u;
            font->tint.b = 100u;
            video_setup_bitmap_draw();
            video_draw_solid_rect(&heading, 0u);
            type = input_pad_type(player);
            type_entry = &shell_pads[type];
            font_draw_aligned(title_font, type_entry->title, &heading, 2u, 0u, 0u);
            (void)font_destroy(title_font);
            dual = pad_rumble[player].init_state == 2u;
            if (dual != 0u)
                font_draw_aligned(font, pad_text_dual_shock_notice, &heading, 6u, 0u, 0u);
            if (pad != NULL)
                (void)object_destroy_tree(pad);
            pad = object_create_hierarchy(shell_session.options_model, type_entry->model, &object_base_type, 0u);
            x = shell_scene.vehicle_origin.vx;
            y = shell_scene.vehicle_origin.vy;
            z = shell_scene.vehicle_origin.vz;
            pad->pos.x = x;
            pad->pos.y = y;
            pad->pos.z = z;
            pad->rotation.x = 341u;
            (void)object_update_extent(pad);
            mask = type_entry->controls;
            val = mask & 0xFFFFF7FFu;
            control_mask = val;
            if (dual != 0u)
                control_mask = val | 0x800u;
            mask = control_mask;
            sel = 0u;
            if (mask != 0u)
                while ((mask & (1u << sel)) == 0u)
                    ++sel;
            calibrating = 0u;
            map_low = input_bindings.buttons[player][type].low;
            map_high = input_bindings.buttons[player][type].high;
            axis_map = input_bindings.axes[player][type];
        }
        type_entry = &shell_pads[type];
        XASSERT(sel < 16u || sel - 16u < type_entry->axis_count);
        if (sel >= 16u && sel - 16u >= type_entry->axis_count)
            game_fatal("Invalid controller axis selection");
        if (sel < 16u)
        {
            packed = ((uint64)map_high << 32u) | map_low;
            binding = (sint32)((packed >> (sel * 4u)) & 15u);
        }
        else
            binding = ((axis_map >> (((sel - 16u) * 4u) & 31u)) & 15u);
        video_draw_solid_rect(&shell_pad_val_clear, 0u);
        if (active != 0u)
        {
            option_count = sel >= 16u ? type_entry->axis_action_count : type_entry->button_count;
            XASSERT(binding >= 0 && (uint32)binding < option_count);
            if (binding < 0 || (uint32)binding >= option_count)
                game_fatal("Invalid controller action binding");
            font->tint.r = 128u;
            font->tint.g = 128u;
            font->tint.b = 128u;
            if (sel == 11u)
            {
                options = shell_pad_toggle;
                val = binding & 1u;
            }
            else
            {
                options = (sel >= 16u ? type_entry->axes : type_entry->buttons);
                val = binding;
            }
            text = options[val];
            font_draw_aligned(font, text, &shell_options_layout.pad_val, 10u, 0u, 0u);
            if (sel - 4u < 4u)
            {
                val = font->tint.rgbc;
                flags = shell_pad_button_colors[sel - 4u];
                font->tint.rgbc = (val & 0xFF000000u) | flags;
            }
            if (sel >= 16u || (control_mask & (1u << sel)) != 0u)
                text = shell_pad_labels[sel + (sel >= 16u && type == 3u ? 4u : 0u)];
            else
                text = pad_text_none;
            font_draw_aligned(font, text, &shell_options_layout.pad_label, 10u, 0u, 0u);
            if (sel >= 16u && dual == 0u)
            {
                font->tint.r = 64u;
                font->tint.g = 64u;
                font->tint.b = 64u;
                text = (calibrating != 0u ? pad_text_start_when_done : pad_text_calibrate);
                font_draw_aligned(font, text, &shell_options_layout.pad_val, 6u, 0u, 0u);
            }
            font->tint.g = 128u;
            font->tint.r = 0u;
            font->tint.b = 0u;
            if (type != 3u || sel < 16u)
            {
                font_draw_aligned(font, pad_text_glyph_87, &shell_options_layout.pad_val, 8u, 0u, 0u);
                font_draw_aligned(font, pad_text_glyph_88, &shell_options_layout.pad_val, 9u, 0u, 0u);
            }
            font_draw_aligned(font, pad_text_glyph_89, &shell_options_layout.pad_label, 2u, 0u, 0u);
            font_draw_aligned(font, pad_text_glyph_8a, &shell_options_layout.pad_label, 6u, 0u, 0u);
            marker = object_find_template(pad, (sel + 0x8000u) & 0xFFFFu);
            if (marker != NULL)
                (void)object_attach_template(pad, marker, indicator);
            indicator->rotation.x = 0u;
            indicator->rotation.y = 0u;
            indicator->rotation.z = 0u;
        }
        axis_idx = sel - 16u;
        for (;;)
        {
            child = pad->child;
            while (child != NULL)
            {
                if (child != indicator && type == 3u)
                {
                    kind = child->id;
                    if (kind == 0)
                        child->rotation.z = (uint16)((raw->axes[0] - 128u) << 4u);
                    else
                    {
                        axis = -raw->axes[(uint32)kind];
                        child->rotation.x = (uint16)(682 * axis / 256);
                    }
                }
                else if (child != indicator && type >= 4u)
                {
                    kind = child->id;
                    if (kind < 2)
                    {
                        axis = raw->axes[kind * 2u] - 128;
                        kind = child->id;
                        child->rotation.z = (uint16)(682 * axis / 256);
                        axis = raw->axes[1u + kind * 2u] - 128;
                        child->rotation.x = (uint16)(682 * axis / 256);
                    }
                }
                (void)object_update_matrix(child);
                child = child->next;
            }
            (void)video_swap_buffer();
            scr_capture_draw(handle, 0u);
            if (active != 0u && marker != NULL)
            {
                target = (uint16)marker->rotation.y;
                angle = (uint16)pad->rotation.y;
                step = (sint16)((target - angle) << 4u);
                val = angle + (step / 256);
            }
            else
                val = (uint16)pad->rotation.y + 17u;
            pad->rotation.y = (uint16)val;
            (void)object_update_matrix(pad);
            tick = game_clock.anim_tick;
            game_clock.anim_tick = ((uint16)(tick + 1u));
            (void)object_animate_tree(indicator, ((sint32)(sint16)tick));
            if (active != 0u && calibrating != 0u && sel >= 16u)
            {
                range.x = (sint16)(minimum + 64u);
                range.y = 222;
                range.w = (sint16)(maximum - minimum);
                range.h = 16;
                sample = raw->axes[axis_idx];
                video_draw_solid_rect(&shell_pad_axis_border, 0xFFFFFFu);
                video_draw_solid_rect(&shell_pad_axis_clear, 0u);
                video_draw_solid_rect(&range, 0x8000u);
                video_draw_line(sample + 64u, 222u, sample + 64u, 238u, 0xFF00u);
            }
            (void)render_object(pad);
            DrawOTag(video_state.ordering + 4095u);
            (void)VSync(0);
            (void)DrawSync(0);
            (void)scr_capture_restore(handle);
            (void)input_poll();
            if (active != 0u && sel >= 16u && dual == 0u)
            {
                if (calibrating == 0u)
                {
                    val = input_buttons.pad[player];
                    if ((val & 0x200000u) != 0u)
                    {
                        sample = raw->axes[sel - 16u];
                        calibrating = 1u;
                        minimum = sample;
                        maximum = sample;
                        break;
                    }
                }
                else
                {
                    sample = raw->axes[axis_idx];
                    val = input_buttons.pad[player];
                    input_buttons.pad[player] = 0u;
                    if (sample < minimum)
                        minimum = sample;
                    if (maximum < sample)
                        maximum = sample;
                    if ((val & 0x08000000u) != 0u)
                    {
                        target = type == 3u && sel >= 17u ? (minimum + maximum) / 2u : sample;
                        (void)input_calibrate_axis(input_axis_curve[player][sel - 16u], minimum, target, maximum);
                        calibrating = 0u;
                        break;
                    }
                }
            }
            if (input_pad_type(player) != type || (pad_rumble[player].init_state == 2u) != dual)
                break;
            pad_bits0 = input_buttons.pad[0];
            input = pad_bits0 | input_buttons.pad[1];
            if ((input & 0x50900000u) != 0u)
                break;
            if ((input_buttons.pad[player] & 0xA8400000u) != 0u)
                break;
        }
        if (indicator->back != NULL)
            (void)object_detach(indicator);
        pad_bits0 = input_buttons.pad[0];
        input = pad_bits0 | input_buttons.pad[1];
        val = (input & 0x900000u) != 0u ? 13u : ((input & 0x8500000u) != 0u ? 8u : 0u);
        (void)audio_start_effect(1u, shell_session.sound_bank, val);
        video_setup_bitmap_draw();
        if (active != 0u)
        {
            if (type != 3u || sel < 16u)
            {
                if ((sint32)input_buttons.pad[player] < 0)
                {
                    binding = (binding - 1u);
                    if (binding < 0)
                    {
                        do
                        {
                            options = (sel >= 16u ? type_entry->axes : type_entry->buttons);
                            binding = (binding + 1u);
                        } while (options[binding + 1u] != 0u);
                    }
                }
                if ((input_buttons.pad[player] & 0x20000000u) != 0u)
                {
                    options = (sel >= 16u ? type_entry->axes : type_entry->buttons);
                    binding = (binding + 1u);
                    if (options[(uint32)binding] == 0u)
                        binding = 0;
                }
                if (sel < 16u)
                {
                    shift = sel * 4u;
                    packed = ((uint64)map_high << 32u) | map_low;
                    bits = (uint64)(sint64)binding << shift;
                    packed = (packed & ~((uint64)15u << shift)) | bits;
                    map_low = (uint32)packed;
                    map_high = (uint32)(packed >> 32u);
                }
                else
                {
                    shift = ((sel - 16u) * 4u) & 31u;
                    axis_map = (uint16)((axis_map & ~(15u << shift)) | ((uint32)binding << shift));
                }
            }
            val = input_buttons.pad[player];
            up = val & 0x10000000u;
            down = val & 0x40000000u;
            dir_mask = val & 0x50000000u;
            do
            {
                if (up != 0u)
                    --sel;
                if (down != 0u)
                    ++sel;
                mask = control_mask;
                sel &= 31u;
            } while (mask != 0u && (mask & (1u << sel)) == 0u && dir_mask != 0u);
            commit = 0u;
            if ((input_buttons.pad[player] & 0x8400000u) != 0u)
            {
                input_bindings.buttons[player][type].low = map_low;
                input_bindings.buttons[player][type].high = map_high;
                input_bindings.axes[player][type] = (uint16)axis_map;
                commit = (input_buttons.pad[player] & 0x8400000u) != 0u;
            }
            if (commit == 0u)
            {
                pad_bits0 = input_buttons.pad[0];
                input = pad_bits0 | input_buttons.pad[1];
                commit = (input & 0x100000u) != 0u;
            }
            if (commit != 0u)
            {
                type = 0xFFFFFFFFu;
                active = 0u;
                shell_restore_footer(4u, shell_footer_menu);
                shell_draw_options(0u, player + 3u);
            }
        }
        else
        {
            pad_bits0 = input_buttons.pad[0];
            input = pad_bits0 | input_buttons.pad[1];
            if ((input & 0x50100000u) != 0u)
            {
                exit_v0 = 0x08400000u;
                break;
            }
            if ((input & 0x8400000u) != 0u)
            {
                active = 1u;
                shell_draw_options(1u, player + 3u);
            }
        }
        pad_bits0 = input_buttons.pad[0];
        input = pad_bits0 | input_buttons.pad[1];
        if ((input & 0x800000u) != 0u)
        {
            exit_v0 = 0x00800000u;
            break;
        }
    }
    result = scr_capture_destroy(handle, exit_v0);
    object_destroy_tree(pad);
    (void)object_destroy_tree(indicator);
    return font_destroy(font);
}

static void shell_profile_set_blend(SPRITE_PACKET *packet, uint32 flags)
{
    uint32 val;
    FUNCTION_MARKER(0x80018C14u, "SLUS_005.10");
    val = packet->page.code[0];
    packet->spr.rgbc.code = (uint8)((flags & 3u) ^ 0x65u);
    packet->page.code[0] = (val & 0xFFFFFF9Fu) | (flags & 0x60u);
}

static void draw_corner(uint32 x0, uint32 y0, uint32 x1, uint32 y1)
{
    PSX_RECT rect;
    uint32 val;
    FUNCTION_MARKER(0x00007584u, "SHELL.DLL");
    const sint32 x0_signed = x0;
    const sint32 x1_signed = x1;
    if (x0_signed < x1_signed)
    {
        val = x1 - x0 + 1u;
        rect.x = (sint16)x0;
    }
    else
    {
        val = x0 - x1 + 1u;
        rect.x = (sint16)x1;
    }
    rect.w = (sint16)val;
    rect.y = (sint16)y0;
    const sint32 y0_signed = y0;
    const sint32 y1_signed = y1;
    if (y1_signed < y0_signed)
        rect.y = (sint16)(y0 - 1u);
    rect.h = 2;
    video_draw_solid_rect(&rect, 0xC0F9u);
    if (y0_signed < y1_signed)
    {
        val = y1 - y0 + 1u;
        rect.y = (sint16)y0;
    }
    else
    {
        val = y0 - y1 + 1u;
        rect.y = (sint16)y1;
    }
    rect.h = (sint16)val;
    rect.x = (sint16)x1;
    if (x0_signed < x1_signed)
        rect.x = (sint16)(x1 - 1u);
    rect.w = 2;
    video_draw_solid_rect(&rect, 0xC0F9u);
}

static void shell_draw_crossed_rect(const PSX_RECT *rect)
{
    uint32 x, y, width, height;
    FUNCTION_MARKER(0x00007668u, "SHELL.DLL");
    x = rect->x;
    y = rect->y;
    width = rect->w;
    height = rect->h;
    draw_corner(x, y, x + width, y + height);
    x = rect->x;
    width = rect->w;
    y = rect->y;
    height = rect->h;
    draw_corner(x + width, y + height, x, y);
}

/* Preserve caller-visible GTE state around the shared SDK service */
uint32 shell_lzc(uint32 flags)
{
    xport_gte_write_data(30u, flags);
    (void)xport_gte_read_data(31u);
    return Lzc(flags);
}

static uint32 shell_show_profile(uint32 mode)
{
    SPRITE_PACKET icons[15], frames[4];
    TEXTURE texs[15], frame_texs[4];
    FONT *font, *caption_font;
    uint32 idx, val, pad_bits0, input;
    const SHELL_OPTIONS_RESOURCES *resources = &shell_session.options_resources;
    uint32 x;
    uint32 y;
    const DVECTOR *pos;
    uint32 locks;
    uint32 progress;
    uint32 badge;
    uint32 pal;
    VRAM_NODE *saved = 0u;
    uint32 attempts = 0u;
    uint32 repeat = 0u, cursor = 0u, mask;
    const char *movie;
    sint32 sel = 0, next, code;
    uint8 password[14] = {0u};
    char letter[2];
    PSX_RECT rect;
    FUNCTION_MARKER(0x000076C0u, "SHELL.DLL");
    font = shell_font_create(SHELL_FONT_TITLE, 1u);
    font->tint.r = 50u;
    font->tint.g = 115u;
    font->tint.b = 100u;
    font_draw_aligned(font, shell_menu_text.profile_title, &shell_options_layout.title, 2u, 0u, 0u);
    (void)font_destroy(font);
    for (idx = 0u; idx < 15u; ++idx)
    {
        x = shell_profile_layout.icon[idx].vx;
        y = shell_profile_layout.icon[idx].vy;
        (void)spr_load_image(&icons[idx], &resources->texs[idx], &texs[idx], x + 4u, y + 4u);
        if (idx >= 2u)
        {
            (void)vram_release_clut(texs[idx].clut);
            texs[idx].clut = 0u;
        }
    }
    (void)spr_load_image(&frames[0], &resources->texs[15], &frame_texs[0], 0u, 0u);
    shell_profile_set_blend(&frames[0], 34u);
    (void)spr_load_image(&frames[1], &resources->texs[16], &frame_texs[1], 0u, 0u);
    shell_profile_set_blend(&frames[1], 34u);
    (void)spr_load_image(&frames[3], &resources->texs[17], &frame_texs[3], 0u, 0u);
    (void)spr_load_image(&frames[2], &resources->texs[18], &frame_texs[2], 0u, 0u);
    draw_corner(312u, 104u, 345u, 116u);
    draw_corner(312u, 189u, 345u, 177u);
    draw_corner(551u, 104u, 518u, 116u);
    draw_corner(551u, 189u, 518u, 177u);
    draw_corner(312u, 244u, 345u, 256u);
    draw_corner(312u, 329u, 345u, 317u);
    draw_corner(551u, 244u, 518u, 256u);
    draw_corner(551u, 329u, 518u, 317u);
    shell_draw_crossed_rect(&shell_profile_layout.crossed[0]);
    shell_draw_crossed_rect(&shell_profile_layout.crossed[1]);
    video_draw_solid_rect(&shell_profile_layout.accent[0], 0xC0F9u);
    video_draw_solid_rect(&shell_profile_layout.accent[1], 0xC0F9u);
    video_draw_solid_rect(&shell_profile_layout.accent[2], 0xC0F9u);
    video_draw_solid_rect(&shell_profile_layout.accent[3], 0xC0F9u);
    if ((shell_session.locked_characters & 0x1000u) == 0u)
    {
        video_draw_solid_rect(&shell_profile_layout.accent[4], 0xC0F9u);
        video_draw_solid_rect(&shell_profile_layout.accent[5], 0xC0F9u);
    }
    for (idx = 0u; idx < 13u; ++idx)
    {
        progress = idx < 12u ? campaign_character_progress(idx) : 0u;
        badge = progress == 3u ? 3u : 2u;
        x = (uint16)shell_profile_layout.icon[idx].vx;
        locks = shell_session.locked_characters;
        frames[badge].spr.p[0].xy.x = (sint16)x;
        y = (uint16)shell_profile_layout.icon[idx].vy;
        frames[badge].spr.p[0].xy.y = (sint16)y;
        if ((locks & (1u << idx)) == 0u)
        {
            pal = idx == 12u || (sint32)progress >= 2 ? 1u : 0u;
            val = texs[pal].clut;
            icons[idx].spr.p[0].attr = (uint16)val;
            DrawPrimNative(&icons[idx], sizeof(icons[idx]));
        }
        if (idx != 12u || (shell_session.locked_characters & 0x1000u) == 0u)
            DrawPrimNative(&frames[badge], sizeof(frames[badge]));
    }
    if ((shell_session.locked_characters & 0x2000u) == 0u)
    {
        val = texs[1].clut;
        icons[13].spr.p[0].attr = (uint16)val;
        DrawPrimNative(&icons[13], sizeof(icons[13]));
    }
    if ((shell_session.locked_characters & 0x4000u) == 0u)
    {
        val = texs[1].clut;
        icons[13].spr.p[0].attr = (uint16)val;
        DrawPrimNative(&icons[14], sizeof(icons[14]));
    }
    for (;;)
    {
        font = shell_font_create(SHELL_FONT_MENU, 1u);
        caption_font = shell_font_create(SHELL_FONT_DETAIL, 1u);
        if (mode == 2u)
        {
            rect.y = 360;
            rect.w = 20;
            rect.h = 64;
            for (idx = 0u; idx < 14u; ++idx)
            {
                val = password[idx];
                letter[0] = val < 26u ? (char)(val + 65u) : '_';
                letter[1] = 0;
                rect.x = (sint16)(236u + idx * 28u);
                val = font->tint.rgbc & 0xFF000000u;
                font->tint.rgbc = val | (idx == cursor ? 0x808080u : 0x404040u);
                draw_centered_text(font, letter, &rect);
            }
            rect.x = (sint16)(236u + cursor * 28u);
            font->tint.r = 0u;
            font->tint.g = 128u;
            font->tint.b = 0u;
            font_draw_aligned(font, pad_text_glyph_89, &rect, 2u, 0u, 0u);
            font_draw_aligned(font, pad_text_glyph_8a, &rect, 6u, 0u, 0u);
        }
        else if (mode == 1u)
        {
            badge = sel < 13 ? 1u : 0u;
            pos = &shell_profile_layout.icon[(uint32)sel];
            x = (uint16)pos->vx - 12u;
            rect.x = (sint16)x;
            frames[badge].spr.p[0].xy.x = (sint16)x;
            y = (uint16)pos->vy - 12u;
            rect.y = (sint16)y;
            val = (uint16)frames[badge].spr.w;
            frames[badge].spr.p[0].xy.y = (sint16)y;
            rect.w = (sint16)val;
            rect.h = ((uint16)frames[badge].spr.h);
            saved = vram_save_rect(&rect);
            DrawPrimNative(&frames[badge], sizeof(frames[badge]));
            font->tint.r = 128u;
            font->tint.g = 128u;
            font->tint.b = 128u;
            mask = 1u << (sel & 31u);
            if ((shell_session.locked_characters & mask) != 0u)
                font_draw_aligned(font, shell_menu_text.quest_status[0], &shell_options_layout.password_entry, 2u, 0u, 0u);
            else if (sel < SHELL_CHARACTER_COUNT)
                font_draw_aligned(font, shell_characters[(uint32)sel].name, &shell_options_layout.password_entry, 2u, 0u, 0u);
            else
            {
                font_draw_aligned(font, shell_location(14u - sel)->name, &shell_options_layout.password_entry, 2u, 0u, 0u);
            }
            if ((shell_session.locked_characters & mask) == 0u)
            {
                val = sel < 12 ? campaign_character_progress(sel) : 0u;
                font_draw_aligned(caption_font, shell_profile_status[val], &shell_options_layout.password_entry, 6u, 0u, 0u);
            }
        }
        for (;;)
        {
            (void)VSync(0);
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            input = pad_bits0 | input_buttons.pad[1];
            if (mode == 2u)
            {
                val = input & 0xF000u;
                if (val != 0u)
                {
                    if (repeat != 0u)
                    {
                        --repeat;
                        if (repeat == 0u)
                        {
                            input |= val << 16u;
                            repeat = 9u;
                            break;
                        }
                    }
                }
                else
                    repeat = 0u;
                if ((input & 0xF8500000u) != 0u)
                {
                    repeat = 30u;
                    break;
                }
            }
            else if (mode == 1u)
            {
                if ((input & 0x8700000u) != 0u)
                    break;
                if ((input & 0xF0000000u) != 0u)
                {
                    val = shell_lzc(input >> 1u);
                    next = shell_profile_layout.navigation[val - 1u][(uint32)sel];
                    if (next >= 0)
                    {
                        if (next == 12 && (shell_session.locked_characters & 0x1000u) != 0u)
                            sel = (27u - sel);
                        else
                            sel = next;
                        break;
                    }
                }
            }
            else if ((input & 0x58500000u) != 0u)
                break;
            if ((input & 0x800000u) != 0u)
                break;
        }
        (void)audio_start_effect(1u, shell_session.sound_bank, (input & 0x8D00000u) != 0u ? 8u : 0u);
        (void)font_destroy(font);
        (void)font_destroy(caption_font);
        if (mode == 2u)
        {
            video_draw_solid_rect(&shell_profile_layout.password_clear, 0u);
            if ((input & 0x8400000u) != 0u)
            {
                code = shell_find_cheat(password);
                if (code >= 0)
                {
                    val = match_state.cheats;
                    match_state.cheats = val | (1u << (code & 31u));
                    if (code == 1)
                        match_state.gravity = 5760u;
                    val = game_shell_locked_characters();
                    shell_session.locked_characters = val;
                    (void)audio_start_effect(1u, shell_session.sound_bank, 16u);
                    break;
                }
                if (campaign_decode_password(password) != 0u)
                {
                    val = game_shell_locked_characters();
                    shell_session.locked_characters = val;
                    break;
                }
                --attempts;
                (void)audio_start_effect(1u, shell_session.sound_bank, 11u);
                if (attempts == 0u)
                {
                    for (idx = 14u; idx != 0u; --idx)
                        password[idx - 1u] = 26u;
                    attempts = 3u;
                }
            }
            if ((sint32)input < 0)
                cursor = (cursor + 13u) % 14u;
            if ((input & 0x20000000u) != 0u)
                cursor = (cursor + 1u) % 14u;
            if ((input & 0x10000000u) != 0u)
                password[cursor] = (uint8)((password[cursor] + 26u) % 27u);
            if ((input & 0x40000000u) != 0u)
                password[cursor] = (uint8)((password[cursor] + 1u) % 27u);
            if ((input & 0x100000u) != 0u)
            {
                shell_restore_footer(4u, shell_footer_profile);
                mode = 1u;
            }
            continue;
        }
        if (mode == 1u)
        {
            video_draw_solid_rect(&shell_profile_layout.password_clear, 0u);
            val = vram_blit(saved, ((sint32)rect.x), ((sint32)rect.y));
            (void)vram_release(saved, val);
            if ((input & 0x8400000u) != 0u)
            {
                if ((match_state.cheats & 0x10u) != 0u)
                {
                    for (idx = 0u; idx < 12u; ++idx)
                    {
                        val = shell_ending_order[idx];
                        movie = shell_characters[val].movie;
                        game_movie_play(movie, 1u, 0x840u);
                        pad_bits0 = input_buttons.pad[0];
                        if (((pad_bits0 | input_buttons.pad[1]) & 0x08000000u) != 0u)
                            break;
                    }
                    return 0xFFFFFFFFu;
                }
                if (sel < 12 && (sint32)campaign_character_progress(sel) >= 2)
                {
                    movie = shell_characters[(uint32)sel].movie;
                    game_movie_play(movie, 1u, 0x8400000u);
                    return 0xFFFFFFFFu;
                }
                (void)audio_start_effect(1u, shell_session.sound_bank, 11u);
            }
            if ((input & 0x200000u) != 0u)
            {
                mode = 2u;
                attempts = 3u;
                for (idx = 14u; idx != 0u; --idx)
                    password[idx - 1u] = 26u;
                shell_restore_footer(3u, shell_footer_passcode);
            }
            if ((input & 0x100000u) != 0u)
            {
                mode = 0u;
                shell_restore_footer(4u, shell_footer_menu);
                shell_draw_options(0u, 0u);
            }
            if ((input & 0x800000u) != 0u)
                break;
            continue;
        }
        if ((input & 0x50900000u) != 0u)
            break;
        if ((input & 0x8400000u) != 0u)
        {
            mode = 1u;
            shell_restore_footer(4u, shell_footer_profile);
            shell_draw_options(1u, 0u);
        }
    }
    for (idx = 0u; idx < 15u; ++idx)
        (void)tex_release(&texs[idx]);
    (void)tex_release(&frame_texs[0]);
    (void)tex_release(&frame_texs[1]);
    (void)tex_release(&frame_texs[3]);
    (void)tex_release(&frame_texs[2]);
    return 0u;
}
