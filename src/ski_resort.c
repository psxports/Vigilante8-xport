#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "ski_resort.h"
#include "psx_gpu.h"
#include "game_diagnostics.h"

static void ski_controller_release(OBJECT *object)
{
    SKI_CONTROLLER *state = (SKI_CONTROLLER *)object;
    gpu_packet_free(state->cables[0]);
    gpu_packet_free(state->cables[1]);
    state->cables[0] = state->cables[1] = NULL;
    state->cable_count = 0;
    object_list_clear(&state->supports);
}

static const OBJECT_TYPE ski_controller_type = {sizeof(SKI_CONTROLLER), ski_controller_release};

static OBJECT *ski_controller_create(RESOURCE *resource, uint32 idx)
{
    SKI_CONTROLLER *state = (SKI_CONTROLLER *)object_allocate(&ski_controller_type);
    object_list_init(&state->supports);
    return &state->object;
}

static void ski_clip_near(XY *dst, const sint32 *a, const sint32 *b)
{
    uint32 axis;
    sint32 quotient = 0;
    FUNCTION_MARKER(0x0000038C, "SKIRESRT.DLL");
    for (axis = 0; axis < 2; ++axis)
    {
        uint32 center = xport_gte_read_screen_offset(axis) >> 16;
        sint32 product = (((uint32)b[axis] - a[axis]) * (128u - a[2]));
        sint32 denominator = ((uint32)b[2] - a[2]);
        quotient = math_divide(product, denominator);
        uint16 coord = center + (((uint32)a[axis] + quotient) << 1);
        if (axis == 0)
            dst->x = coord;
        else
            dst->y = coord;
    }
}

static void ski_clip_line(LINE_F2 *packet)
{
    uint32 axis, coord_bits0, coord_bits1;
    XY *end;
    sint32 coord0, coord1, a, b, delta, x0, x1, y0, y1;
    FUNCTION_MARKER(0x00000424, "SKIRESRT.DLL");
    for (axis = 0; axis < 2; ++axis)
    {
        sint32 limit = axis == 0 ? 1024 : 512;
        coord_bits0 = (uint16)(axis == 0 ? packet->p[0].x : packet->p[0].y);
        coord0 = (axis == 0 ? packet->p[0].x : packet->p[0].y);
        coord1 = (axis == 0 ? packet->p[1].x : packet->p[1].y);
        for (;;)
        {
            coord_bits1 = (uint16)(axis == 0 ? packet->p[1].x : packet->p[1].y);
            delta = coord0 - coord1;
            if (delta < 0)
                delta = -delta;
            if (delta < limit)
                break;
            a = (sint16)coord_bits0;
            b = (sint16)coord_bits1;
            end = (a < 0 ? -a : a) > (b < 0 ? -b : b) ? &packet->p[0] : &packet->p[1];
            if (axis == 0)
            {
                y0 = packet->p[0].y;
                y1 = packet->p[1].y;
                end->x = (a + b) / 2;
            }
            else
            {
                x0 = packet->p[0].x;
                x1 = packet->p[1].x;
                y0 = packet->p[0].y;
                y1 = packet->p[1].y;
                end->x = (x0 + x1) / 2;
            }
            end->y = (y0 + y1) / 2;
            coord_bits0 = (uint16)(axis == 0 ? packet->p[0].x : packet->p[0].y);
            coord0 = (axis == 0 ? packet->p[0].x : packet->p[0].y);
            coord1 = (axis == 0 ? packet->p[1].x : packet->p[1].y);
        }
    }
}

