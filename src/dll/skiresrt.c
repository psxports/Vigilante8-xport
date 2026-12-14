#include <stdlib.h>
#include <string.h>
#include "skiresrt.h"
#include "game.h"
#include "psx_gpu.h"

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

static OBJECT *ski_controller_create(RESOURCE *res, uint32 idx)
{
    SKI_CONTROLLER *state = (SKI_CONTROLLER *)object_allocate(&ski_controller_type);
    object_list_init(&state->supports);
    return &state->object;
}

static sint32 ski_clip_plane(double a, double b, double *begin, double *end)
{
    FUNCTION_MARKER(0x0000038C, "SKIRESRT.DLL");
    if (a < 0 && b < 0)
        return 0;
    if (a < 0 || b < 0)
    {
        double t = a / (a - b);
        if (a < 0)
        {
            if (t > *begin)
                *begin = t;
        }
        else if (t < *end)
            *end = t;
    }
    return *begin <= *end;
}

static sint32 ski_clip_line(LINE_F2 *packet, const VECTOR3 *a, const VECTOR3 *b)
{
    sint32 cx = (sint32)xport_gte_read_screen_offset(0) >> 16;
    sint32 cy = (sint32)xport_gte_read_screen_offset(1) >> 16;
    sint32 width = (sint32)camera_view.width, height = (sint32)camera_view.height;
    double projection = (uint16)camera_view.proj, begin = 0, end = 1;
    double left = cx - width / 2, right = left + width - 1;
    double top = cy - height / 2, bottom = top + height - 1;
    double plane[5][2] = {
        {(double)a->z - 128,                       (double)b->z - 128                      },
        {projection * a->x + (cx - left) * a->z,   projection * b->x + (cx - left) * b->z  },
        {(right - cx) * a->z - projection * a->x,  (right - cx) * b->z - projection * b->x },
        {projection * a->y + (cy - top) * a->z,    projection * b->y + (cy - top) * b->z   },
        {(bottom - cy) * a->z - projection * a->y, (bottom - cy) * b->z - projection * b->y},
    };
    uint32 side;
    FUNCTION_MARKER(0x00000424, "SKIRESRT.DLL");
    if (projection == 0 || width <= 0 || height <= 0 || left < -32768 || right > 32767 || top < -32768 || bottom > 32767 || (a->z <= 128 && b->z <= 128))
        return 0;
    for (side = 0; side < 5; ++side)
    {
        if (!ski_clip_plane(plane[side][0], plane[side][1], &begin, &end))
            return 0;
    }
    /* clip in camera space before projecting into bounded packet halfwords */
    for (side = 0; side < 2; ++side)
    {
        double t = side == 0 ? begin : end;
        double z = a->z + ((double)b->z - a->z) * t;
        double x = cx + projection * (a->x + ((double)b->x - a->x) * t) / z;
        double y = cy + projection * (a->y + ((double)b->y - a->y) * t) / z;
        packet->p[side].x = (sint16)(x < left ? left : x > right ? right : x);
        packet->p[side].y = (sint16)(y < top ? top : y > bottom ? bottom : y);
    }
    return 1;
}

