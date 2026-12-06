#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "game_diagnostics.h"
#include "psx_gpu.h"
#include "game.h"
#include "input_queue.h"
#include "psx.h"
#include "xport_trace.h"

PAD_INPUT_QUEUE input_queue;
uint8 input_axis_curve[2][4][256];

static uint32 input_remap_buttons(uint32 buttons, uint32 map_low, uint32 map_high);

void input_sample_pad(void)
{
    uint32 idx;
    PAD_RUMBLE *actor;
    uint32 port, state;
    static uint8 motor_alignment[6] = {0, 1, 255, 255, 255, 255};
    uint8 active_count, intensity, decay, delay;
    FUNCTION_MARKER(0x80011CCC, "SLUS_005.10");
    idx = (input_queue.producer + 1u) & 7u;
    input_queue.producer = (uint8)idx;
    memcpy(input_queue.frames[idx], input_queue.live, sizeof(input_queue.live));
    idx = 0;
    actor = pad_rumble;
    do
    {
        port = idx << 4;
        state = PadGetStatePSX(port);
        if (state == 2)
            actor->init_state = (uint8)(1);
        else if ((sint32)state < 3)
        {
            if (state == 1)
            {
                actor->init_state = (uint8)(0);
                PadSetAct(port, actor->output, 2);
            }
        }
        else if (state == 6)
        {
            if (actor->init_state == 0)
            {
                if (PadSetActAlign(port, motor_alignment) != 0)
                    actor->init_state = (uint8)(2);
            }
        }
        if (actor->enabled != 0)
        {
            active_count = actor->frames;
            intensity = actor->strength;
            actor->output[1] = (intensity);
            actor->output[0] = (uint8)(active_count != 0);
            if (active_count != 0)
            {
                active_count = actor->frames;
                actor->frames = ((uint8)(active_count - 1));
            }
            delay = actor->delay;
            if (delay != 0)
                actor->delay = (uint8)(delay - 1);
            else
            {
                intensity = actor->strength;
                decay = actor->decay;
                actor->strength = (uint8)(intensity < decay ? 0 : intensity - decay);
            }
        }
        else
        {
            actor->output[1] = (uint8)(0);
            actor->output[0] = (uint8)(0);
        }
        ++idx;
        ++actor;
    } while (idx < 2);
    return;
}

uint32 input_pad_type(uint32 lane)
{
    const PAD_REPORT *report = &input_queue.live[lane];
    uint8 type;
    FUNCTION_MARKER(0x80011F8C, "SLUS_005.10");
    if (report->status != 0)
        return 0;
    type = report->id;
    if (type == 0x53)
        return 4;
    if (type < 0x54)
    {
        if (type == 0x23)
            return 3;
        if (type == 0x41)
            return 2;
        return 1;
    }
    if (type == 0x73)
        return 5;
    return 1;
}

uint32 input_init(void)
{
    uint32 page, val, lane;
    const PAD_REPORT neutral = {0xFFu, 0u, {0xFFu, 0xFFu}, {128u, 128u, 128u, 128u}, {0}};
    FUNCTION_MARKER(0x80011F0Cu, "SLUS_005.10");
    input_queue.producer = input_queue.consumer = 0u;
    for (page = 0u; page < 8u; ++page)
        for (lane = 0u; lane < 2u; ++lane)
            input_queue.frames[page][lane] = neutral;
    memset(&input_buttons, 0, sizeof(input_buttons));
    PadInitDirect((uint8 *)&input_queue.live[0], (uint8 *)&input_queue.live[1]);
    (void)xport_input_init();
    PadStartCom();
    (void)psx_bios_vsync_callback(input_sample_pad);
    for (page = 0u; page < 4u; ++page)
    {
        for (val = 0u; val < 256u; ++val)
        {
            input_axis_curve[1][page][val] = (uint8)val;
            input_axis_curve[0][page][val] = (uint8)val;
        }
    }
    return 0u;
}