static void ski_pos_gondola(OBJECT *object, uint32 pos)
{
    SKI_CONTROLLER *level;
    OBJECT *pylon0, *pylon1;
    OBJECT_NODE *node, *next;
    const OBJECT_TEMPLATE *definition, *other;
    uint32 key, fraction, base, delta, i;
    VECTOR3 start;
    VECTOR3 end;
    VECTOR3 midpoint;
    sint32 angle;
    sint32 extent;
    FUNCTION_MARKER(0x000005E0, "SKIRESRT.DLL");
    object->anim_tick = pos;
    if ((pos & 0x7FFF) < 0x7000)
    {
        uint32 parameter = (sint16)pos;
        if ((sint16)pos < 0)
            parameter = -parameter - 0x1000;
        level = (SKI_CONTROLLER *)level_objects.controller;
        node = level->supports.head.next;
        next = node->next;
        while (next != 0 && next->deadline < parameter)
        {
            node = next;
            next = node->next;
        }
        base = node->deadline;
        pylon0 = node->object;
        delta = next->deadline;
        angle = pylon0->rotation.y;
        pylon1 = next->object;
        fraction = delta - base;
        fraction = fraction != 0 ? ((parameter - base) << 8) / fraction : 0xFFFFFFFF;
        if (angle < 0)
            angle = -angle;
        key = angle > 1024 ? 0x8001 : 0x8000;
        if ((sint16)pos >= 0)
            key ^= 1;
        definition = object_find_template(pylon0, key);
        matrix_transform_long(&pylon0->transform.sdk, definition->pos.v, start.v);
        angle = pylon1->rotation.y;
        if (angle < 0)
            angle = -angle;
        key = angle > 1024 ? 0x8001 : 0x8000;
        if ((sint16)pos >= 0)
            key ^= 1;
        definition = object_find_template(pylon1, key);
        matrix_transform_long(&pylon1->transform.sdk, definition->pos.v, end.v);
        for (i = 0; i < 3; ++i)
        {
            sint32 product = ((uint32)end.v[i] - start.v[i]) * fraction;
            object->pos.v[i] = (uint32)start.v[i] + product / 256;
        }
    }
    else
    {
        uint32 anchor_x0;
        uint32 anchor_x1;
        sint32 product;
        level = (SKI_CONTROLLER *)level_objects.controller;
        node = ((pos & 0xFFFF) > 0xEFFF ? level->supports.head.next : level->supports.tail.prev);
        pylon0 = node->object;
        definition = object_find_template(pylon0, 0x8000);
        other = object_find_template(pylon0, 0x8001);
        anchor_x1 = other->pos.v[0];
        anchor_x0 = definition->pos.v[0];
        extent = (anchor_x1 - anchor_x0);
        midpoint.v[0] = (sint32)(anchor_x0 + anchor_x1) / 2;
        for (i = 1; i < 3; ++i)
        {
            uint32 a = definition->pos.v[i];
            uint32 b = other->pos.v[i];
            midpoint.v[i] = (sint32)(a + b) / 2;
        }
        matrix_transform_long(&pylon0->transform.sdk, midpoint.v, midpoint.v);
        angle = -(sint16)pos;
        angle /= 2;
        if ((pos & 0xFFFF) <= 0xEFFF)
            angle += 2048;
        object->rotation.y = angle;
        key = angle & 0xFFF;
        product = (uint32)(sint16)rcos(key) * extent;
        object->pos.x = (uint32)midpoint.v[0] + product / 8192;
        key = (uint16)object->rotation.y & 0xFFF;
        object->pos.y = midpoint.v[1];
        product = (uint32)(sint16)rsin(key) * extent;
        object->pos.z = (uint32)midpoint.v[2] - product / 8192;
    }
    (void)object_update_matrix(object);
}

static void ski_draw_cables(SKI_CONTROLLER *state)
{
    OBJECT_NODE *node = state->supports.head.next;
    uint32 frame = video_state.ot_buffer_idx;
    OBJECT_NODE *next = node->next;
    LINE_F2 *packet = state->cables[frame];
    VECTOR3 prev[2];
    VECTOR3 cur[2];
    uint32 have_prev = 0;
    while (next != 0)
    {
        OBJECT *point = node->object;
        const OBJECT_TEMPLATE *anchors[2];
        uint32 side, axis;
        sint32 angle = point->rotation.y;
        MATRIX composed;
        if (angle < 0)
            angle = -angle;
        anchors[0] = object_find_template(point, angle <= 1024 ? 0xFFFF8000 : 0xFFFF8001);
        angle = point->rotation.y;
        if (angle < 0)
            angle = -angle;
        anchors[1] = object_find_template(point, angle <= 1024 ? 0xFFFF8001 : 0xFFFF8000);
        CompMatrixLV(&camera_view.view, &point->transform.sdk, &composed);
        SetRotMatrix(&composed);
        for (axis = 0; axis < 3; ++axis)
            xport_gte_write_control(5 + axis, composed.t[axis] >> 8);
        for (side = 0; side < 2; ++side)
        {
            uint32 x = anchors[side]->pos.v[0] >> 8;
            uint32 y = anchors[side]->pos.v[1] >> 8;
            uint32 z = anchors[side]->pos.v[2] >> 8;
            xport_gte_write_data(0, (x & 65535) + (y << 16));
            xport_gte_write_data(1, z);
            if (side != 0)
                for (axis = 0; axis < 3; ++axis)
                    cur[0].v[axis] = xport_gte_read_data(9 + axis);
            xport_gte_execute(0x00180001);
        }
        for (axis = 0; axis < 3; ++axis)
            cur[1].v[axis] = xport_gte_read_data(9 + axis);
        if (node != state->supports.head.next)
        {
            if (have_prev == 0)
            {
                GAME_DEBUG_FPRINTF(stderr, "Unsupported Ski974 initial previous frame\n");
                abort();
            }
            for (side = 0; side < 2; ++side)
            {
                sint32 za = prev[side].v[2], zb = cur[side].v[2];
                if (za > 128 || zb > 128)
                {
                    uint32 tag;
                    uint32 *ot;
                    packet->p[1].xy = xport_gte_read_data(13 + side);
                    if (za < 128 || zb < 128)
                        ski_clip_near(&packet->p[za < 128 ? 0 : 1], prev[side].v, cur[side].v);
                    ski_clip_line(packet);
                    ot = video_ordering_slot(video_state.ordering, (za > zb ? za : zb) >> 3);
                    tag = *ot;
                    *ot = gpu_packet_link((uintptr)packet);
                    packet->tag = tag | 0x03000000;
                }
                ++packet;
            }
        }
        packet[0].p[0].xy = xport_gte_read_data(13);
        packet[1].p[0].xy = xport_gte_read_data(14);
        memcpy(prev, cur, sizeof(prev));
        have_prev = 1;
        node = next;
        next = next->next;
    }
}