static void ski_pos_gondola(OBJECT *object, uint32 pos)
{
    SKI_CONTROLLER *level;
    OBJECT *pylon0, *pylon1;
    OBJECT_NODE *node, *next;
    const OBJECT_TEMPLATE *definition, *other;
    uint32 key, fraction, i;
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
            parameter = 0 - parameter - 0x1000;
        node = ((SKI_CONTROLLER *)level_objects.controller)->supports.head.next;
        next = node->next;
        while (next != 0 && next->deadline < parameter)
        {
            node = next;
            next = node->next;
        }
        pylon0 = node->object;
        angle = pylon0->rot.y;
        pylon1 = next->object;
        fraction = next->deadline - node->deadline;
        fraction = ((parameter - node->deadline) << 8) / fraction;
        if (angle < 0)
            angle = -angle;
        key = angle > 1024 ? 0x8001 : 0x8000;
        if ((sint16)pos >= 0)
            key ^= 1;
        definition = object_find_template(pylon0, key);
        matrix_transform_long(&pylon0->matrix, definition->pos.v, start.v);
        angle = pylon1->rot.y;
        if (angle < 0)
            angle = -angle;
        key = angle > 1024 ? 0x8001 : 0x8000;
        if ((sint16)pos >= 0)
            key ^= 1;
        definition = object_find_template(pylon1, key);
        matrix_transform_long(&pylon1->matrix, definition->pos.v, end.v);
        for (i = 0; i < 3; ++i)
        {
            sint32 product = ((uint32)end.v[i] - start.v[i]) * fraction;
            object->pos.v[i] = (uint32)start.v[i] + product / 256;
        }
    }
    else
    {
        level = (SKI_CONTROLLER *)level_objects.controller;
        node = ((pos & 0xFFFF) > 0xEFFF ? level->supports.head.next : level->supports.tail.prev);
        pylon0 = node->object;
        definition = object_find_template(pylon0, 0x8000);
        other = object_find_template(pylon0, 0x8001);
        extent = other->pos.x - definition->pos.x;
        midpoint.x = (definition->pos.x + other->pos.x) / 2;
        for (i = 1; i < 3; ++i)
        {
            sint32 a = definition->pos.v[i];
            sint32 b = other->pos.v[i];
            midpoint.v[i] = (sint32)(a + (uint32)b) / 2;
        }
        matrix_transform_long(&pylon0->matrix, midpoint.v, midpoint.v);
        angle = -(sint16)pos;
        angle /= 2;
        if ((pos & 0xFFFF) <= 0xEFFF)
            angle += 2048;
        object->rot.y = angle;
        object->pos.x = midpoint.x + (sint32)((uint32)(sint16)rcos(angle & 0xFFF) * extent) / 8192;
        object->pos.y = midpoint.y;
        object->pos.z = midpoint.z - (sint32)((uint32)(sint16)rsin((uint16)object->rot.y & 0xFFF) * extent) / 8192;
    }
    object_update_matrix(object);
}

