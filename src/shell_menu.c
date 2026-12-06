#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "object_lifecycle.h"
#include "game_diagnostics.h"
#include "psx.h"
#include "game.h"
#include "movie.h"
#include "bitmap.h"
#include "xport_trace.h"

uint32 shell_draw_footer(uint32 count, const uint8 *const *text)
{
    FUNCTION_MARKER(0x00001A30, "SHELL.DLL");
    FONT *font;
    uint32 idx = 0, odd = 1, divisor, x;
    PSX_RECT rect;
    font = shell_font_create(SHELL_FONT_MENU, 1);
    video_draw_solid_rect(&shell_footer_lines[0], 0x00326478);
    video_draw_solid_rect(&shell_footer_lines[1], 0);
    font->tint.r = 64;
    font->tint.g = 64;
    font->tint.b = 64;
    divisor = count << 1;
    while ((sint32)idx < (sint32)count)
    {
        x = (608 / (sint32)divisor) * odd;
        ++idx;
        rect.w = 0;
        rect.h = 0;
        odd += 2;
        rect.y = 442;
        rect.x = (sint16)x;
        font_draw_aligned(font, text[idx - 1u], &rect, 10, idx, divisor);
    }
    return font_destroy(font);
}

uint32 shell_select_mode(void)
{
    SCREEN_CAPTURE *spr;

    uint32 height;
    uint32 center;
    VRAM_NODE *line0;
    VRAM_NODE *line1;
    FONT *font;
    OBJECT *object;
    uint32 last = 0xFFFFFFFF;
    uint32 cur = 0;
    uint32 minimum = 0;
    sint32 maximum = 2;
    uint32 idx;
    uint32 input;
    uint32 result;
    SHELL_MENU_ACTION action;
    uint32 pad_bits0, pad_bits1;
    sint32 network_mode;
    MATRIX matrix;
    PSX_RECT rect = {90, 296, 320, 124}, cursor = {26, 0, 64, 64};
    FUNCTION_MARKER(0x0000266C, "SHELL.DLL");
    height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
    center = 442 - (height >> 1);
    transition_stop(0);
    SetDispMask(0);
    (void)video_setup_bitmap_disp(0);
    matrix_set_identity(&matrix);
    matrix.t[0] = shell_scene.main_camera.vx;
    matrix.t[1] = shell_scene.main_camera.vy;
    matrix.t[2] = shell_scene.main_camera.vz;
    (void)lighting_clear_color();
    lighting_set(1, shell_scene.key_light.v, 0xFFFFFF);
    (void)camera_set(&matrix, 512);
    (void)model_draw_prepare();
    bitmap_draw(shell_session.background, shell_session.background_bytes, &shell_scr_rect, &shell_scr_rect, 0);
    height = shell_session.fonts[SHELL_FONT_MENU].glyph_height;
    line0 = vram_save_region(0, center, 640, height);
    line1 = vram_save_rect(&rect);
    /* the shell session starts this track once before its menu loop */
    /* (void)audio_play_music(0); */
    font = shell_font_create(SHELL_FONT_TITLE, 1);
    object = object_create_hierarchy(shell_session.cursor_model, 0, &object_base_type, 0);
    memset(object->pos.v, 0, sizeof(object->pos.v));
    (void)object_update_matrix(object);
    (void)object_update_extent(object);
    for (;;)
    {
        video_setup_bitmap_draw();
        (void)VSync(0);
        if (last != minimum)
        {
            (void)vram_blit(line0, 0, center);
            last = minimum;
            if (minimum != 0)
                shell_draw_footer((sint8)match_state.mode < 0 ? 3 : 4, shell_footer_main);
            else
                shell_draw_footer((sint8)match_state.mode < 0 ? 2 : 3, shell_footer_main_root);
            (void)vram_blit(line1, 90, 296);
        }
        rect.y = 296;
        rect.h = font->line_height + 2;
        for (idx = minimum; (sint32)idx <= maximum; ++idx)
        {
            if (idx == cur)
            {
                font->tint.r = 128;
                font->tint.g = 128;
                font->tint.b = 128;
            }
            else
            {
                font->tint.r = 124;
                font->tint.g = 96;
                font->tint.b = 0;
            }
            font_draw_aligned(font, shell_menu_text.main[idx].label, &rect, 0x4440, cur, minimum);
            rect.y += rect.h;
        }
        SetDispMask(1);
        cursor.y = 280 + (font->line_height + 2) * (cur - minimum);
        spr = scr_capture_create(&cursor, 32, 32, 0xFFFFFFFF);
        for (;;)
        {
            (void)video_swap_buffer();
            object->rotation.y = (uint16)object->rotation.y + 64;
            (void)object_update_matrix(object);
            scr_capture_draw(spr, 0);
            (void)render_object(object);
            DrawOTag(video_state.ordering + 4095u);
            (void)VSync(0);
            (void)DrawSync(0);
            (void)scr_capture_restore(spr);
            (void)random_next();
            input_poll();
            pad_bits0 = input_buttons.pad[0];
            pad_bits1 = input_buttons.pad[1];
            input = pad_bits0 | pad_bits1;
            if ((input & 0x00200000) != 0)
            {
                network_mode = (sint8)match_state.mode;
                if (network_mode >= 0)
                {
                    (void)scr_capture_destroy(spr, network_mode);
                    cur = 0xFFFFFFFF;
                    result = audio_start_effect(1, shell_session.sound_bank, 8);
                    goto cleanup;
                }
            }
            if ((input & 0x58500000) != 0)
                break;
        }
        scr_capture_draw(spr, 0);
        result = scr_capture_restore(spr);
        result = DrawSync(0);
        (void)scr_capture_destroy(spr, result);
        (void)audio_start_effect(1, shell_session.sound_bank, (input & 0x08400000) != 0 ? 8 : 0);
        if ((input & 0x10000000) != 0 && (sint32)minimum < (sint32)cur)
            --cur;
        if ((input & 0x40000000) != 0 && (sint32)cur < maximum)
            ++cur;
        if (minimum != 0 && (input & 0x00100000) != 0)
        {
            cur = 0;
            minimum = 0;
            maximum = 2;
        }
        if ((input & 0x08400000) == 0 || cur >= 7)
            continue;
        action = shell_menu_text.main[cur].action;
        if (action == SHELL_MENU_SINGLE_PAGE)
        {
            minimum = 3;
            cur = 3;
            maximum = 4;
            continue;
        }
        if (action == SHELL_MENU_MULTI_PAGE)
        {
            minimum = 5;
            cur = 5;
            maximum = 6;
            continue;
        }
        if (action == SHELL_MENU_OPTIONS)
            cur = SHELL_MENU_OPTIONS;
        else if (action == SHELL_MENU_QUEST)
            cur = SHELL_MENU_QUEST;
        else if (action == SHELL_MENU_ARCADE)
            cur = SHELL_MENU_ARCADE;
        else if (action == SHELL_MENU_VERSUS)
            cur = SHELL_MENU_VERSUS;
        else if (action == SHELL_MENU_COOPERATIVE)
            cur = SHELL_MENU_COOPERATIVE;
        else
        {
            GAME_DEBUG_FPRINTF(stderr, "Unsupported Shell menu action %u\n", (unsigned)action);
            abort();
        }
        break;
    }
cleanup:
    (void)object_destroy_tree(object);
    (void)resource_clear_materials(shell_session.cursor_model);
    result = font_destroy(font);
    (void)vram_release(line1, result);
    return cur;
}