static uint32 ski_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SKI_CONTROLLER *state = (SKI_CONTROLLER *)object;
    uint32 target, result;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[18] = {0, 1, 2, 255, 4, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 16, 17};
    FUNCTION_MARKER(0x00000974, "SKIRESRT.DLL");
    if (mode >= 18)
        return 0;
    target = dispatch[mode];
    if (target == 16)
    {
        ski_draw_cables(state);
        return 0;
    }
    if (target == 255)
        return 0;
    if (target == 17)
    {
        (void)pickup_handle_destroyed_object(object);
        return 0;
    }
    if (target == 4)
    {
        ski_controller_release(object);
        return 0;
    }
    if (target == 0)
    {
        uint32 countdown = state->countdown, phase, i, changed = val;
        OBJECT *sled;
        const SOUND_BANK *table;
        uint32 volume1;
        if (countdown != 0)
        {
            countdown = (countdown - 1) & 0xFFFF;
            state->countdown = countdown;
            if (countdown != 0)
                return 0;
            result = audio_find_voice();
            sled = state->gondola[0];
            object->voice = result;
            table = sled->resource->sound_bank;
            (void)audio_start_voice((sint8)result, table, 0, 0, result << 24);
            return 0;
        }
        phase = state->phase + 32;
        state->phase = phase;
        if ((phase & 0x7FFF) == 0)
        {
            for (i = 0; i < 2; ++i)
            {
                sled = state->gondola[i];
                sled->template_idx = sled->template_idx | 0x2C;
                (void)model_destroy(sled->model);
                sled = state->gondola[i];
                sled->template_idx = 0x2C;
                MODEL *model = model_create_from_table(sled->resource, 0x2C);
                state->gondola[i]->model = model;
            }
            result = object->voice;
            state->countdown = 1200;
            audio_stop_voice(result, 1200);
            object->voice = 0;
            changed = 1;
        }
        if (changed != 0)
        {
            ski_pos_gondola(state->gondola[0], (sint16)state->phase);
            ski_pos_gondola(state->gondola[1], (sint16)(state->phase + 0x8000));
            result = audio_pos_volume(state->gondola[0]->pos.v);
            volume1 = audio_pos_volume(state->gondola[1]->pos.v);
            result += volume1;
            audio_set_voice_volume(object->voice, result, volume1);
        }
        return 0;
    }
    if (target == 1)
    {
        OBJECT_NODE *head = state->supports.head.next, *tail = state->supports.tail.prev;
        OBJECT *first, *last, *sled, *src;
        OBJECT_NODE *next;
        LINE_F2 *packet;
        uint32 origin, end, count = 0, i, flags;
        XASSERT(head != &state->supports.tail && head->next != &state->supports.tail && state->gondola[0] != NULL && state->gondola[1] != NULL);
        if (head == &state->supports.tail || head->next == &state->supports.tail || state->gondola[0] == NULL || state->gondola[1] == NULL)
            game_fatal("Ski controller requires two supports and two gondolas");
        first = head->object;
        last = tail->object;
        origin = first->pos.z;
        end = last->pos.z;
        next = head->next;
        sint32 span = (sint32)(end - origin) / 256;
        while (next != 0)
        {
            OBJECT *point = head->object;
            uint32 delta = point->pos.z - origin;
            head->deadline = math_divide((delta * 112), span);
            head = next;
            next = head->next;
            ++count;
        }
        count <<= 1;
        state->cable_count = count;
        state->cables[0] = gpu_packet_alloc(count * sizeof(LINE_F2));
        state->cables[1] = gpu_packet_alloc(count * sizeof(LINE_F2));
        if (state->cables[0] == NULL || state->cables[1] == NULL)
            game_fatal("Cannot allocate ski cable packets");
        memset(state->cables[0], 0, count * sizeof(LINE_F2));
        memset(state->cables[1], 0, count * sizeof(LINE_F2));
        for (i = 0; (sint32)i < (sint32)count; ++i)
        {
            packet = &state->cables[0][i];
            packet->tag = 0x03000000;
            packet->rgbc.rgbc = 0x40000000;
            packet = &state->cables[1][i];
            packet->tag = 0x03000000;
            packet->rgbc.rgbc = 0x40000000;
        }
        sled = state->gondola[0];
        flags = object->flags;
        state->countdown = 1200;
        object->flags = flags | 0x80;
        ski_pos_gondola(sled, 0);
        ski_pos_gondola(state->gondola[1], 0xFFFF8000);
        src = object_list_get_id_first(&object_srcs, 256);
        src = pickup_spawn_from_src(0x7F000000, src);
        game_flow.pickups.weapons = src != NULL;
        (void)vehicle_schedule_ai();
        (void)object_schedule(object, 240);
        return 0;
    }
    if (target == 2)
    {
        (void)vehicle_schedule_ai();
        (void)object_schedule(object, 240);
        return 0;
    }
    GAME_DEBUG_FPRINTF(stderr, "Unsupported Ski controller mode %u\n", mode);
    abort();
}