static void ski_draw_cables(SKI_CONTROLLER *state)
{
    OBJECT_NODE *node = state->supports.head.next;
    OBJECT_NODE *next = node->next;
    LINE_F2 *packet = state->cables[video_state.ot_buffer_idx];
    VECTOR3 prev[2];
    VECTOR3 cur[2];
    uint32 have_prev = 0;
    while (next != 0)
    {
        OBJECT *point = node->object;
        const OBJECT_TEMPLATE *anchors[2];
        uint32 side, axis;
        sint32 angle = point->rot.y;
        MATRIX composed;
        if (angle < 0)
            angle = -angle;
        anchors[0] = object_find_template(point, angle <= 1024 ? 0xFFFF8000 : 0xFFFF8001);
        angle = point->rot.y;
        if (angle < 0)
            angle = -angle;
        anchors[1] = object_find_template(point, angle <= 1024 ? 0xFFFF8001 : 0xFFFF8000);
        CompMatrixLV(&camera_view.view, &point->matrix, &composed);
        SetRotMatrix(&composed);
        for (axis = 0; axis < 3; ++axis)
        {
            xport_gte_write_control(5 + axis, composed.t[axis] >> 8);
        }
        for (side = 0; side < 2; ++side)
        {
            uint32 z = anchors[side]->pos.v[2] >> 8;
            xport_gte_write_data(0, (anchors[side]->pos.v[0] >> 8 & 65535) + ((uint32)(anchors[side]->pos.v[1] >> 8) << 16));
            xport_gte_write_data(1, z);
            if (side != 0)
                for (axis = 0; axis < 3; ++axis)
                {
                    cur[0].v[axis] = (sint32)xport_gte_read_data(25 + axis);
                }
            xport_gte_execute(0x00180001);
        }
        for (axis = 0; axis < 3; ++axis)
        {
            cur[1].v[axis] = (sint32)xport_gte_read_data(25 + axis);
        }
        if (node != state->supports.head.next)
        {
            XASSERT(have_prev != 0);
            for (side = 0; side < 2; ++side)
            {
                sint32 za = prev[side].v[2], zb = cur[side].v[2];
                if (ski_clip_line(packet, &prev[side], &cur[side]))
                {
                    uint32 tag;
                    uint32 *ot;
                    sint32 depth = za > zb ? za : zb;
                    /* retain the original saturated IR3 ordering-table domain */
                    ot = video_ordering_slot(video_state.ordering, (depth > 32767 ? 32767 : depth) >> 3);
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

static sint32 ski_controller_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SKI_CONTROLLER *state = (SKI_CONTROLLER *)object;
    uint32 result;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000974, "SKIRESRT.DLL");
    if (mode == 16)
    {
        ski_draw_cables(state);
        return 0;
    }
    if (mode == 17)
    {
        pickup_handle_destroyed_object(object);
        return 0;
    }
    if (mode == 4)
    {
        ski_controller_release(object);
        return 0;
    }
    if (mode == 0)
    {
        uint32 countdown = state->countdown, phase, i, changed = val;
        OBJECT *sled;
        const SOUND_BANK *table;
        uint32 volume1;
        if (countdown != 0)
        {
            countdown = countdown - 1 & 0xFFFF;
            state->countdown = countdown;
            if (countdown != 0)
                return 0;
            result = audio_find_voice();
            sled = state->gondola[0];
            object->voice = result;
            table = sled->res->sound_bank;
            audio_start_voice((sint8)result, table, 0, 0, result << 24);
            return 0;
        }
        phase = state->phase + 32;
        state->phase = phase;
        if ((phase & 0x7FFF) == 0)
        {
            for (i = 0; i < 2; ++i)
            {
                sled = state->gondola[i];
                sled->tpl |= 0x2C;
                model_destroy(sled->model);
                sled = state->gondola[i];
                sled->tpl = 0x2C;
                MODEL *model = model_create_from_table(sled->res, 0x2C);
                state->gondola[i]->model = model;
            }
            state->countdown = 1200;
            audio_stop_voice(object->voice, 1200);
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
    if (mode == 1)
    {
        OBJECT_NODE *head = state->supports.head.next, *tail = state->supports.tail.prev;
        OBJECT *sled, *src;
        OBJECT_NODE *next;
        LINE_F2 *packet;
        sint32 origin;
        uint32 count = 0;
        uint32 i;
        XASSERT(head != &state->supports.tail && head->next != &state->supports.tail && state->gondola[0] != NULL && state->gondola[1] != NULL);

        origin = head->object->pos.z;
        next = head->next;
        sint32 span = (tail->object->pos.z - origin) / 256;
        while (next != 0)
        {
            head->deadline = (head->object->pos.z - origin) * 112 / span;
            head = next;
            next = head->next;
            ++count;
        }
        count <<= 1;
        state->cable_count = count;
        state->cables[0] = gpu_packet_alloc(count * sizeof(LINE_F2));
        state->cables[1] = gpu_packet_alloc(count * sizeof(LINE_F2));
        XASSERT((state->cables[0] != NULL) && (state->cables[1] != NULL));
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
        state->countdown = 1200;
        object->flags |= 0x80;
        ski_pos_gondola(sled, 0);
        ski_pos_gondola(state->gondola[1], 0xFFFF8000);
        src = object_list_get_id_first(&object_srcs, 256);
        src = pickup_spawn_from_src(0x7F000000, src);
        game_flow.pickups.weapons = src != NULL;
        vehicle_schedule_ai();
        object_schedule(object, 240);
        return 0;
    }
    if (mode == 2)
    {
        vehicle_schedule_ai();
        object_schedule(object, 240);
        return 0;
    }
    return 0;
}

static void ski_insert_support(OBJECT *object)
{
    OBJECT_NODE *node, *pos, *next, *prev;
    FUNCTION_MARKER(0x00001390, "SKIRESRT.DLL");
    node = object_node_take(object);
    pos = ((SKI_CONTROLLER *)level_objects.controller)->supports.head.next;
    next = pos->next;
    if (next != 0)
    {
        do
        {
            if (pos->object->pos.z >= object->pos.z)
                break;
            pos = next;
            next = pos->next;
        } while (next != 0);
    }
    prev = pos->prev;
    prev->next = node;
    pos->prev = node;
    node->next = pos;
    node->prev = prev;
}

static sint32 ski_support_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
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

const OBJECT_LIST *ski_cable_supports(void)
{
    if (level_objects.controller == NULL || level_objects.handler != &skiresrt_ski_resrt_handler)
        return NULL;
    return &((const SKI_CONTROLLER *)level_objects.controller)->supports;
}

const OBJECT_FACTORY skiresrt_liftpole_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_liftpole_1_handler = {ski_support_callback};

typedef struct SKI_GONDOLA
{
    OBJECT object;
    OBJECT_REF passenger;
} SKI_GONDOLA;

static const OBJECT_TYPE ski_gondola_type = {sizeof(SKI_GONDOLA), NULL};

static sint32 ski_rider_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *vehicle = (VEHICLE *)object;
    FUNCTION_MARKER(0x00001050, "SKIRESRT.DLL");
    if (mode == 0)
    {
        if ((object->flags & 1) != 0)
        {
            object->matrix.t[0] += vehicle->rigid.vel.x / 128;
            object->matrix.t[1] += vehicle->rigid.vel.y / 128;
            object->matrix.t[2] += vehicle->rigid.vel.z / 128;
        }
        else
        {
            SKI_GONDOLA *gondola = (SKI_GONDOLA *)object->target.link.object;
            XASSERT(gondola != NULL);

            OBJECT *parent = &gondola->object;
            uint16 phase = parent->anim_tick;
            uint32 flags;
            memmove(&object->matrix, &parent->matrix, sizeof(object->matrix));
            object->pos.x = parent->matrix.t[0];
            object->pos.y = parent->matrix.t[1];
            object->pos.z = parent->matrix.t[2];
            object->matrix.t[1] += 86016;
            if (parent->tpl == 44 && (sint16)phase <= 0x6000)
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
            vehicle->rigid.vel.x = 0;
            object->flags = object->flags & 0xFEFFFFDD | 8;
            vehicle->rigid.vel.y = 1525;
            vehicle->rigid.vel.z = (sint16)phase < 0 ? -292864 : 292864;
        }
    }
    else if (mode == 2)
    {
        SKI_CONTROLLER *controller = (SKI_CONTROLLER *)level_objects.controller;
        object->flags |= 2;
        controller->countdown = 60;
    }
    return 0;
}

static const OBJECT_HANDLER ski_rider_handler = {ski_rider_callback};

static sint32 ski_gondola_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SKI_GONDOLA *gondola = (SKI_GONDOLA *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00001284, "SKIRESRT.DLL");
    if (mode == 2)
    {
        object->flags &= ~32;
        return 0;
    }
    if (mode == 1)
    {
        uint32 occupied;
        SKI_CONTROLLER *controller = (SKI_CONTROLLER *)level_objects.controller;
        occupied = controller->gondola[0] != NULL;
        object->flags |= 0x108;
        controller->gondola[occupied] = object;
        object->rot.y = occupied << 11;
        return 0;
    }
    if (mode == 8)
    {
        object_apply_damage(object, val);
        return 0;
    }
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 3)
        {
            VEHICLE *passenger = (VEHICLE *)gondola->passenger.object;
            if (passenger != NULL)
            {
                event->contact->object = &passenger->rigid.object;
                if (other->handler != NULL)
                    object_event(other->handler, other, 3, event);
                return 1;
            }
        }
        object_apply_contact_damage(object, event->contact);
        return 0;
    }
    return 0;
}

static sint32 ski_station_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *other, *sled;
    VEHICLE *vehicle;
    SKI_GONDOLA *gondola;
    uint32 choice, flags;
    SKI_CONTROLLER *level;
    FOLLOW_CAMERA *camera;
    sint32 x;
    sint32 y;
    uint32 z;
    uint32 voice;
    TIMED_PATH_POINT *path;
    const RESOURCE *res;
    const SOUND_BANK *bank;
    sint32 side;
    FUNCTION_MARKER(0x00001464, "SKIRESRT.DLL");
    if (mode == 1)
    {
        ski_insert_support(object);
    }
    else if (mode == 3)
    {
        other = event->contact->object;
        if (event->contact->object0->id != 0 || other->kind != 2 || other->id >= 0)
            return object_default_callback(object, mode, event);
        vehicle = (VEHICLE *)other;
        level = (SKI_CONTROLLER *)level_objects.controller;
        if (level->countdown == 0)
            return object_default_callback(object, mode, event);
        camera = vehicle->camera;
        choice = object->rot.y == 0;
        if (level->phase != 0)
            choice ^= 1;
        sled = level->gondola[choice];
        gondola = (SKI_GONDOLA *)sled;
        object_ref_set(&gondola->passenger, &gondola->object, &vehicle->rigid.object);
        flags = vehicle->rigid.object.flags;
        vehicle->rigid.object.handler = &ski_rider_handler;
        object_ref_set(&vehicle->rigid.object.target.link, &vehicle->rigid.object, sled);
        vehicle->rigid.object.flags = (flags | 0x01000020) & 0xFFFFFFF7;
        vehicle->rigid.vel.x = (sled->matrix.t[0] - vehicle->rigid.object.matrix.t[0]) * 4;
        vehicle->rigid.vel.y = (sled->matrix.t[1] - (vehicle->rigid.object.matrix.t[1] - 65536)) * 4;
        z = sled->matrix.t[2];
        z = (z - vehicle->rigid.object.matrix.t[2]) << 2;
        vehicle->rigid.vel.z = z;
        audio_set_voice_volume(vehicle->rigid.object.voice, 0, z);
        object_schedule(&vehicle->rigid.object, 32);
        if (camera != 0)
        {
            path = malloc(2 * sizeof(*path));
            XASSERT(path != NULL);
            x = camera->object.pos.x;
            y = camera->object.pos.y;
            z = camera->object.pos.z;
            path[0].pos.x = x;
            path[0].pos.y = y;
            path[0].pos.z = z;
            path[0].time = 120;
            x = sled->pos.x;
            path[1].pos.x = x;
            y = sled->pos.y;
            path[1].pos.y = y - 204800;
            side = object->rot.y;
            z = sled->pos.z;
            path[1].pos.z = z + (side != 0 ? (0 - 409600u) : 409600);
            path[1].time = 0;
            follow_camera_start_path(camera, path);
        }
        voice = audio_find_voice();
        res = object->res;
        bank = res->sound_bank;
        audio_start_voice_at_point(voice, bank, 5, vehicle->rigid.object.matrix.t);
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
    VECTOR3 vel;
    SVECTOR spin;
    uint16 spin_scale;
} SKI_BALL;

static const VECTOR3 ski_damage_point = {
    .v = {0, 0, 0}
};
static const OBJECT_TYPE ski_ball_type = {sizeof(SKI_BALL), NULL};

static sint32 ski_ball_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    SKI_BALL *ball = (SKI_BALL *)object;
    FUNCTION_MARKER(0x00001A94, "SKIRESRT.DLL");
    if (mode == 0)
    {
        VECTOR3 point;
        SVECTOR n;
        sint32 ground;
        point.x = object->matrix.t[0];
        point.y = object->matrix.t[1] + object->extent;
        point.z = object->matrix.t[2];
        ground = object_ground_height(object, point.v, &n.vx, NULL);
        if (ground < point.y + 2048)
        {
            sint32 impact = (ball->vel.x * n.vx + ball->vel.y * n.vy + ball->vel.z * n.vz) / 2048;
            if (impact < 0)
            {
                ball->vel.x -= impact * n.vx / 4096;
                ball->vel.y -= impact * n.vy / 4096;
                ball->vel.z -= impact * n.vz / 4096;
                ball->vel.y /= 4;
                object->matrix.t[1] = ground - object->extent;
                if (impact < 457)
                {
                    uint32 voice;
                    const RESOURCE *res;
                    effect_spawn_at(point.v, 17);
                    voice = audio_find_voice();
                    res = object->res;
                    audio_play_at_point(voice, res->sound_bank, 4, object->matrix.t);
                }
            }
            else
            {
                ball->vel.x += n.vx * 90 / 4096;
                ball->vel.z += n.vz * 90 / 4096;
            }
            ball->spin.vx = -ball->vel.z * ball->spin_scale / 4096;
            ball->spin.vz = ball->vel.x * ball->spin_scale / 4096;
            if (object->matrix.t[2] <= 0x3B5FFFF)
            {
                SKI_CONTROLLER *controller;
                effect_spawn_at(object->matrix.t, 17);
                object_remove_registered(object);
                controller = (SKI_CONTROLLER *)level_objects.controller;
                controller->ball_count -= 1;
                return -1;
            }
        }
        else
        {
            ball->vel.y += 90;
        }
        matrix_apply_small_rot(&object->matrix, &object->matrix, &ball->spin);
        {
            uint32 clock = game_clock.sim_tick;
            object->matrix.t[0] += ball->vel.x;
            object->matrix.t[1] += ball->vel.y;
            object->matrix.t[2] += ball->vel.z;
            if ((clock - object->phase & 15) == 0)
                MatrixNormal(&object->matrix, &object->matrix);
        }
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
        {
            VEHICLE *vehicle = (VEHICLE *)other;
            uint32 ratio = 204800 / (uint32)vehicle->rigid.mass;
            VECTOR3 force;
            uint32 i;
            for (i = 0; i < 3; ++i)
            {
                sint32 product = ball->vel.v[i] * ratio;
                force.v[i] = product < -1048576 ? -1048576 : product > 1048576 ? 1048576 : product;
            }
            object_apply_force(&vehicle->rigid, force.v, object->matrix.t);
            if ((object->flags & 0x10000) == 0)
            {
                object->flags |= 0x10000;
                vehicle_apply_damage_if_vulnerable(vehicle, -250, ski_damage_point.v, 1);
            }
        }
    }
    return 0;
}

