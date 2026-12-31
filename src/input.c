#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "input.h"
#include "xport_trace.h"
#include "game.h"
#include "online_game.h"
#include "psx_gpu.h"
#include "psx.h"
#include "asset_stream.h"
#include "online_ui.h"
#include "online.h"

PAD_BINDINGS input_bindings = {
    {
     {
            {0x00000000, 0x00000000},
            {0x00000000, 0x00000000},
            {0xA8563412, 0xB9C81007},
            {0x00123800, 0x00001000},
            {0xA8563412, 0x00001007},
            {0xA8563412, 0x00001007},
        }, {
            {0x00000000, 0x00000000},
            {0x00000000, 0x00000000},
            {0xA8563412, 0xB9C81007},
            {0x00123800, 0x00001000},
            {0xA8563412, 0x00001007},
            {0xA8563412, 0x00001007},
        }, },
    {
     {0x0000, 0x0000, 0x0000, 0x0321, 0x2143, 0x2143},
     {0x0000, 0x0000, 0x0000, 0x0321, 0x2100, 0x2100},
     },
};

INPUT_BUTTONS input_buttons;

PAD_INPUT pad_input[2];

#if USE_NET
static struct
{
    PAD_INPUT controls[NET_SESSION_CAPACITY];
    uint32 local;
    sint32 active;
} player_input;

sint32 input_players_begin(uint32 local)
{
    uint32 player;
    if (local >= NET_SESSION_CAPACITY)
        return 0;
    memset(&player_input, 0, sizeof(player_input));
    player_input.local = local;
    player_input.active = 1;
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        player_input.controls[player].type = 2;
        player_input.controls[player].axes.packed = 0x80808080;
        player_input.controls[player].prev_axes.packed = 0x80808080;
    }
    return 1;
}

sint32 input_players_set_local(uint32 local)
{
    if (!player_input.active || local >= NET_SESSION_CAPACITY)
        return 0;
    player_input.local = local;
    return 1;
}

void input_players_end(void)
{
    memset(&player_input, 0, sizeof(player_input));
}

sint32 input_players_active(void)
{
    return player_input.active;
}

PLAYER_COMMAND input_player_sample(void)
{
    const PAD_INPUT *pad = &pad_input[0];
    PLAYER_COMMAND command = {0, 0, 0x80808080, 2};
    if (pad->type >= 2 && pad->type <= 5)
    {
        command.buttons = (uint16)pad->buttons;
        command.raw_buttons = (uint16)pad->raw_buttons;
        command.axes = pad->axes.packed;
        command.type = pad->type;
    }
    return command;
}

sint32 input_players_step(const PLAYER_COMMAND *commands)
{
    uint32 player;
    if (!player_input.active || commands == NULL)
        return 0;
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        if (commands[player].type < 2 || commands[player].type > 5)
            return 0;
    }
    for (player = 0; player < NET_SESSION_CAPACITY; ++player)
    {
        const PLAYER_COMMAND *command = &commands[player];
        PAD_INPUT *controls = &player_input.controls[player];
        uint32 buttons = command->buttons, raw = command->raw_buttons;
        uint32 direction = (raw & ~controls->raw_buttons & 0xF000) << 16;
        controls->type = command->type;
        controls->buttons = buttons | (buttons & ~controls->buttons) << 16;
        controls->raw_buttons = raw | (raw & ~controls->raw_buttons) << 16;
        if (direction)
        {
            xport_gte_write_data(30, direction >> 1);
            controls->dir_history = controls->dir_history << 4 | xport_gte_read_data(31);
            controls->repeat_ticks = 20;
        }
        else if (controls->repeat_ticks)
        {
            if (--controls->repeat_ticks == 0)
                controls->dir_history = 0;
        }
        if (command->type >= 3)
        {
            controls->prev_axes = controls->axes;
            controls->axes.packed = command->axes;
        }
    }
    return 1;
}
#endif

