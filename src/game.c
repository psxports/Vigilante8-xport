#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "game.h"
#include "xport_trace.h"
#include "psx.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include "xport.h"
#include "asset_stream.h"
#include "hd.h"
#include "online_game.h"
#include "online_world.h"
#include "online_ui.h"

GAME_CLOCK game_clock = {0, 0, 0, 1, 0};

GAME_FLOW game_flow;

MATCH_STATE match_state = {
    0xFF,
    0,
    {0, 0xFF, 0, 1, 2, 3, 0xFF, 0xFF},
    {1, 1, 1, 1, 1, 1},
    0,
    0,
    11520
};
MATCH_SETTINGS match_saved_settings;

void match_capture_settings(MATCH_SETTINGS *dst)
{
    FUNCTION_MARKER(0x80011BE4, "SLUS_005.10");
    dst->mode = match_state.mode;
    dst->arena = match_state.arena;
    memcpy(dst->cars, match_state.cars, sizeof(dst->cars));
    memcpy(dst->opponent_flags, match_state.opponent_flags, sizeof(dst->opponent_flags));
}

void match_restore_settings(const MATCH_SETTINGS *src)
{
    FUNCTION_MARKER(0x80011C58, "SLUS_005.10");
    match_state.mode = src->mode;
    match_state.arena = src->arena;
    memcpy(match_state.cars, src->cars, sizeof(src->cars));
    memcpy(match_state.opponent_flags, src->opponent_flags, sizeof(src->opponent_flags));
}

GAME_OPTIONS game_options = {1, 0, 0, {0}};

uint32 game_difficulty(void)
{
#if USE_NET
    if (online_game_active())
        return 1;
#endif
    return game_options.difficulty;
}

void options_apply_video(void)
{
    DISPENV env;
    sint32 y;
    FUNCTION_MARKER(0x0000A070, "SHELL.DLL");
    SetDefDispEnv(&env, 0, 0, 640, 480);
    y = game_options.scr_y;
    env.screen.x = game_options.scr_x;
    env.screen.y = (sint16)y;
    PutDispEnv(&env);
}

#if defined(_WIN32) && defined(_DEBUG)
    #include <crtdbg.h>
#endif

/* use the SDK native standard GPU */
const uint32 xport_gpu_graph_type_address = 0;

static const uint8 match_start_prompt[] = {0x50, 0x72, 0x65, 0x73, 0x73, 0x20, 0x01, 0x20, 0x20, 0x80, 0x82, 0x01, 0x80, 0x80, 0x80, 0x20, 0x74, 0x6F, 0x20, 0x73, 0x74, 0x61, 0x72, 0x74, 0x2E, 0x2E, 0x2E, 0x00};
static const uint8 demo_loading_text[] = {0x4C, 0x6F, 0x61, 0x64, 0x69, 0x6E, 0x67, 0x20, 0x44, 0x65, 0x6D, 0x6F, 0x20, 0x4C, 0x65, 0x76, 0x65, 0x6C, 0x00};
static const uint8 empty_loading_text[] = {0x00};
static const uint8 demo_caption[] = {0x44, 0x45, 0x4D, 0x4F, 0x20, 0x4D, 0x4F, 0x44, 0x45, 0x00};
static const PSX_RECT match_start_area = {0, 194, 218, 12};
static const PSX_RECT demo_caption_area = {0, 0, 320, 240};

static sint32 game_init(void);
static uint32 game_require_data(void);
static uint32 game_run(void);