static const OBJECT_HANDLER ski_ball_handler = {ski_ball_callback};

static sint32 ski_ball_src_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child;
    SKI_BALL *ball;
    uint32 product;
    uint32 val = event != NULL ? event->val.scalar : 0;
    SKI_CONTROLLER *controller;
    FUNCTION_MARKER(0x00001EFC, "SKIRESRT.DLL");
    if (mode == 1)
    {
        object->flags |= 0x22;
        return 0;
    }
    if (mode != 9 || val != object->id || (sint32)((SKI_CONTROLLER *)level_objects.controller)->ball_count >= 24)
        return 0;
    child = object_create_hierarchy(object->res, object->tpl, &ski_ball_type, 0);
    ball = (SKI_BALL *)child;
    object_update_extent(child);
    child->extent = (sint32)(child->extent * 2364) / 4096;
    child->id = 1000;
    child->phase = random_next();
    child->counter = object->attrib;
    child->flags |= 0x180;
    child->pos = object->pos;
    product = child->extent;
    child->handler = &ski_ball_handler;
    ball->vel.y = 0xFFFFF415;
    product *= 12867;
    ball->spin_scale = 0x1000000 / ((sint32)product / 4096);
    object_update_matrix(child);
    object_register(child);
    controller = (SKI_CONTROLLER *)level_objects.controller;
    controller->ball_count += 1;
    return 0;
}