PAD_INPUT *input_player(uint32 player)
{
#if USE_NET
    if (player_input.active && player < NET_SESSION_CAPACITY)
        return &player_input.controls[player];
#endif
    XASSERT(player < 2);
    return player < 2 ? &pad_input[player] : NULL;
}

uint32 input_local_port(uint32 player)
{
#if USE_NET
    if (player_input.active)
        return !online_game_replaying() && player == player_input.local ? 0 : 2;
#endif
    return player;
}

PAD_RUMBLE pad_rumble[2];

void input_rumble_start(uint32 port, uint32 frames, uint32 strength, uint32 delay, uint32 decay)
{
    FUNCTION_MARKER(0x80012028, "SLUS_005.10");
#if USE_NET
    port = input_local_port(port);
    if (port >= 2)
        return;
#endif
    pad_rumble[port].frames = (uint8)frames;
    pad_rumble[port].strength = (uint8)strength;
    pad_rumble[port].delay = (uint8)delay;
    pad_rumble[port].decay = (uint8)decay;
}

void input_rumble_set_frames(uint32 port, uint8 frames)
{
    FUNCTION_MARKER(0x80012050, "SLUS_005.10");
#if USE_NET
    port = input_local_port(port);
    if (port >= 2)
        return;
#endif
    pad_rumble[port].frames = frames;
}

void input_rumble_set_decay(uint32 port, uint32 strength, uint32 delay, uint32 decay)
{
    FUNCTION_MARKER(0x80012068, "SLUS_005.10");
#if USE_NET
    port = input_local_port(port);
    if (port >= 2)
        return;
#endif
    pad_rumble[port].strength = (uint8)strength;
    pad_rumble[port].delay = (uint8)delay;
    pad_rumble[port].decay = (uint8)decay;
}

PAD_INPUT_QUEUE input_queue;
uint8 input_axis_curve[2][4][256];

static uint32 input_remap_buttons(uint32 buttons, uint32 map_low, uint32 map_high);

void input_sample_pad(void)
{
    uint32 idx;
    PAD_RUMBLE *actor;
    uint32 port, state;
    static uint8 motor_alignment[6] = {0, 1, 255, 255, 255, 255};
    FUNCTION_MARKER(0x80011CCC, "SLUS_005.10");
    idx = input_queue.producer + 1 & 7;
    input_queue.producer = (uint8)idx;
    memcpy(input_queue.frames[idx], input_queue.live, sizeof(input_queue.live));
    idx = 0;
    actor = pad_rumble;
    do
    {
        port = idx << 4;
        state = PadGetStatePSX(port);
        if (state == 2)
            actor->init_state = (uint8)1;
        else if ((sint32)state < 3)
        {
            if (state == 1)
            {
                actor->init_state = (uint8)0;
                PadSetAct(port, actor->output, 2);
            }
        }
        else if (state == 6)
        {
            if (actor->init_state == 0)
            {
                if (PadSetActAlign(port, motor_alignment) != 0)
                    actor->init_state = (uint8)2;
            }
        }
        if (actor->enabled != 0)
        {
            actor->output[1] = actor->strength;
            actor->output[0] = (uint8)(actor->frames != 0);
            if (actor->frames != 0)
            {
                actor->frames = ((uint8)(actor->frames - 1));
            }
            if (actor->delay != 0)
                actor->delay = (uint8)(actor->delay - 1);
            else
            {
                actor->strength = (uint8)(actor->strength < actor->decay ? 0 : actor->strength - actor->decay);
            }
        }
        else
        {
            actor->output[1] = (uint8)0;
            actor->output[0] = (uint8)0;
        }
        ++idx;
        ++actor;
    } while (idx < 2);
    return;
}

uint32 input_pad_type(uint32 lane)
{
    const PAD_REPORT *report = &input_queue.live[lane];
    FUNCTION_MARKER(0x80011F8C, "SLUS_005.10");
    if (report->status != 0)
        return 0;
    if (report->id == 0x53)
        return 4;
    if (report->id < 0x54)
    {
        if (report->id == 0x23)
            return 3;
        if (report->id == 0x41)
            return 2;
        return 1;
    }
    if (report->id == 0x73)
        return 5;
    return 1;
}