static void ski_insert_support(OBJECT *object)
{
    OBJECT_NODE *node, *pos, *next, *prev;
    OBJECT *entry;
    SKI_CONTROLLER *level;
    sint32 z;
    FUNCTION_MARKER(0x00001390u, "SKIRESRT.DLL");
    node = object_node_take(object);
    level = (SKI_CONTROLLER *)level_objects.controller;
    pos = level->supports.head.next;
    next = pos->next;
    if (next != 0u)
    {
        z = object->pos.z;
        do
        {
            entry = pos->object;
            if (entry->pos.z >= z)
                break;
            pos = next;
            next = pos->next;
        } while (next != 0u);
    }
    prev = pos->prev;
    prev->next = node;
    pos->prev = node;
    node->next = pos;
    node->prev = prev;
}

static uint32 ski_support_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001424, "SKIRESRT.DLL");
    if (mode == 1)
    {
        ski_insert_support(object);
        object->handler = &object_default_handler;
    }
    return 0;
}

const OBJECT_FACTORY skiresrt_ski_resrt_factory = {&ski_controller_type, ski_controller_create};
const OBJECT_HANDLER skiresrt_ski_resrt_handler = {ski_controller_callback};
const OBJECT_FACTORY skiresrt_liftpole_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_liftpole_1_handler = {ski_support_callback};

typedef struct SKI_GONDOLA
{
    OBJECT object;
    OBJECT_REF passenger;
} SKI_GONDOLA;

static const OBJECT_TYPE ski_gondola_type = {sizeof(SKI_GONDOLA), NULL};

static uint32 ski_rider_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    FUNCTION_MARKER(0x00001050, "SKIRESRT.DLL");
    if (mode == 0)
    {
        if ((object->flags & 1) != 0)
        {
            sint32 vx = vehicle->rigid.velocity.v[0];
            uint32 x = object->transform.t[0];
            sint32 vy = vehicle->rigid.velocity.v[1];
            uint32 y;
            sint32 vz;
            uint32 z;
            object->transform.t[0] = x + vx / 128;
            y = object->transform.t[1];
            vz = vehicle->rigid.velocity.v[2];
            object->transform.t[1] = y + vy / 128;
            z = object->transform.t[2];
            object->transform.t[2] = z + vz / 128;
        }
        else
        {
            SKI_GONDOLA *gondola = (SKI_GONDOLA *)object->target.link.object;
            XASSERT(gondola != NULL);
            if (gondola == NULL)
                game_fatal("Expired gondola rider link");
            OBJECT *parent = &gondola->object;
            uint16 phase = parent->anim_tick;
            uint32 x;
            uint32 y;
            uint32 z;
            uint32 flags;
            object->transform = parent->transform;
            x = parent->transform.t[0];
            y = parent->transform.t[1];
            z = parent->transform.t[2];
            object->pos.x = x;
            object->pos.y = y;
            object->pos.z = z;
            object->transform.t[1] = object->transform.t[1] + 0x15000u;
            if (parent->template_idx == 44 && (sint16)phase <= 0x6000)
            {
                uint32 fresh_phase = parent->anim_tick;
                if (fresh_phase <= 0xE000)
                {
                    uint32 identity = object->id;
                    const PAD_INPUT *pad = &pad_input[(uintptr)~identity];
                    if ((pad->buttons & 0x1000000) == 0 || fresh_phase <= 0x1000 || (sint16)phase < -0x6FFF)
                        return 0;
                }
            }
            flags = parent->flags;
            object_ref_clear(&gondola->passenger);
            parent->flags = flags | 0x20;
            object_schedule(parent, 120);
            vehicle_restore_handler(vehicle);
            flags = object->flags;
            vehicle->rigid.velocity.v[0] = 0;
            object->flags = (flags & 0xFEFFFFDD) | 8;
            vehicle->rigid.velocity.v[1] = 1525;
            vehicle->rigid.velocity.v[2] = (sint16)phase < 0 ? -292864 : 292864;
        }
    }
    else if (mode == 2)
    {
        uint32 flags = object->flags;
        SKI_CONTROLLER *controller = (SKI_CONTROLLER *)level_objects.controller;
        object->flags = flags | 2;
        controller->countdown = 60;
    }
    return 0;
}