static sint32 game_start(void)
{
    FUNCTION_MARKER(0x800116B4, "SLUS_005.10");
    input_buttons.held = 0;
    input_buttons.pad[0] = 0;
    input_buttons.pad[1] = 0;
    memset(pad_rumble, 0, sizeof(pad_rumble));
    memset(&input_queue, 0, sizeof(input_queue));
    memset(pad_input, 0, sizeof(pad_input));
    memset(&campaign_progress, 0, sizeof(campaign_progress));
    game_clock.anim_tick = 0;
    game_clock.vblank_tick = 0;
    game_clock.use_vblank_ticks = 1;
    memset(video_state.draw_env, 0, sizeof(video_state.draw_env));
    memset(video_state.disp_env, 0, sizeof(video_state.disp_env));
    video_ordering_reset();
    memset(&match_saved_settings, 0, sizeof(match_saved_settings));
    match_state.arena = 0;
    memset(&input_replay, 0, sizeof(input_replay));
    video_discard_deferred();
    asset_stream_reset();
    free(main_font);
    free(level_font);
    main_font = NULL;
    level_font = NULL;
    vram_destroy();
    memset(&camera_view, 0, sizeof(camera_view));
    memset(&background_packets, 0, sizeof(background_packets));
    scene_flash_color = 0;
    memset(&background_tex, 0, sizeof(background_tex));
    memset(&fallback_tex, 0, sizeof(fallback_tex));
    memset(&tex_upload_state, 0, sizeof(tex_upload_state));
    level_tex_upload = NULL;
    hud_reset();
    memset(&shell_session, 0, sizeof(shell_session));
    memset(&audio_playback, 0, sizeof(audio_playback));
    audio_playback.media_format = 4;
    memset(&lighting, 0, sizeof(lighting));
    memset(&level_sun_dir, 0, sizeof(level_sun_dir));
    match_state.cheats = 0;
    match_state.campaign_stage = 0;
    match_result.objective = 0;
    match_result.ticks = 0;
    memset(match_result.score, 0, sizeof(match_result.score));
    match_result.event_count = 0;
    match_result.unlocked_car = 0;
    memset(&level_colors, 0, sizeof(level_colors));
    navigation_reset();
    terrain_reset();
    terrain_reset_surfaces();
    memset(&terrain_tex, 0, sizeof(terrain_tex));
    memset(&terrain_render, 0, sizeof(terrain_render));
    transition_reset();
    game_flow.special_effect_count = 0;
    memset(&game_flow.level_parameters, 0, sizeof(game_flow.level_parameters));
    memset(&game_flow.level_bounds, 0, sizeof(game_flow.level_bounds));
    memset(&game_flow.pickups, 0, sizeof(game_flow.pickups));
    return game_init();
}

sint32 audio_bind_disc_toc(void);