uint32 input_init(void)
{
    uint32 page, val, lane;
    const PAD_REPORT neutral = {
        0xFF, 0, {0xFF, 0xFF},
          {128, 128, 128, 128},
          {0}
    };
    FUNCTION_MARKER(0x80011F0C, "SLUS_005.10");
    input_queue.producer = input_queue.consumer = 0;
    for (page = 0; page < 8; ++page)
    {
        for (lane = 0; lane < 2; ++lane)
        {
            input_queue.frames[page][lane] = neutral;
        }
    }
    memset(&input_buttons, 0, sizeof(input_buttons));
    PadInitDirect((uint8 *)&input_queue.live[0], (uint8 *)&input_queue.live[1]);
    for (lane = 0; lane < 2; ++lane)
    {
        pad_rumble[lane].init_state = 0;
        PadSetAct(lane << 4, pad_rumble[lane].output, sizeof(pad_rumble[lane].output));
    }
    xport_input_init();
    PadStartCom();
    psx_bios_vsync_callback(input_sample_pad);
    for (page = 0; page < 4; ++page)
    {
        for (val = 0; val < 256; ++val)
        {
            input_axis_curve[1][page][val] = (uint8)val;
            input_axis_curve[0][page][val] = (uint8)val;
        }
    }
    return 0;
}