static const OBJECT_HANDLER ski_rider_handler = {ski_rider_callback};

static uint32 ski_gondola_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SKI_GONDOLA *gondola = (SKI_GONDOLA *)object;
    uint32 target;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[8] = {1, 2, 3, 255, 255, 255, 255, 8};
    FUNCTION_MARKER(0x00001284, "SKIRESRT.DLL");
    if (mode - 1 >= 8)
        return 0;
    target = dispatch[mode - 1];
    if (target == 255)
        return 0;
    if (target == 2)
    {
        object->flags = object->flags & ~32;
        return 0;
    }
    if (target == 1)
    {
        uint32 flags, occupied;
        SKI_CONTROLLER *controller = (SKI_CONTROLLER *)level_objects.controller;
        flags = object->flags;
        occupied = controller->gondola[0] != NULL;
        object->flags = flags | 0x108;
        controller->gondola[occupied] = object;
        object->rotation.y = occupied << 11;
        return 0;
    }
    if (target == 8)
    {
        (void)object_apply_damage(object, val);
        return 0;
    }
    if (target == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 3)
        {
            VEHICLE *passenger = (VEHICLE *)gondola->passenger.object;
            if (passenger != NULL)
            {
                event->contact->object = &passenger->rigid.object;
                if (other->handler != NULL)
                    (void)object_event(other->handler, other, 3, event);
                return 1;
            }
        }
        (void)object_apply_contact_damage(object, event->contact);
        return 0;
    }
    GAME_DEBUG_FPRINTF(stderr, "Unsupported Ski gondola mode %u\n", mode);
    abort();
}

static uint32 ski_station_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *contact, *other, *sled;
    VEHICLE *vehicle;
    SKI_GONDOLA *gondola;
    uint32 swap, choice, flags;
    SKI_CONTROLLER *level;
    FOLLOW_CAMERA *camera;
    uint32 x, y, z, prev, vehicle_y, voice;
    TIMED_PATH_POINT *path;
    const RESOURCE *resource;
    const SOUND_BANK *bank;
    sint32 contact_kind, side;
    FUNCTION_MARKER(0x00001464u, "SKIRESRT.DLL");
    if (mode == 1u)
    {
        (void)ski_insert_support(object);
    }
    else if (mode == 3u)
    {
        contact = event->contact->object0;
        contact_kind = contact->id;
        other = event->contact->object;
        if (contact_kind != 0 || other->kind != 2u || other->id >= 0)
            return object_default_callback(object, mode, event);
        vehicle = (VEHICLE *)other;
        level = (SKI_CONTROLLER *)level_objects.controller;
        if (level->countdown == 0u)
            return object_default_callback(object, mode, event);
        side = object->rotation.y;
        swap = level->phase;
        camera = vehicle->camera;
        choice = side == 0;
        if (swap != 0u)
            choice ^= 1u;
        sled = level->gondola[choice];
        gondola = (SKI_GONDOLA *)sled;
        object_ref_set(&gondola->passenger, &gondola->object, &vehicle->rigid.object);
        flags = vehicle->rigid.object.flags;
        vehicle->rigid.object.handler = &ski_rider_handler;
        object_ref_set(&vehicle->rigid.object.target.link, &vehicle->rigid.object, sled);
        vehicle->rigid.object.flags = (flags | 0x01000020u) & 0xFFFFFFF7u;
        x = sled->transform.t[0];
        prev = vehicle->rigid.object.transform.t[0];
        vehicle_y = vehicle->rigid.object.transform.t[1];
        vehicle->rigid.velocity.v[0] = (x - prev) << 2;
        y = sled->transform.t[1];
        vehicle->rigid.velocity.v[1] = (y - (vehicle_y - 0x10000u)) << 2;
        z = sled->transform.t[2];
        prev = vehicle->rigid.object.transform.t[2];
        z = (z - prev) << 2;
        vehicle->rigid.velocity.v[2] = z;
        voice = (vehicle->rigid.object.voice);
        (void)audio_set_voice_volume(voice, 0u, z);
        (void)object_schedule(&vehicle->rigid.object, 32u);
        if (camera != 0u)
        {
            path = malloc(2u * sizeof(*path));
            if (path == NULL)
                game_fatal("Cannot allocate camera path");
            x = camera->object.pos.x;
            y = camera->object.pos.y;
            z = camera->object.pos.z;
            path[0].pos.x = x;
            path[0].pos.y = y;
            path[0].pos.z = z;
            path[0].time = 120u;
            x = sled->pos.x;
            path[1].pos.x = x;
            y = sled->pos.y;
            path[1].pos.y = y - 204800u;
            side = object->rotation.y;
            z = sled->pos.z;
            path[1].pos.z = z + (side != 0 ? -409600u : 409600u);
            path[1].time = 0u;
            (void)follow_camera_start_path(camera, path);
        }
        voice = audio_find_voice();
        resource = object->resource;
        bank = resource->sound_bank;
        (void)audio_start_voice_at_point(voice, bank, 5u, vehicle->rigid.object.transform.t);
    }
    return object_default_callback(object, mode, event);
}