void xport_main(void)
{
#if defined(_WIN32) && defined(_DEBUG)
    if (getenv("V8_NO_CRITICAL_DIALOGS"))
    {
        _CrtSetReportMode(_CRT_ERROR, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ERROR, _CRTDBG_FILE_STDERR);
        _CrtSetReportMode(_CRT_ASSERT, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(_CRT_ASSERT, _CRTDBG_FILE_STDERR);
        _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
    }
#endif
    psx_root_counter_bind_clock(NULL, NULL);
    /* the game owns one presentation per outer loop in both render modes */
    psx_native_set_vblank_present(0);
    if (!audio_bind_disc_toc())
        return;
    spu_mmio_initialize();
    xport_memory_bind_mmio(0x1F801C00, 512, spu_mmio_read, spu_mmio_write, NULL);
    if (!xport_window_init() || !hd_shaders_initialize())
    {
        XASSERT(0);
        return;
    }
    game_bind_events();
    game_start();
}

static sint32 game_init(void)
{
    FUNCTION_MARKER(0x80015098, "SLUS_005.10");
    game_require_data();
    ResetGraph(0);
    SetGraphDebug(0);
    InitGeom();
    random_seed(GetRCnt(0xF2000002));

    game_run();
    return 0;
}

static uint32 game_require_data(void)
{
    static const char *required[] = {"QUEST.BIN"};
    size_t bytes;
    uint32 idx;
    FUNCTION_MARKER(0x80015E8C, "SLUS_005.10");
    for (idx = 0; idx < sizeof(required) / sizeof(required[0]); ++idx)
    {
        if (!xport_cd_file_size_native(required[idx], "DATA", &bytes) || bytes == 0)
        {
            XASSERT(0);
        }
    }
    return 1;
}

void game_step(uint32 elapsed)
{
    game_clock.sim_tick += 1;
    game_clock.anim_tick = (uint16)game_clock.sim_tick;
    object_run_updates(elapsed);
    object_run_scheduled(game_clock.sim_tick);
    col_update();
}

static void game_tick(uint32 elapsed, uint32 *view0, uint32 *view1, uint32 *flags0, uint32 *flags1)
{
    input_poll();
#if USE_NET
    if (online_game_active())
    {
        scene_flash_color = 0;
        elapsed = 1;
        if (!online_game_sync())
            return;
        online_game_members();
        online_game_tick();
        ++game_clock.frame_count;
    }
#endif
    game_step(elapsed);
    if ((pad_input[0].buttons & 0x800000) != 0)
        *view0 = 3 - *view0;
    if (level_objects.player[PLAYER_SLOT_1] != NULL && (pad_input[1].buttons & 0x800000) != 0)
        *view1 = 3 - *view1;
    *flags0 |= input_buttons.pad[0];
    *flags1 |= input_buttons.pad[1];
    if (elapsed != 0)
        object_animate_list((uint16)game_clock.sim_tick);
#if USE_NET
    if (online_game_active())
        online_game_complete();
#endif
}

static sint32 game_capture_frame(uint64 tick, sint32 reset, FOLLOW_CAMERA *camera0, FOLLOW_CAMERA *camera1)
{
    return hd_world_snapshot(tick, reset) && hd_list_capture(&object_active, tick, reset) && hd_list_capture(&object_updating, tick, reset) && hd_list_capture(&object_animated, tick, reset) && hd_list_capture(&object_persistent_effects, tick, reset) && hd_tree_capture(object_tree, tick, reset) && hd_object_capture(&camera0->object, tick, reset) && hd_object_capture(camera1 != NULL ? &camera1->object : NULL, tick, reset);
}

static sint32 game_present_clock(const HD_CLOCK *clock, sint32 loading)
{
    uint64 field;
    float fraction;
    sint32 presented;
    if (loading)
        return hd_loading_present();
    if (!hd_game_active())
        presented = gpu_present();
    else
    {
        fraction = xport_frame_fract(&field);
        presented = hd_game_present(hd_clock_phase(clock, field, fraction));
    }
#if USE_NET && defined(_WIN32)
    /* the window can minimize between the size check and any render pass */
    if (!presented && online_game_active())
    {
        sint32 width, height;
        vid_resize(&width, &height);
        return width <= 0 || height <= 0;
    }
#endif
    return presented;
}

static void game_loading_wait(void)
{
    HD_CLOCK clock;
    uint32 due, step;
    sint32 active = xport_hd != 0, reset, finish = 0;
    if (!hd_loading_ui_begin(4))
        XASSERT(0 && "Mission prompt capture failed");
    video_draw_solid_rect(&match_start_area, 0);
    font_draw(main_font, match_start_prompt, 16, 192);
    if (!hd_loading_ui_end(&main_font->atlas))
        XASSERT(0 && "Mission prompt capture failed");
    hd_clock_reset(&clock, xport_frame(), 1);
    do
    {
        xport_poll();
        if (active != (xport_hd != 0))
        {
            active = xport_hd != 0;
            hd_clock_reset(&clock, xport_frame(), 1);
        }
        due = hd_clock_due(&clock, xport_frame(), &reset);
        for (step = 0; step < due; ++step)
        {
            hd_clock_step(&clock);
            input_poll();
            if ((input_buttons.pad[0] & 0x40) != 0)
            {
                finish = 1;
                break;
            }
        }
        if (!hd_loading_present())
        {
            XASSERT(0 && "Mission briefing presentation failed");
            return;
        }
    } while (!finish);
}

static uint32 game_run(void)
{
    HD_CLOCK render_clock;
    uint64 snapshot_tick = 0;
    sint32 clock_reset, mode_changed, active;
    static TILE split_divider_tiles[2][2];
    static sint32 split_dividers_registered;
    char filename[64];
    const char *sel_level;
    const char *speech_filename;
    PSX_RECT clear_rect;
    DRAWENV *draw_env;
    uint32 restart_flag = 0, quit_countdown;
    uint32 loading = 0;
    FOLLOW_CAMERA *camera0, *camera1, *sel_camera;
    uint32 accumulated_flags;
    TILE *tile;
    uint32 *ordering = &video_state.overlay_ordering;
    const uint8 *string;
    FONT_OVERLAY *overlay;
    uint32 mask, idx;
    VEHICLE *vehicle0, *vehicle1, *sel, *other;
    OBJECT *target;
    uint32 sel_view, view0, view1;
    uint32 ticks, i, flags0, val, value2, a, b;
    sint32 height, offset_x, offset_y;
    FUNCTION_MARKER(0x80013CAC, "SLUS_005.10");
    if (!split_dividers_registered)
    {
        if (!gpu_register_packet_range(split_divider_tiles, sizeof(split_divider_tiles)) || !gpu_register_packet_range(&video_state.overlay_ordering, sizeof(video_state.overlay_ordering)) || !gpu_register_packet_range(video_state.draw_env, sizeof(video_state.draw_env)) || !gpu_register_packet_range(&background_packets, sizeof(background_packets)))
        {
            XASSERT(0);
        }
        split_dividers_registered = 1;
    }
    for (idx = 0; idx < 2; ++idx)
    {
        tile = &split_divider_tiles[idx][0];
        *tile = (TILE){0};
        setTile(tile);
        setXY0(tile, idx == 0u ? 0 : 159, idx == 0u ? 119 : 0);
        setWH(tile, idx == 0u ? 320 : 2, idx == 0u ? 2 : 240);
        split_divider_tiles[idx][1] = *tile;
    }
    SetDefDrawEnv(&video_state.draw_env[0], 0, 0, 320, 240);
    SetDefDrawEnv(&video_state.draw_env[1], 0, 240, 320, 240);
    SetDefDrawEnv(&video_state.draw_env[2], 0, 0, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[3], 0, 240, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[4], 0, 121, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[5], 0, 361, 320, 119);
    SetDefDrawEnv(&video_state.draw_env[6], 0, 0, 159, 240);
    SetDefDrawEnv(&video_state.draw_env[7], 0, 240, 159, 240);
    SetDefDrawEnv(&video_state.draw_env[8], 161, 0, 159, 240);
    SetDefDrawEnv(&video_state.draw_env[9], 161, 240, 159, 240);
    SetDefDispEnv(&video_state.disp_env[0], 0, 240, 320, 240);
    SetDefDispEnv(&video_state.disp_env[1], 0, 0, 320, 240);
    video_discard_deferred();
    audio_init();
    scene_initialize_flash();
restart:
    overlay = NULL;
    quit_countdown = 120;
    campaign_load();
    scene_init(64);
    if (restart_flag == 0)
    {
        sel_level = game_shell_run();
        if (sel_level == NULL)
            sel_level = "";
        strcpy(filename, sel_level);
        if ((uint8)filename[0] == 0u)
            return 0;
    }
    offset_x = game_options.scr_x;
    offset_y = game_options.scr_y;
    restart_flag = 0;
    video_state.disp_env[1].screen.x = (sint16)offset_x;
    video_state.disp_env[0].screen.x = (sint16)offset_x;
    video_state.disp_env[1].screen.y = (sint16)offset_y;
    video_state.disp_env[0].screen.y = (sint16)offset_y;
    flare_initialize();
    mask = 0xE000;
    for (idx = 0; idx < 8; ++idx)
    {
        if (idx < 2 || (sint8)match_state.opponent_flags[idx - 2] != 0)
            mask |= 1u << (((sint8)match_state.cars[idx]) & 31u);
    }
#if USE_NET
    if (online_game_active())
        mask = online_game_resources();
#endif
    level_prepare_res(mask);
    audio_playback.main_bank = audio_load_bank("Sounds\\Main.SND");
    uint32 main_font_bytes = 0;
    uint8 *main_font_data = asset_read_file("Misc\\Game.FNT", &main_font_bytes);
    XASSERT(main_font_data != NULL);
    transition_stop(0);
    vram_initialize_playfield(1);
    FONT *main_font_instance = font_create_data(main_font_data, main_font_bytes, 35);
    free(main_font_data);
    tex_forget_src();
    main_font = main_font_instance;
    hud_load_assets();
    if ((sint8)match_state.mode == 5)
        random_seed(0xBB40E64D);
    val = match_state.mode;
    hud_messages[2].lifetime = 0;
    hud_messages[1].lifetime = 0;
    hud_messages[0].lifetime = 0;
    value2 = (val - 3 < 2) ? 2 : 0;
    video_state.split_layout = value2;
    video_state.lod_scale = value2 != 0 ? 0xAB : 0xFF;
    view0 = 1;
    view1 = 1;
    if (val == 0)
    {
        const CAMPAIGN_STAGE *stage;
        stage = campaign_stage(((sint8)match_state.cars[0]), ((sint8)match_state.campaign_stage));
        string = stage->briefing;
        b = (uint16)stage->objective_id_max;
        campaign_target_range.min = stage->objective_id_min;
        campaign_target_range.max = b;
        value2 = stage->loading_variant;
    }
    else
    {
        string = input_replay.mode != 0 ? demo_loading_text : empty_loading_text;
        value2 = 0;
    }
    loading = 1;
#if USE_NET
    if (online_game_active())
        online_world_begin();
#endif
    level_enter(filename, string, value2);
    campaign_release();
    game_clock.sim_tick = 0;
    object_animate_list(0);
    if ((sint8)match_state.mode == 0)
    {
        game_loading_wait();
    }
    vehicle1 = level_objects.player[PLAYER_SLOT_1];
    camera1 = 0;
    camera0 = level_objects.player[PLAYER_SLOT_0]->camera;
#if USE_NET
    if (online_game_active())
    {
        game_clock.frame_count = 0;
        sint32 acknowledged = online_game_loaded();
        if (!acknowledged)
            goto quit;
        // bound the wait even when a peer keeps polling without finishing its load
        uint64 load_start = xport_frame();
        for (;;)
        {
            sint32 prepared = online_game_prepared();
            if (prepared > 0)
                break;
            if (prepared < 0 || xport_frame() - load_start >= FIELD_RATE * 90)
                goto quit;
            input_poll();
            if (input_buttons.pad[0] & 0x00100000)
                goto quit;
            if (!hd_loading_present())
                XASSERT(0);
        }
    }
#endif
    if (vehicle1 != 0)
        camera1 = vehicle1->camera;
    clear_rect.x = 0;
    clear_rect.y = 0;
    clear_rect.w = 320;
    clear_rect.h = 480;
    ClearImage(&clear_rect, 0, 0, 0);
    game_clock.vblank_tick = 1;
    match_result.ticks = 0;
#if USE_NET
    if (!online_game_active())
#endif
        game_clock.frame_count = 0;
    hd_clock_reset(&render_clock, xport_frame(), 1);
    active = xport_hd != 0;
    if (!game_capture_frame(++snapshot_tick, 1, camera0, camera1))
    {
        XASSERT(0);
        goto quit;
    }
next_frame:
    xport_poll();
#if USE_NET
    online_ui_poll();
    if (online_game_active() && !online_world_ok())
        goto quit;
#endif
    if (active != (xport_hd != 0))
    {
        active = xport_hd != 0;
        if (!loading && hd_game_mode(active) < 0)
            goto quit;
        flare_discard();
        scene_flash_color = 0;
        hd_clock_reset(&render_clock, xport_frame(), 1);
        if (!game_capture_frame(++snapshot_tick, 1, camera0, camera1))
        {
            XASSERT(0);
            goto quit;
        }
    }
    ticks = hd_clock_due(&render_clock, xport_frame(), &clock_reset);
    if (clock_reset && !game_capture_frame(++snapshot_tick, 1, camera0, camera1))
    {
        XASSERT(0);
        goto quit;
    }
    if (ticks == 0)
    {
        if (!game_present_clock(&render_clock, loading))
        {
            XASSERT(0);
            goto quit;
        }
        goto next_frame;
    }
    if (loading)
    {
        hd_loading_end();
        loading = 0;
    }
    if (input_replay.mode != 0)
    {
        /* replay advances two recorded ticks for each serviced field */
        ticks = (ticks > 2 ? 2 : ticks) * 2;
    }
    gpu_frame_begin();
#if USE_NET
    if (!online_game_active())
#endif
        game_clock.frame_count += 1;
    flags0 = 0;
    accumulated_flags = 0;
    for (i = 0; i < ticks; ++i)
    {
        game_tick(i == ticks - 1 ? ticks : 0, &view0, &view1, &flags0, &accumulated_flags);
        if (!game_capture_frame(++snapshot_tick, 0, camera0, camera1))
        {
            XASSERT(0);
            gpu_frame_end();
            goto quit;
        }
        if (input_replay.mode == 0 || (i & 1) != 0)
            hd_clock_step(&render_clock);
    }
    vehicle0 = level_objects.player[PLAYER_SLOT_0];
    a = vehicle0 != NULL ? vehicle0->rigid.object.counter : 0;
    video_state.scene_buffer_idx = 1 - video_state.scene_buffer_idx;
    mode_changed = hd_game_begin(video_state.split_layout, &video_state.disp_env[video_state.scene_buffer_idx], active);
    if (mode_changed < 0)
    {
        gpu_frame_end();
        goto quit;
    }
#if USE_NET
    if (online_game_active() && a && (view0 == 0 || view0 > 2))
        view0 = 1;
#endif
    if (a == 0)
        view0 = 0;
    else if (view0 == 2 && (vehicle0->rigid.object.flags & 0x1000000) != 0)
        view0 = 1;
    vehicle1 = level_objects.player[PLAYER_SLOT_1];
    if (vehicle1 != 0)
    {
        if (vehicle1->rigid.object.counter == 0)
            view1 = 0;
        else if (view1 == 2 && (vehicle1->rigid.object.flags & 0x1000000) != 0)
            view1 = 1;
    }
    val = video_state.split_layout;
    if (val != 0)
    {
        if (val == 1)
            camera_set_viewport(320, 120, 160, 60);
        else
            camera_set_viewport(160, 240, 80, 120);
        video_select_buffer(0);
        vehicle1 = level_objects.player[PLAYER_SLOT_1];
        val = vehicle1->rigid.object.flags;
        if ((val & 0x1000000) == 0)
            vehicle1->rigid.object.flags = val & ~2;
        target = &camera0->object;
        if (view0 == 2)
        {
            vehicle0 = level_objects.player[PLAYER_SLOT_0];
            target = vehicle0->nodes[VEHICLE_NODE_WEAPON_MOUNT];
            vehicle0->rigid.object.flags |= 2;
        }
        camera_set_object(target, ((sint16)camera0->mode));
        memcpy(&camera_view.saved_view[0], &camera_view.view, sizeof(camera_view.view));
        hd_game_view(0, target, camera_view.proj, camera_view.height);
        scene_draw();
        ClearOTagR(ordering, 1);
        if (hud_message_draw(&hud_messages[0], main_font, ordering, ticks) != 0 || overlay != 0)
        {
            if (overlay != 0)
                font_overlay_attach(overlay, ordering);
            tile = &split_divider_tiles[video_state.split_layout - 1][video_state.scene_buffer_idx];
            AddPrim(ordering, tile);
            draw_env = &video_state.draw_env[1 - video_state.scene_buffer_idx];
            SetDrawEnv(&draw_env->dr_env, draw_env);
            AddPrim(ordering, &draw_env->dr_env);
        }
        else if (match_result.ticks != 0 && hud_messages[0].lifetime == 0 && hud_messages[1].lifetime == 0 && hud_messages[2].lifetime == 0)
        {
            if (audio_playback.media_format == 4)
            {
                speech_filename = match_result.win != 0 || (sint8)match_state.mode == 3 ? "Sounds\\Victory.xa" : "Sounds\\Defeat.xa";
                audio_play_speech(speech_filename, ((sint8)match_state.cars[((sint8)match_state.mode == 3 ? (level_objects.player[PLAYER_SLOT_0]->rigid.object.counter == 0) : 0)]));
            }
            overlay = results_build_overlay(main_font);
        }
        if (view1 != 0)
            hud_draw(level_objects.player[PLAYER_SLOT_1], video_state.split_layout << 1 | 1, ordering);
        hud_draw_target_markers(level_objects.player[PLAYER_SLOT_1], &camera_view.saved_view[1], ordering);
        hud_message_draw(&hud_messages[2], main_font, ordering, ticks);
        DrawSync(0);
        draw_env = &video_state.draw_env[((video_state.split_layout << 2) - (video_state.scene_buffer_idx - 1))];
        flare_flush(draw_env->clip.x, draw_env->clip.y, ordering);
        hd_game_ui(ordering, video_state.ordering + 4095);
        frame_submit(&video_state.disp_env[video_state.scene_buffer_idx], &video_state.draw_env[4 * video_state.split_layout + video_state.scene_buffer_idx - 2], ordering, video_state.ordering + 4095);
        hd_game_ui_end();
        video_select_buffer(1);
        vehicle0 = level_objects.player[PLAYER_SLOT_0];
        val = vehicle0->rigid.object.flags;
        if ((val & 0x1000000) == 0)
            vehicle0->rigid.object.flags = val & ~2;
        target = &camera1->object;
        if (view1 == 2)
        {
            vehicle1 = level_objects.player[PLAYER_SLOT_1];
            target = vehicle1->nodes[VEHICLE_NODE_WEAPON_MOUNT];
            vehicle1->rigid.object.flags |= 2;
        }
        camera_set_object(target, ((sint16)camera1->mode));
        memcpy(&camera_view.saved_view[1], &camera_view.view, sizeof(camera_view.view));
        hd_game_view(1, target, camera_view.proj, camera_view.height);
        scene_draw();
        ClearOTagR(ordering, 1);
        if (view0 != 0)
            hud_draw(level_objects.player[PLAYER_SLOT_0], 2 * video_state.split_layout, ordering);
        hud_draw_target_markers(level_objects.player[PLAYER_SLOT_0], &camera_view.saved_view[0], ordering);
        hud_message_draw(&hud_messages[1], main_font, ordering, ticks);
        DrawSync(0);
        draw_env = &video_state.draw_env[(4 * video_state.split_layout + video_state.scene_buffer_idx - 2)];
        flare_flush(draw_env->clip.x, draw_env->clip.y, ordering);
        hd_game_ui(ordering, video_state.ordering + 4095);
        DrawOTag(ordering);
        DrawSync(0);
        if ((sint16)(uint16)pad_input[0].type < 2)
            flags0 |= 0x8000000;
        if ((sint16)(uint16)pad_input[1].type < 2)
            accumulated_flags |= 0x8000000;
        PutDrawEnv(&video_state.draw_env[4 * video_state.split_layout + video_state.scene_buffer_idx]);
        hd_game_world(video_state.ordering + 4095);
        DrawOTag(video_state.ordering + 4095);
        hd_game_ui_end();
    }
    else
    {
        val = ((sint8)match_state.mode);
        if (
#if USE_NET
            online_game_active() ||
#endif
            (sint32)val < 3 || (vehicle0 = level_objects.player[PLAYER_SLOT_0], vehicle0->rigid.object.counter != 0))
        {
            other = level_objects.player[PLAYER_SLOT_1];
            sel = level_objects.player[PLAYER_SLOT_0];
            sel_view = view0;
        }
        else
        {
            other = vehicle0;
            sel = level_objects.player[PLAYER_SLOT_1];
            sel_view = view1;
        }
        if (other != 0)
        {
            val = other->rigid.object.flags;
            if ((val & 0x1000000) == 0)
                other->rigid.object.flags = val & ~2;
        }
#if USE_NET
        if (online_game_active() && (sel == NULL || sel->rigid.object.counter == 0))
            sel_view = sel != NULL ? 1 : 0;
#endif
        if (sel == NULL)
        {
            target = &camera0->object;
            height = (sint16)camera0->mode;
        }
        else if (sel_view == 2)
        {
            target = sel->nodes[VEHICLE_NODE_WEAPON_MOUNT];
            sel->rigid.object.flags |= 2;
            height = (sint16)sel->camera->mode;
        }
        else
        {
            val = sel->rigid.object.flags;
            if ((val & 0x1000000) == 0)
                sel->rigid.object.flags = val & ~2;
            sel_camera = sel->camera;
            target = &sel_camera->object;
            height = (sint16)sel_camera->mode;
        }
        camera_set_object(target, height);
        video_select_buffer(video_state.scene_buffer_idx);
        camera_set_viewport(320, 240, 160, 120);
        hd_game_view(0, target, camera_view.proj, camera_view.height);
        scene_draw();
        if (sel_view == 2 && (sel->rigid.object.flags & 0x20000000) == 0)
            hud_draw_indicator(sel);
        ClearOTagR(ordering, 1);
        scene_link_flash(ordering);
        if (sel_view != 0)
            hud_draw(sel, 2 - sel_view, ordering);
#if USE_NET
        if (!online_game_active() || !online_game_overlay())
#endif
        {
            if (sel != NULL)
                hud_draw_target_markers(sel, &camera_view.view, ordering);
        }
#if USE_NET
        if (online_game_active())
            online_game_draw(ordering);
#endif
        if (input_replay.mode != 0)
        {
            if ((game_clock.sim_tick & 0x3F) < 0x28)
            {
                main_font->tint.r = 0x80;
                main_font->tint.g = 0x80;
                main_font->tint.b = 0;
                font_attach_aligned(main_font, demo_caption, &demo_caption_area, 10, ordering, 0, 0);
            }
        }
        else
            hud_message_draw(&hud_messages[0],
                             main_font,
#if USE_NET
                             online_game_active() && online_game_overlay() ? NULL :
#endif
                                                                              ordering,
                             ticks);
        if (overlay != 0)
            font_overlay_attach(overlay, ordering);
        else if (match_result.ticks != 0 && hud_messages[0].lifetime == 0)
        {
            if (audio_playback.media_format == 4)
            {
                speech_filename = match_result.win != 0 ? "Sounds\\Victory.xa" : "Sounds\\Defeat.xa";
                audio_play_speech(speech_filename, ((sint8)match_state.cars[0]));
            }
            if ((sint8)match_state.mode == 0)
            {
                val = campaign_target_threshold_met();
                match_result.objective = val ^ ((sint8)match_state.cars[0] < 6);
            }
            overlay = results_build_overlay(main_font);
        }
        DrawSync(0);
        draw_env = &video_state.draw_env[1 - video_state.ot_buffer_idx];
        flare_flush(0, draw_env->clip.y, ordering);
        if ((sint16)(uint16)pad_input[0].type < 2)
            flags0 |= 0x8000000;
        hd_game_ui(ordering, video_state.ordering + 4095);
        frame_submit(&video_state.disp_env[video_state.scene_buffer_idx], &video_state.draw_env[video_state.ot_buffer_idx], ordering, video_state.ordering + 4095);
        hd_game_ui_end();
    }
    if (!hd_game_finish_og(&video_state.disp_env[1 - video_state.scene_buffer_idx].disp))
    {
        XASSERT(0);
        gpu_frame_end();
        goto quit;
    }
    gpu_frame_end();
    if (!game_present_clock(&render_clock, loading))
    {
        XASSERT(0);
        goto quit;
    }
#if USE_NET
    if (online_game_active() && online_game_return_requested())
        goto cleanup;
#endif
    if (overlay != 0)
    {
        val = match_result.ticks + ticks;
        match_result.ticks = val;
        if ((sint32)val >= 301)
        {
            if ((sint8)match_state.mode == 0)
            {
                if ((flags0 & 0x8400000) != 0 || match_result.win == 0 && (sint32)val >= 1201)
                    goto cleanup;
            }
            else
            {
                value2 = flags0 | accumulated_flags;
                if ((value2 & 0x8600000) != 0 || (sint32)val >= 1201)
                {
                    restart_flag = value2 & 0x200000;
                    goto cleanup;
                }
            }
        }
    }
    val = flags0 | accumulated_flags;
    if ((val & 0x100) != 0)
    {
        if ((val & 0x800) != 0)
        {
            value2 = quit_countdown - ticks;
            quit_countdown = value2;
            if ((sint32)value2 < 0)
                goto quit;
        }
        else
            quit_countdown = 120;
        goto next_frame;
    }
#if USE_NET
    if (online_game_active())
        goto next_frame;
#endif
    if ((val & 0x8000000) == 0)
        goto next_frame;
    if (input_replay.mode != 0 || pause_menu_run(main_font, (flags0 >> 27 ^ 1) & 1) != 0)
        goto quit;
    flare_discard();
    scene_flash_color = 0;
    hd_clock_reset(&render_clock, xport_frame(), 1);
    active = xport_hd != 0;
    if (!game_capture_frame(++snapshot_tick, 1, camera0, camera1))
    {
        XASSERT(0);
        goto quit;
    }
    goto next_frame;
quit:
    game_flow.phase = 3;
cleanup:
#if USE_NET
    if (loading && online_game_active())
    {
        if (!hd_transition_capture())
            XASSERT(0);
        hd_loading_end();
        loading = 0;
    }
    else
#endif
    {
        if (loading)
        {
            hd_loading_end();
            loading = 0;
        }
        if (!hd_game_transition_source())
            XASSERT(0);
    }
    hd_game_end();
    if (overlay != 0)
        font_overlay_destroy(overlay);
    if (input_replay.mode != 0)
    {
        replay_stop();
        input_poll();
        val = 3;
        if (input_buttons.pad[0] == 0 && input_buttons.pad[1] == 0)
            val = 2;
        game_flow.phase = (uint8)val;
        match_restore_settings(&match_saved_settings);
        replay_release();
    }
    flare_discard();
    audio_stop_voices();
    audio_stop_speech();
    audio_bank_destroy(audio_playback.main_bank);
    level_release();
    object_free_active_tree(&camera0->object);
    if (camera1 != NULL)
        object_free_active_tree(&camera1->object);
    level_objects.player[PLAYER_SLOT_1] = NULL;
    level_objects.player[PLAYER_SLOT_0] = NULL;
#if USE_NET
    if (online_game_active())
        online_game_end();
#endif
    hud_release_assets();
    scene_release_storage();
    game_prepare_media();
    font_destroy(main_font);
    video_release_deferred(0);
    video_release_deferred(1);
    transition_start(0);
    goto restart;
}

void game_bind_events(void)
{
    if (!psx_vblank_bind_host_counter(&game_clock.vblank_tick))
        XASSERT(0);
}

uint32 game_prepare_media(void)
{
    static const char *required[] = {"QUEST.BIN"};
    size_t bytes;
    uint32 idx;
    FUNCTION_MARKER(0x8001356C, "SLUS_005.10");

    for (idx = 0; idx < sizeof(required) / sizeof(required[0]); ++idx)
    {
        if (!xport_cd_file_size_native(required[idx], "DATA", &bytes) || bytes == 0)
        {
            XASSERT(0);
        }
    }
    audio_playback.media_format = 4;
    audio_initialize_music_catalogue();
    return audio_playback.media_format;
}