static sint32 ski_machine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child;
    uint32 result;
    sint32 y;
    sint32 z;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000016AC, "SKIRESRT.DLL");
    if (mode == 1)
    {
        object->state = object->phase & 7;
        object->flags |= 128;
        object->extent = (sint32)object->extent > 0x40000 ? object->extent : 0x40000;
        result = audio_find_voice();
        const RESOURCE *res = object->res;
        object->voice = result;
        audio_play_voice((sint8)result, res->sound_bank, 3, 0);
        return 0;
    }
    if (mode == 0)
    {
        object->state -= 1;
        if (object->state == -1)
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
            object_template_matrix(&local, desc);
            CompMatrixLV(&parent->matrix, &local, &local);
            particle = object_create_hierarchy(res_library[14], 32, &effect_particle_type, 8);
            moving = (EFFECT_PARTICLE *)particle;
            particle->flags |= 0x410;
            for (j = 0; j < 3; ++j)
            {
                product = local.m[j][2] * speed;
                moving->vel.v[j] = product / 4096;
            }
            angles.vx = 0;
            angles.vy = 0;
            angles.vz = random_next();
            RotMatrixYXZ(&angles, &particle->matrix);
            y = local.t[1];
            z = local.t[2];
            particle->matrix.t[0] = local.t[0];
            particle->matrix.t[1] = y;
            particle->matrix.t[2] = z;
            particle->handler = &object_anim_destroy_handler;
            object_append_child(object, particle);
            object->state = 8;
        }
        child = object->child->next;
        while (child != 0)
        {
            EFFECT_PARTICLE *moving = (EFFECT_PARTICLE *)child;
            child->matrix.t[2] += moving->vel.z;
            child->matrix.t[0] += (uint32)moving->vel.x;
            child->matrix.t[1] += moving->vel.y;
            moving->vel.x -= moving->vel.x / 64;
            moving->vel.z -= moving->vel.z / 64;
            moving->vel.y += 56;
            child = child->next;
        }
        if (val == 0)
            return 0;
        result = audio_loop_volume(object->matrix.t);
        audio_set_voice_volume(object->voice, result, result);
        return 0;
    }
    if (mode == 3 || mode == 8)
    {
        if (mode == 3)
        {
            result = object_apply_contact_damage(object, event->contact);
        }
        else
            result = object_apply_damage(object, val);
        if (result == 0)
            return 0;
        result = object_disable_updates(object);
        audio_stop_voice(object->voice, result);
        object->voice = 0;
        return 0;
    }
    if (mode == 4)
    {
        audio_stop_voice(object->voice, 0);
        return 0;
    }
    return 0;
}