const OBJECT_FACTORY skiresrt_gondola_1_factory = {&ski_gondola_type, NULL};
const OBJECT_HANDLER skiresrt_gondola_1_handler = {ski_gondola_callback};
const OBJECT_FACTORY skiresrt_liftstation_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_liftstation_1_handler = {ski_station_callback};

typedef struct SKI_BALL
{
    OBJECT object;
    VECTOR3 velocity;
    SVECTOR spin;
    uint16 spin_scale;
} SKI_BALL;

static const VECTOR3 ski_damage_point = {.v = {0, 0, 0}};
static const OBJECT_TYPE ski_ball_type = {sizeof(SKI_BALL), NULL};

static uint32 ski_ball_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SKI_BALL *ball = (SKI_BALL *)object;
    FUNCTION_MARKER(0x00001A94, "SKIRESRT.DLL");
    if (mode == 0)
    {
        VECTOR3 point;
        SVECTOR n;
        uint32 y;
        uint32 radius;
        sint32 ground;
        point.v[0] = object->transform.t[0];
        y = object->transform.t[1];
        radius = object->extent;
        point.v[1] = y + radius;
        point.v[2] = object->transform.t[2];
        ground = object_ground_height(object, point.v, &n.vx, NULL);
        if (ground < (sint32)(point.v[1] + 2048u))
        {
            sint32 nx = n.vx;
            uint32 vx = ball->velocity.v[0];
            uint32 ny = n.vy;
            uint32 vy = ball->velocity.v[1];
            sint32 nz = n.vz;
            uint32 vz = ball->velocity.v[2];
            sint32 impact = (sint32)(vx * nx + vy * ny + vz * nz) / 2048;
            uint32 scale;
            sint32 spin_x;
            sint32 spin_z;
            sint32 pos_z;
            if (impact < 0)
            {
                sint32 correction = (sint32)(impact * (uint32)nx) / 4096;
                ball->velocity.v[0] = vx - correction;
                correction = (sint32)(impact * (uint32)n.vy) / 4096;
                vy = ball->velocity.v[1];
                ball->velocity.v[1] = vy - correction;
                correction = (sint32)(impact * (uint32)n.vz) / 4096;
                vz = ball->velocity.v[2];
                vy = ball->velocity.v[1];
                ball->velocity.v[2] = vz - correction;
                radius = object->extent;
                ball->velocity.v[1] = (sint32)vy / 4;
                object->transform.t[1] = ground - radius;
                if (impact < 457)
                {
                    uint32 voice;
                    const RESOURCE *resource;
                    effect_spawn_at(point.v, 17);
                    voice = audio_find_voice();
                    resource = object->resource;
                    audio_play_at_point(voice, resource->sound_bank, 4, object->transform.t);
                }
            }
            else
            {
                ball->velocity.v[0] = vx + nx * 90 / 4096;
                nz = n.vz;
                vz = ball->velocity.v[2];
                ball->velocity.v[2] = vz + nz * 90 / 4096;
            }
            vz = ball->velocity.v[2];
            scale = ball->spin_scale;
            spin_x = (sint32)((-vz) * scale) / 4096;
            vx = ball->velocity.v[0];
            spin_z = (sint32)(vx * scale) / 4096;
            ball->spin.vx = spin_x;
            pos_z = object->transform.t[2];
            ball->spin.vz = spin_z;
            if (pos_z <= 0x3B5FFFF)
            {
                SKI_CONTROLLER *controller;
                uint32 count;
                effect_spawn_at(object->transform.t, 17);
                object_remove_registered(object);
                controller = (SKI_CONTROLLER *)level_objects.controller;
                count = controller->ball_count;
                controller->ball_count = count - 1;
                return 0xFFFFFFFF;
            }
        }
        else
        {
            ball->velocity.v[1] = ball->velocity.v[1] + 90u;
        }
        matrix_apply_small_rotation(&object->transform.sdk, &object->transform.sdk, &ball->spin);
        {
            uint32 x = object->transform.t[0];
            uint32 vx = ball->velocity.v[0];
            uint32 py = object->transform.t[1];
            uint32 vy = ball->velocity.v[1];
            uint32 z = object->transform.t[2];
            uint32 vz = ball->velocity.v[2];
            uint32 phase = object->phase;
            uint32 clock = game_clock.sim_tick;
            object->transform.t[0] = x + vx;
            object->transform.t[1] = py + vy;
            object->transform.t[2] = z + vz;
            if (((clock - phase) & 15) == 0)
                MatrixNormal(&object->transform.sdk, &object->transform.sdk);
        }
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
        {
            VEHICLE *vehicle = (VEHICLE *)other;
            uint32 divisor = vehicle->rigid.mass;
            uint32 ratio = divisor != 0 ? 204800 / divisor : 0xFFFFFFFF;
            VECTOR3 force;
            uint32 i;
            uint32 flags;
            for (i = 0; i < 3; ++i)
            {
                sint32 product = ball->velocity.v[i] * ratio;
                force.v[i] = product < -1048576 ? -1048576 : product > 1048576 ? 1048576 : product;
            }
            object_apply_force(&vehicle->rigid, force.v, object->transform.t);
            flags = object->flags;
            if ((flags & 0x10000) == 0)
            {
                object->flags = flags | 0x10000;
                vehicle_apply_damage_if_vulnerable(vehicle, -250, ski_damage_point.v, 1);
            }
        }
    }
    return 0;
}