uint32 input_poll(void)
{
    uint32 consumer, producer, low, high, sample0, sample1, bits, extra, mode;
    uint32 count, old, rising, lane, val, map_low, map_high;
    uint32 buttons, converted, part, selectors, nibble, axis_val;
    const PAD_REPORT *raw;
    PAD_INPUT *cache;
    const PAD_BUTTON_MAPPING *mapping;
    sint32 type;
    sint16 cooldown;
    FUNCTION_MARKER(0x800120D4, "SLUS_005.10");
    /* service asynchronous input even when the caller does not wait for VSync */
    psx_native_poll_events();
    consumer = input_queue.consumer;
    producer = input_queue.producer;
    if (producer != consumer)
        input_queue.consumer = (uint8)((consumer + 1) & 7);
    consumer = input_queue.consumer;
    raw = input_queue.frames[consumer];
    val = raw->status;
    low = 0xFFFF;
    if (val != 0xFF)
    {
        sample0 = raw->buttons[0];
        sample1 = raw->buttons[1];
        low = (sample0 << 8) | sample1;
    }
    val = raw[1].status;
    high = 0xFFFF0000;
    if (val != 0xFF)
    {
        sample0 = raw[1].buttons[0];
        sample1 = raw[1].buttons[1];
        high = ((sample0 << 8) | sample1) << 16;
    }
    bits = ~(high | low);
    val = raw->id;
    if (val == 0x23)
    {
        sample0 = raw->axes[1];
        sample1 = raw->axes[3];
        extra = (sample0 == 0xFF) << 6;
        if (sample1 == 0xFF)
            extra |= 4;
        val = raw->axes[2];
        if (val == 0xFF)
            bits |= 0x80 | extra;
        else
            bits |= extra;
    }
    val = raw[1].id;
    if (val == 0x23)
    {
        sample0 = raw[1].axes[1];
        sample1 = raw[1].axes[3];
        extra = (sample0 == 0xFF) << 22;
        if (sample1 == 0xFF)
            extra |= 0x40000;
        val = raw[1].axes[2];
        if (val == 0xFF)
            bits |= 0x800000 | extra;
        else
            bits |= extra;
    }
    mode = input_replay.mode;
    if (mode == 1 || mode == 2)
    {
        XASSERT(input_replay.file != NULL && input_replay.cursor < input_replay.frame_count);
        if (input_replay.file == NULL || input_replay.cursor >= input_replay.frame_count)
            abort();
    }
    if (mode == 1)
    {
        count = input_replay.remaining - 1;
        input_replay.remaining = (uint16)count;
        if ((count & 0xFFFF) == 0xFFFF)
        {
            XASSERT(input_replay.cursor + 1u < input_replay.frame_count);
            if (input_replay.cursor + 1u >= input_replay.frame_count)
                abort();
            count = input_replay.file->frames[input_replay.cursor + 1u].ticks;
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
            if (input_replay.cursor + 1u >= input_replay.frame_count)
                abort();
            ++input_replay.cursor;
            input_replay.file->frames[input_replay.cursor].buttons = (uint16)bits;
            input_replay.file->frames[input_replay.cursor].ticks = 0;
        }
    }
    old = input_buttons.held;
    input_buttons.held = bits;
    rising = bits & ~old;
    input_buttons.pad[0] = (bits & 0xFFFF) | (rising << 16);
    input_buttons.pad[1] = (bits >> 16) | (rising & 0xFFFF0000);
    lane = 0;
    do
    {
        mode = input_replay.mode;
        cache = &pad_input[lane];
        if (mode == 0)
            type = input_pad_type(lane);
        else
            type = 2;
        cache->type = (sint16)(type);
        type = cache->type;
        buttons = input_buttons.pad[lane];
        mapping = &input_bindings.buttons[lane][type];
        cache->raw_buttons = (buttons);
        high = mapping->high;
        (void)mapping->low;
        pad_rumble[lane].enabled = (uint8)((high >> 12) & 1);
        type = cache->type;
        buttons = input_buttons.pad[lane];
        mapping = &input_bindings.buttons[lane][type];
        map_low = mapping->low;
        map_high = mapping->high;
        converted = input_remap_buttons(buttons & 0xF7FFF7FF, map_low, map_high);
        buttons = cache->raw_buttons;
        cache->buttons = (converted);
        part = buttons & 0xF0000000;
        val = part >> 1;
        if (part != 0)
        {
            old = cache->dir_history;
            old <<= 4;
            xport_gte_write_data(30, val);
            val = xport_gte_read_data(31);
            cache->dir_history = (old | val);
            cache->repeat_ticks = (uint16)(0x14);
        }
        else
        {
            cooldown = cache->repeat_ticks;
            count = cache->repeat_ticks;
            count -= 1;
            if (cooldown != 0)
            {
                cache->repeat_ticks = (uint16)(count);
                if ((count << 16) == 0)
                    cache->dir_history = (0);
            }
        }
        type = cache->type;
        if (type >= 3)
        {
            selectors = input_bindings.axes[lane][type];
            old = cache->axes.packed;
            cache->axes.packed = (0x80808080);
            nibble = selectors & 0xF;
            cache->prev_axes.packed = (old);
            if (nibble != 0 && nibble <= 4)
            {
                val = raw->axes[0];
                axis_val = input_axis_curve[lane][0][val];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
            nibble = (selectors >> 4) & 0xF;
            if (nibble != 0 && nibble <= 4)
            {
                val = raw->axes[1];
                axis_val = input_axis_curve[lane][1][val];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
            nibble = (selectors >> 8) & 0xF;
            if (nibble != 0 && nibble <= 4)
            {
                val = raw->axes[2];
                axis_val = input_axis_curve[lane][2][val];
                cache->axes.val[nibble - 1] = (uint8)axis_val;
            }
            nibble = selectors >> 12;
            if (nibble != 0 && nibble <= 4)
            {
                val = raw->axes[3];
                axis_val = input_axis_curve[lane][3][val];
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
    sint32 lower_span = (center - (uint32)minimum);
    sint32 upper_span = (maximum - (uint32)center), quotient;
    FUNCTION_MARKER(0x00008830u, "SHELL.DLL");
    for (sample = 0u; sample < 256u; ++sample)
    {
        if ((sint32)sample < center)
        {
            numerator = (sample - minimum) << 7u;
            quotient = math_divide(numerator, lower_span);
            output = quotient > 0 ? quotient : 0u;
        }
        else
        {
            numerator = sample - center;
            numerator = (numerator << 7u) - numerator;
            quotient = math_divide(numerator, upper_span);
            output = quotient < 127 ? quotient - 128u : 0xFFFFFFFFu;
        }
        curve[sample] = (uint8)output;
    }
    return (sint32)sample < center;
}

static uint32 input_remap_buttons(uint32 buttons, uint32 map_low, uint32 map_high)
{
    uint32 result = 0u;
    FUNCTION_MARKER(0x80012088u, "SLUS_005.10");
    while ((buttons & 0xFFFFu) != 0u)
    {
        result |= (buttons & 0x10001u) << (map_low & 0xFu);
        map_low = (map_low >> 4u) | (map_high << 28u);
        map_high >>= 4u;
        buttons >>= 1u;
    }
    return result;
}