static sint32 ski_stairs_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result;
    sint32 x;
    sint32 z;
    PSX_RECT rect;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000019D8, "SKIRESRT.DLL");
    if (mode == 3)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        result = object_apply_damage(object, val);
    else
        return 0;
    if (result == 0)
        return 0;
    x = object->pos.x;
    if (x < 0)
        x += 65535;
    rect.x = (sint16)(x >> 16);
    z = object->pos.z;
    if (z < 0)
        z += 65535;
    rect.y = (sint16)(z >> 16);
    rect.w = 1;
    rect.h = 1;
    navigation_fill_area(&rect, 0);
    return -1;
}

static sint32 ski_pine_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result, target;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00002094, "SKIRESRT.DLL");
    if (mode == 3)
        result = object_apply_contact_damage(object, event->contact);
    else if (mode == 8)
        result = object_apply_damage(object, val);
    else
        return 0;
    if (result == 0)
        return 0;
    result = object_count_damage_stages(object);
    if (result != 0)
        return result;
    SKI_CONTROLLER *controller = (SKI_CONTROLLER *)level_objects.controller;
    result = controller->pine_count + 1;
    controller->pine_count = result;
    if ((result & 1) == 0)
        return 0;
    result = game_flow.level_bounds.x_min;
    result = (result + game_flow.level_bounds.x_max) >> 1 < (uint32)object->pos.x;
    target = result != 0 ? 0x201 : 0x200;
    return object_send_event_everywhere(9, &(OBJECT_EVENT){OBJECT_EVENT_SCALAR, {.scalar = target}}, result);
}