static const OBJECT_HANDLER ski_ball_handler = {ski_ball_callback};

static uint32 ski_ball_src_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    RESOURCE *asset;
    OBJECT *child;
    SKI_BALL *ball;
    uint32 kind, flags, attribute, x, y, z, product;
    uint32 val = event != NULL ? event->val.scalar : 0;
    SKI_CONTROLLER *controller;
    sint32 denominator, speed;
    FUNCTION_MARKER(0x00001EFC, "SKIRESRT.DLL");
    if (mode == 1)
    {
        object->flags = object->flags | 0x22;
        return 0;
    }
    if (mode != 9 || val != (uint32)object->id)
        return 0;
    controller = (SKI_CONTROLLER *)level_objects.controller;
    if ((sint32)controller->ball_count >= 24)
        return 0;
    asset = object->resource;
    kind = object->template_idx;
    child = object_create_hierarchy(asset, kind, &ski_ball_type, 0);
    ball = (SKI_BALL *)child;
    object_update_extent(child);
    product = child->extent * 2364;
    child->extent = (sint32)product / 4096;
    child->id = 1000;
    child->phase = random_next();
    flags = child->flags | 0x180;
    attribute = object->attributes;
    child->health = attribute;
    child->flags = flags;
    x = object->pos.x;
    y = object->pos.y;
    z = object->pos.z;
    child->pos.x = x;
    child->pos.y = y;
    child->pos.z = z;
    product = child->extent;
    child->handler = &ski_ball_handler;
    ball->velocity.v[1] = 0xFFFFF415;
    product *= 12867;
    denominator = (sint32)product / 4096;
    speed = denominator == 0 ? -1 : 0x1000000 / denominator;
    ball->spin_scale = speed;
    object_update_matrix(child);
    object_register(child);
    controller = (SKI_CONTROLLER *)level_objects.controller;
    controller->ball_count += 1u;
    return 0;
}