uint32 input_poll(void)
{
    uint32 low, high, bits, extra, mode;
    uint32 count, old, rising, lane, val;
    uint32 buttons, part, selectors, nibble, axis_val;
    const PAD_REPORT *raw;
    PAD_INPUT *cache;
    const PAD_BUTTON_MAPPING *mapping;
    sint32 type;
    FUNCTION_MARKER(0x800120D4, "SLUS_005.10");
#if USE_NET
    online_ui_poll();
#endif
    /* service asynchronous input even when the caller does not wait for VSync */
    psx_native_poll_events();
    if (input_queue.producer != (uint32)input_queue.consumer)
        input_queue.consumer = (uint8)(input_queue.consumer + 1 & 7);
    raw = input_queue.frames[input_queue.consumer];
    low = 0xFFFF;
    if ((uint32)raw->status != 0xFF)
    {
        low = (uint32)raw->buttons[0] << 8 | raw->buttons[1];
    }
    high = 0xFFFF0000;
    if ((uint32)raw[1].status != 0xFF)
    {
        high = ((uint32)raw[1].buttons[0] << 8 | raw[1].buttons[1]) << 16;
    }
    bits = ~(high | low);
    if ((uint32)raw->id == 0x23)
    {
        extra = ((uint32)raw->axes[1] == 0xFF) << 6;
        if ((uint32)raw->axes[3] == 0xFF)
            extra |= 4;
        if ((uint32)raw->axes[2] == 0xFF)
            bits |= 0x80 | extra;
        else
            bits |= extra;
    }
    if ((uint32)raw[1].id == 0x23)
    {
        extra = ((uint32)raw[1].axes[1] == 0xFF) << 22;
        if ((uint32)raw[1].axes[3] == 0xFF)
            extra |= 0x40000;
        if ((uint32)raw[1].axes[2] == 0xFF)
            bits |= 0x800000 | extra;
        else
            bits |= extra;
    }
    mode = input_replay.mode;
    if (mode == 1 || mode == 2)
    {
        XASSERT(input_replay.file != NULL && input_replay.cursor < input_replay.frame_count);
    }
    if (mode == 1)
    {
        count = input_replay.remaining - 1;
        input_replay.remaining = (uint16)count;
        if ((count & 0xFFFF) == 0xFFFF)
        {
            XASSERT(input_replay.cursor + 1u < input_replay.frame_count);
            count = input_replay.file->frames[input_replay.cursor + 1].ticks;
            ++input_replay.cursor;
            input_replay.remaining = (uint16)count;
        }
        val = input_replay.file->frames[input_replay.cursor].buttons;
        if (bits != 0)
            bits = val | 0x800;
        else
            bits = val;
    }
    else if (mode == 2)
    {
        low = bits & 0xFFFF;
        val = 0;
        if (input_replay.cursor != 0)
        {
            val = input_replay.file->frames[input_replay.cursor].buttons;
            val = val == low;
        }
        if (val != 0)
        {
            count = input_replay.file->frames[input_replay.cursor].ticks;
            input_replay.file->frames[input_replay.cursor].ticks = (uint16)(count + 1);
        }
        else
        {
            XASSERT(input_replay.cursor + 1u < input_replay.frame_count);
            ++input_replay.cursor;
            input_replay.file->frames[input_replay.cursor].buttons = (uint16)bits;
            input_replay.file->frames[input_replay.cursor].ticks = 0;
        }
    }
    old = input_buttons.held;
    input_buttons.held = bits;
    rising = bits & ~old;
    input_buttons.pad[0] = bits & 0xFFFF | rising << 16;
    input_buttons.pad[1] = bits >> 16 | rising & 0xFFFF0000;
    lane = 0;
    do
    {
        mode = input_replay.mode;
        cache = &pad_input[lane];
        if (mode == 0)
            type = input_pad_type(lane);
        else
            type = 2;
        cache->type = (sint16)type;
        type = cache->type;
        buttons = input_buttons.pad[lane];
        mapping = &input_bindings.buttons[lane][type];
        cache->raw_buttons = buttons;
        high = mapping->high;
        (void)mapping->low;
        pad_rumble[lane].enabled = (uint8)(high >> 12 & 1);
        type = cache->type;
        buttons = input_buttons.pad[lane];
        mapping = &input_bindings.buttons[lane][type];
        cache->buttons = input_remap_buttons(buttons & 0xF7FFF7FF, mapping->low, mapping->high);
        part = cache->raw_buttons & 0xF0000000;
        val = part >> 1;
        if (part != 0)
        {
            old = cache->dir_history;
            old <<= 4;
            xport_gte_write_data(30, val);
            cache->dir_history = old | xport_gte_read_data(31);
            cache->repeat_ticks = (uint16)0x14;
        }
        else
        {
            count = cache->repeat_ticks;
            count -= 1;
            if ((sint16)cache->repeat_ticks != 0)
            {
                cache->repeat_ticks = (uint16)count;
                if (count << 16 == 0)
                    cache->dir_history = 0;
            }
        }
        type = cache->type;
        if (type >= 3)
        {
            selectors = input_bindings.axes[lane][type];
            cache->prev_axes.packed = cache->axes.packed;
            cache->axes.packed = 0x80808080;
            nibble = selectors & 0xF;
            if (nibble != 0 && nibble <= 4)
            {
                axis_val = input_axis_curve[lane][0][raw->axes[0]];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
            nibble = selectors >> 4 & 0xF;
            if (nibble != 0 && nibble <= 4)
            {
                axis_val = input_axis_curve[lane][1][raw->axes[1]];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
            nibble = selectors >> 8 & 0xF;
            if (nibble != 0 && nibble <= 4)
            {
                axis_val = input_axis_curve[lane][2][raw->axes[2]];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
            nibble = selectors >> 12;
            if (nibble != 0 && nibble <= 4)
            {
                axis_val = input_axis_curve[lane][3][raw->axes[3]];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
        }
        ++raw;
        lane += 1;
    } while (lane < 2);
    return 0;
}

uint32 input_calibrate_axis(uint8 *curve, sint32 minimum, sint32 center, sint32 maximum)
{
    uint32 sample, numerator, output;
    sint32 upper_span = maximum - (uint32)center, quotient;
    FUNCTION_MARKER(0x00008830, "SHELL.DLL");
    for (sample = 0; sample < 256; ++sample)
    {
        if ((sint32)sample < center)
        {
            quotient = (sint32)((sample - minimum) << 7) / (sint32)(center - (uint32)minimum);
            output = quotient > 0 ? quotient : 0u;
        }
        else
        {
            numerator = sample - center;
            numerator = (numerator << 7) - numerator;
            quotient = (sint32)numerator / upper_span;
            output = quotient < 127 ? quotient - 128u : 0xFFFFFFFF;
        }
        curve[sample] = (uint8)output;
    }
    return (sint32)sample < center;
}

static uint32 input_remap_buttons(uint32 buttons, uint32 map_low, uint32 map_high)
{
    uint32 result = 0;
    FUNCTION_MARKER(0x80012088, "SLUS_005.10");
    while ((buttons & 0xFFFF) != 0)
    {
        result |= (buttons & 0x10001) << (map_low & 0xF);
        map_low = map_low >> 4 | map_high << 28;
        map_high >>= 4;
        buttons >>= 1;
    }
    return result;
}

INPUT_REPLAY input_replay;

static uint32 replay_begin(uint32 gate)
{
    MATCH_SETTINGS settings;

    if (gate == 0)
        return 0;
    XASSERT(input_replay.file != NULL && input_replay.frame_count != 0);

    match_capture_settings(&match_saved_settings);
    memcpy(&settings, input_replay.file, sizeof(settings));
    match_restore_settings(&settings);
    random_seed(0xBB40E64D);
    input_replay.mode = 1;
    input_replay.remaining = 0;
    input_replay.cursor = 0;
    return 1;
}

uint32 replay_rec(void)
{
    MATCH_SETTINGS settings;

    FUNCTION_MARKER(0x80012584, "SLUS_005.10");
    match_capture_settings(&match_saved_settings);
    free(input_replay.file);
    input_replay.file = (REPLAY_FILE *)malloc(1024);
    XASSERT(input_replay.file != NULL);
    input_replay.frame_count = 1016 / sizeof(REPLAY_FRAME);
    match_capture_settings(&settings);
    memcpy(input_replay.file, &settings, sizeof(settings));
    input_replay.mode = 2;
    input_replay.cursor = 0;
    random_seed(0xBB40E64D);
    return 2;
}

uint32 replay_start(void)
{
    FUNCTION_MARKER(0x800125FC, "SLUS_005.10");
    return replay_begin(input_replay.file != NULL);
}

uint32 replay_start_if(uint32 gate)
{
    FUNCTION_MARKER(0x80012600, "SLUS_005.10");
    return replay_begin(gate);
}

uint32 replay_stop(void)
{
    FUNCTION_MARKER(0x8001265C, "SLUS_005.10");
    if (input_replay.mode == 2)
    {
        XASSERT(input_replay.file != NULL && input_replay.cursor < input_replay.frame_count);

        input_replay.file->frames[input_replay.cursor].ticks = 0xFFFF;
    }
    input_replay.mode = 0;
    return 0xFFFF;
}

uint32 replay_load(const char *path)
{
    uint32 bytes = 0;

    FUNCTION_MARKER(0x80012684, "SLUS_005.10");
    free(input_replay.file);
    input_replay.file = (REPLAY_FILE *)asset_read_file(path, &bytes);
    input_replay.frame_count = 0;
    if (input_replay.file != NULL && bytes < sizeof(MATCH_SETTINGS))
    {
        free(input_replay.file);
        input_replay.file = NULL;
    }
    if (input_replay.file != NULL)
        input_replay.frame_count = (bytes - 8) / sizeof(REPLAY_FRAME);
    return input_replay.file != NULL;
}

void replay_release(void)
{
    FUNCTION_MARKER(0x800126C8, "SLUS_005.10");
    free(input_replay.file);
    input_replay.file = NULL;
    input_replay.frame_count = 0;
}