const OBJECT_FACTORY skiresrt_ball_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_ball_1_handler = {ski_ball_src_callback};
const OBJECT_FACTORY skiresrt_snow_mach_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_snow_mach_1_handler = {ski_machine_callback};
const OBJECT_FACTORY skiresrt_stairs_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_stairs_1_handler = {ski_stairs_callback};
const OBJECT_FACTORY skiresrt_pine3_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER skiresrt_pine3_1_handler = {ski_pine_callback};

/* event7 of SKIRESRT 0x16c now belongs to the factory */
static sint32 ski_snow_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

static OBJECT *ski_snow_create(RESOURCE *res, uint32 idx)
{
    OBJECT *object = object_allocate(&object_base_type);
    object->res = res;
    object->tpl = idx;
    return object;
}

const OBJECT_FACTORY ski_snow_factory = {&object_base_type, ski_snow_create};
const OBJECT_HANDLER ski_snow_handler = {ski_snow_callback};

static sint32 ski_snow_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *child;
    uint32 idx;
    uint32 x, y, z, old_x, dx, dy, dz;
    FUNCTION_MARKER(0x0000016C, "SKIRESRT.DLL");
    if (mode == 1)
    {
        if ((sint8)match_state.mode >= 3)
        {
            object_dispose(object);
            return -1;
        }
        object->flags |= 0xA0;
        for (idx = 0; idx < 64; ++idx)
        {
            child = object_create_hierarchy(object->res, object->tpl, &object_base_type, 0);
            XASSERT(child != NULL && child->model != NULL);

            child->flags |= 0x410;
            child->pos.x = (sint32)(random_next() << 17) >> 13;
            child->pos.y = (sint32)(random_next() << 17) >> 13;
            child->pos.z = (sint32)(random_next() << 17) >> 13;
            child->rot.z = random_next();
            child->model->render_flags = 64;
            object_update_matrix(child);
            object_append_child(object, child);
        }
        return 0;
    }
    if (mode != 0 || event == NULL)
        return 0;
    XASSERT(event->val_kind == OBJECT_EVENT_SCALAR);
    if (event->val.scalar == 0)
        return 0;
    child = object->child;
    x = camera_view.pose.t[0];
    y = camera_view.pose.t[1];
    z = camera_view.pose.t[2];
    old_x = object->matrix.t[0];
    x += (uint32)camera_view.pose.m[0][2] << 6;
    y += (uint32)camera_view.pose.m[1][2] << 6;
    z += (uint32)camera_view.pose.m[2][2] << 6;
    object->matrix.t[0] = x;
    dx = old_x - x;
    dy = object->matrix.t[1] - y + event->val.scalar * 762;
    dz = object->matrix.t[2] - z;
    object->matrix.t[1] = y;
    object->matrix.t[2] = z;
    while (child != NULL)
    {
        x = child->matrix.t[0];
        y = child->matrix.t[1];
        z = child->matrix.t[2];
        x = (x + dx + 0x20000 & 0x3FFFF) - 0x20000;
        y = (y + dy + 0x20000 & 0x3FFFF) - 0x20000;
        z = (z + dz + 0x20000 & 0x3FFFF) - 0x20000;
        child->matrix.t[0] = x;
        child->matrix.t[1] = y;
        child->matrix.t[2] = z;
        child = child->next;
    }
    return 0;
}