static uint32 ski_machine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child;
    uint32 target, result, x, y, z, velocity, velocity_y, velocity_z;
    uint32 val = event != NULL ? event->val.scalar : 0;
    static const uint8 dispatch[9] = {0, 1, 255, 3, 4, 255, 255, 255, 8};
    FUNCTION_MARKER(0x000016AC, "SKIRESRT.DLL");
    if (mode >= 9)
        return 0;
    target = dispatch[mode];
    if (target == 255)
        return 0;
    if (target == 1)
    {
        result = object->phase & 7;
        uint32 flags = object->flags | 128;
        velocity = object->extent;
        object->state = result;
        object->flags = flags;
        object->extent = (sint32)velocity > 0x40000 ? velocity : 0x40000;
        result = audio_find_voice();
        const RESOURCE *resource = object->resource;
        object->voice = result;
        (void)audio_play_voice((sint8)result, resource->sound_bank, 3, 0);
        return 0;
    }
    if (target == 0)
    {
        result = object->state - 1;
        object->state = result;
        if ((sint8)result == -1)
        {
            MATRIX local;
            SVECTOR angles;
            OBJECT *parent = object->child, *particle;
            const OBJECT_TEMPLATE *desc;
            EFFECT_PARTICLE *moving;
            sint32 speed;
            uint32 j;
            sint32 product;
            speed = (random_next() >> 7) + 4096;
            desc = object_find_template(parent, 0x8000);
            (void)object_template_matrix(&local, desc);
            CompMatrixLV(&parent->transform.sdk, &local, &local);
            particle = object_create_hierarchy(resource_library[14u], 32, &effect_particle_type, 8);
            moving = (EFFECT_PARTICLE *)particle;
            particle->flags |= 0x410;
            for (j = 0; j < 3; ++j)
            {
                product = local.m[j][2] * speed;
                moving->velocity.v[j] = product / 4096;
            }
            angles.vx = 0;
            angles.vy = 0;
            angles.vz = random_next();
            RotMatrixYXZ(&angles, &particle->transform.sdk);
            x = local.t[0];
            y = local.t[1];
            z = local.t[2];
            particle->transform.t[0] = x;
            particle->transform.t[1] = y;
            particle->transform.t[2] = z;
            particle->handler = &object_animation_destroy_handler;
            (void)object_append_child(object, particle);
            object->state = 8;
        }
        child = object->child->next;
        while (child != 0)
        {
            EFFECT_PARTICLE *moving = (EFFECT_PARTICLE *)child;
            x = child->transform.t[0];
            velocity = moving->velocity.v[0];
            y = child->transform.t[1];
            velocity_y = moving->velocity.v[1];
            z = child->transform.t[2];
            velocity_z = moving->velocity.v[2];
            child->transform.t[0] = x + velocity;
            child->transform.t[1] = y + velocity_y;
            child->transform.t[2] = z + velocity_z;
            velocity_z = moving->velocity.v[2];
            moving->velocity.v[0] = velocity - ((sint32)velocity / 64);
            y = moving->velocity.v[1];
            moving->velocity.v[2] = velocity_z - ((sint32)velocity_z / 64);
            moving->velocity.v[1] = y + 56;
            child = child->next;
        }
        if (val == 0)
            return 0;
        result = audio_loop_volume(object->transform.t);
        audio_set_voice_volume(object->voice, result, result);
        return 0;
    }
    if (target == 3 || target == 8)
    {
        if (target == 3)
        {
            result = object_apply_contact_damage(object, event->contact);
        }
        else
            result = object_apply_damage(object, val);
        if (result == 0)
            return 0;
        result = object_disable_updates(object);
        uint32 voice = object->voice;
        (void)audio_stop_voice(voice, result);
        object->voice = 0;
        return 0;
    }
    if (target == 4)
    {
        uint32 voice = object->voice;
        (void)audio_stop_voice(voice, 0);
        return 0;
    }
    GAME_DEBUG_FPRINTF(stderr, "Unsupported Ski machine mode %u\n", mode);
    abort();
}

static uint32 ski_stairs_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result, x, z;
    PSX_RECT rect;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000019D8u, "SKIRESRT.DLL");
    if (mode == 3u)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8u)
        result = object_apply_damage(object, val);
    else
        return 0u;
    if (result == 0u)
        return 0u;
    x = object->pos.x;
    if ((sint32)x < 0)
        x += 0xFFFFu;
    rect.x = (sint16)((sint32)x >> 16);
    z = object->pos.z;
    if ((sint32)z < 0)
        z += 0xFFFFu;
    rect.y = (sint16)((sint32)z >> 16);
    rect.w = 1;
    rect.h = 1;
    (void)navigation_fill_area(&rect, 0u);
    return 0xFFFFFFFFu;
}

static uint32 ski_pine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result, right, pos, target;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00002094u, "SKIRESRT.DLL");
    if (mode == 3u)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8u)
        result = object_apply_damage(object, val);
    else
        return 0u;
    if (result == 0u)
        return 0u;
    result = object_count_damage_stages(object);
    if (result != 0u)
        return result;
    SKI_CONTROLLER *controller = (SKI_CONTROLLER *)level_objects.controller;
    result = controller->pine_count + 1u;
    controller->pine_count = result;
    if ((result & 1u) == 0u)
        return 0u;
    result = game_flow.level_bounds.x_min;
    right = game_flow.level_bounds.x_max;
    pos = object->pos.x;
    result = ((result + right) >> 1u) < pos;
    target = result != 0u ? 0x201u : 0x200u;
    return object_send_event_everywhere(9u, &(OBJECT_EVENT){OBJECT_EVENT_SCALAR, {.scalar = target}}, result);
}

const OBJECT_FACTORY skiresrt_ball_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_ball_1_handler = {ski_ball_src_callback};
const OBJECT_FACTORY skiresrt_snow_mach_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_snow_mach_1_handler = {ski_machine_callback};
const OBJECT_FACTORY skiresrt_stairs_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_stairs_1_handler = {ski_stairs_callback};
const OBJECT_FACTORY skiresrt_pine3_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_pine3_1_handler = {ski_pine_callback};
