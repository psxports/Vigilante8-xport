#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "effect.h"
#include "casnocty.h"
#if USE_NET
    #include "online_game.h"
#endif

static void blimp_release_payload(OBJECT *base)
{
    navigation_release_path(&((CASINO_BLIMP *)base)->navigation);
}

const OBJECT_TYPE blimp_type = {sizeof(CASINO_BLIMP), blimp_release_payload};
const OBJECT_HANDLER blimp_rider_handler, blimp_smoke_handler;

static sint32 blimp_clamp(sint32 val, sint32 low, sint32 high)
{
    return val < low ? low : (val > high ? high : val);
}

static sint32 blimp_angle12(uint32 angle)
{
    return (sint32)(angle << 20) >> 20;
}

static int blimp_outside_bounds(const CASINO_BLIMP *object)
{
    const PSX_RECT *bounds;
    if (object->vel.x < 0)
    {
        bounds = object->bounds;
        if (((sint16)((uint32)object->object.pos.x >> 16)) < bounds->x)
            return 1;
    }
    else
    {
        bounds = object->bounds;
        if (bounds->x + bounds->w < ((sint16)((uint32)object->object.pos.x >> 16)))
            return 1;
    }
    if (object->vel.z < 0)
    {
        bounds = object->bounds;
        return ((sint16)((uint32)object->object.pos.z >> 16)) < bounds->y;
    }
    else
    {
        bounds = object->bounds;
        return bounds->y + bounds->h < ((sint16)((uint32)object->object.pos.z >> 16));
    }
}

static sint32 blimp_smoke_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_EMITTER *object = (PARTICLE_EMITTER *)base;
    FUNCTION_MARKER(0x00000A9C, "CASNOCTY.DLL");
    if (mode == 0)
    {
        uint16 timer = object->timer - 1;
        object->timer = timer;
        if (timer == 65535)
        {
            RESOURCE *asset = object->res;
            uint32 kind = object->tpl;
            EFFECT_PARTICLE *child = (EFFECT_PARTICLE *)object_create_hierarchy(asset, kind, &effect_particle_type, 8);
            uint32 trig_phase = random_next() & 4095;
            const MATRIX *matrix;
            child->object.flags |= 0x4B4;
            child->vel.x = (sint32)(object->speed * (uint32)((sint16)rsin(trig_phase))) / 4096;
            child->vel.z = (sint32)(object->speed * (uint32)((sint16)rcos(trig_phase))) / 4096;
            child->vel.y = (uint32)object->vertical + ((sint32)(random_next() * object->vertical) >> 15);
            matrix = object_world_matrix(base);
            child->object.matrix.t[0] = matrix->t[0];
            child->object.matrix.t[1] = matrix->t[1];
            child->object.matrix.t[2] = matrix->t[2];
            child->object.handler = &effect_particle_handler;
            object_register(&child->object);
            object->timer = object->period;
        }
    }
    return 0;
}

static void blimp_attach_smoke(OBJECT *parent, uint16 kind)
{
    PARTICLE_EMITTER *child;
    RESOURCE *asset;
    const OBJECT_TEMPLATE *desc;
    FUNCTION_MARKER(0x00000BD0, "CASNOCTY.DLL");
    child = (PARTICLE_EMITTER *)object_allocate(&particle_emitter_type);
    child->object.handler = &blimp_smoke_handler;
    child->object.flags |= 0xA4;
    asset = res_library[14];
    child->tpl = 18;
    child->period = 4;
    child->object.counter = 2;
    child->speed = 512;
    child->res = asset;
    child->vertical = 0xFFFFFA00;
    desc = object_find_template(parent, kind);
    object_attach_template(parent, desc, &child->object);
    object_enable_updates(&child->object);
}

static sint32 blimp_rider_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    FUNCTION_MARKER(0x000006D4, "CASNOCTY.DLL");
    if (mode == 2)
    {
        object->rigid.object.flags |= 2;
    }
    else if (mode == 0)
    {
        uint32 player = object->rigid.object.id;
        uint32 flags = object->rigid.object.flags;
        CASINO_BLIMP *blimp = (CASINO_BLIMP *)object->rigid.object.target.link.object;
        XASSERT(blimp != NULL);

        const PAD_INPUT *pad = input_player(~player);
        uint32 buttons = pad->buttons;
        if ((flags & 1) != 0)
        {
            object->rigid.object.matrix.t[0] += object->rigid.vel.x / 128;
            object->rigid.object.matrix.t[1] += object->rigid.vel.y / 128;
            object->rigid.object.matrix.t[2] += object->rigid.vel.z / 128;
        }
        else
        {
            if (pad->type == 2)
            {
                if ((buttons & 0x800) != 0)
                {
                    sint32 tilt = object->controls.steering - 16;
                    object->controls.steering = tilt > -682 ? tilt : -682;
                }
                else if ((buttons & 0x1000) != 0)
                {
                    sint32 tilt = object->controls.steering + 16;
                    object->controls.steering = tilt < 682 ? tilt : 682;
                }
                else
                {
                    object->controls.steering -= object->controls.steering / 16;
                }
            }
            else if (pad->type == 3)
            {
                object->controls.steering = (pad->axes.val[0] - 128) * 5;
            }
            else if (pad->type == 4 || pad->type == 5)
            {
                sint32 adjusted = object->controls.steering + (pad->axes.val[0] - 128) / 4;
                if (adjusted < -682)
                    adjusted = -682;
                else if (adjusted > 682)
                    adjusted = 682;
                object->controls.steering = adjusted - object->controls.steering / 16;
            }
            if (blimp->object.state < 4)
            {
                if ((object->controls.steering < 0 ? -object->controls.steering : (sint32)object->controls.steering) >= 43)
                    blimp->object.state = -1;
            }
            if (blimp->object.state < 0)
            {
                blimp->object.rot.y += object->controls.steering / 32;
            }
            memmove(&object->rigid.object.matrix, &blimp->object.matrix, sizeof(object->rigid.object.matrix));
            {
                sint32 y = blimp->object.pos.y;
                sint32 z = blimp->object.pos.z;
                object->rigid.object.pos.x = blimp->object.pos.x;
                object->rigid.object.pos.y = y;
                object->rigid.object.pos.z = z;
            }
        }
        if (blimp->object.state < 5)
        {
            if ((object->rigid.object.flags & 1) != 0 || blimp->object.state == 4 || blimp->object.state != 2 && (buttons & 0x1000000) == 0)
                return 0;
        }
        {
            uint32 voice = audio_find_voice();
            const SOUND_BANK *table = audio_playback.main_bank;
            audio_play_at_point(voice, table, 20, blimp->object.pos.v);
            blimp->object.flags |= 0x20;
            object_schedule(&blimp->object, 120);
            vehicle_restore_handler(object);
            if (object->camera != NULL)
                follow_camera_reset(object->camera);
            object->rigid.object.flags = object->rigid.object.flags & 0xFEFFFFDD | 8;
        }
        if (blimp->object.state == 2 || blimp->object.state < 0)
            blimp->object.state = 0;
        else if (blimp->object.state >= 5)
            object->rigid.vel.y = 0xFFFFEE1F;
    }
    return 0;
}

static sint32 blimp_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    CASINO_BLIMP *object = (CASINO_BLIMP *)base;
    COLLISION_RESULT *resolved;
    uint32 val = mode == 0 && event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x00000C88, "CASNOCTY.DLL");
    if (mode >= 7)
        return 0;
    switch (mode)
    {
        case 0:
        {
            uint32 state;
            object->object.pos.x += object->vel.x;
            object->object.pos.y += object->vel.y;
            object->object.pos.z += object->vel.z;
            state = (sint8)(object->object.state + 1);
            if (state >= 7)
                goto animate;
            switch (state)
            {
                case 1:
                {
                    uint32 random = random_next();
                    OBJECT *other = object_list_get_id_first(&object_srcs, ((random * 8) >> 15) - 32);
                    NAV_PATH path;
                    object->dst = other;
                    path = navigation_find_path(base->matrix.t, other->pos.v);
                    navigation_set_path(&object->navigation, path);
                    object->object.state = 1;
                }
                    /* fall through to path following */
                case 2:
                {
                    uint32 heading;
                    sint32 turn;
                    uint32 yaw;
                    if ((game_clock.sim_tick - object->object.phase & 255) == 0)
                    {
                        OBJECT *other = object->dst;
                        NAV_PATH path = navigation_find_path(base->matrix.t, other->pos.v);
                        navigation_set_path(&object->navigation, path);
                    }
                    if (object->navigation.status == 0)
                    {
                        object->navigation.target_x = object->dst->pos.x;
                        object->navigation.target_z = object->dst->pos.z;
                    }
                    heading = navigation_local_heading(base, &object->navigation, 0x40000);
                    if (object->navigation.status < 0)
                        object->object.state = 2;
                    yaw = (uint16)object->steering;
                    turn = blimp_clamp(blimp_angle12(heading - yaw), -8, 8);
                    turn = (sint16)((uint32)((uint16)object->steering) + turn);
                    object->steering = turn;
                    object->object.rot.y += turn / 64;
                }
                    /* fall through to cruising */
                case 0:
                {
                    sint32 adjust;
                    sint32 desired;
                    uint32 ground;
                    if (object->object.state < 0 && blimp_outside_bounds(object))
                    {
                        object->object.rot.y += 16;
                        object->vel.x = -object->vel.x;
                        object->vel.z = -object->vel.z;
                    }
                    object_update_matrix(base);
                    adjust = blimp_clamp((object->object.matrix.m[0][2] * 3051 / 4096 - object->vel.x) / 16, -64, 64);
                    object->vel.x += adjust;
                    adjust = blimp_clamp((object->object.matrix.m[2][2] * 3051 / 4096 - object->vel.z) / 16, -64, 64);
                    object->vel.z += adjust;
                    ground = terrain_height_at(object->object.pos.x, object->object.pos.z);
                    desired = (sint32)(ground - ((uint32)object->object.pos.y + 409600)) / 16;
                    if (desired < -762)
                        desired = -762;
                    adjust = blimp_clamp(desired - object->vel.y, -64, 64);
                    object->vel.y += adjust;
                }
                break;
                case 3:
                {
                    uint32 ground;
                    sint32 turn;
                    sint32 error;
                    sint32 height;
                    sint32 prev;
                    sint32 adjust;
                    sint32 desired;
                    ground = terrain_height_at(object->object.pos.x, object->object.pos.z);
                    turn = object->steering;
                    height = ground - ((uint32)object->object.pos.y + 20480);
                    error = blimp_angle12(((uint16)object->dst->rot.y) - ((uint16)object->object.rot.y)) - (uint32)turn;
                    adjust = blimp_clamp(error, -8, 8);
                    turn = (sint16)((uint32)((uint16)object->steering) + adjust);
                    object->steering = turn;
                    object->object.rot.y += turn / 64;
                    adjust = blimp_clamp(-object->vel.x / 16, -64, 64);
                    prev = object->vel.z;
                    prev = -prev;
                    object->vel.x += adjust;
                    adjust = blimp_clamp(prev / 16, -64, 64);
                    object->vel.z += adjust;
                    desired = height / 16;
                    if (desired > 762)
                        desired = 762;
                    adjust = blimp_clamp(desired - object->vel.y, -64, 64);
                    object->vel.y += adjust;
                    object_update_matrix(base);
                    if (height < 409 && object->steering < 64)
                    {
                        uint32 voice;
                        const SOUND_BANK *table;
                        object->object.state = 3;
                        object->timer = 900;
                        voice = audio_find_voice();
                        table = audio_playback.main_bank;
                        audio_play_at_point(voice, table, 20, base->pos.v);
                    }
                }
                break;
                case 4:
                {
                    sint16 timer = object->timer - 1;
                    object->timer = timer;
                    if (timer == -1)
                    {
                        object->timer = 0;
                        object->object.state = 0;
                    }
                }
                break;
                case 5:
                {
                    uint32 raw;
                    sint32 adjust;
                    sint32 ground;
                    if (blimp_outside_bounds(object))
                    {
                        object->vel.z = 0;
                        object->vel.x = 0;
                    }
                    raw = (uint16)object->object.rot.x;
                    if (object->object.rot.x >= -511)
                        object->object.rot.x = raw - 4;
                    object_update_matrix(base);
                    adjust = blimp_clamp((object->object.matrix.m[0][2] * 3051 / 4096 - object->vel.x) / 16, -64, 64);
                    object->vel.x += adjust;
                    adjust = blimp_clamp((object->object.matrix.m[1][2] * 3051 / 4096 - object->vel.y) / 16, -64, 64);
                    object->vel.y += adjust;
                    adjust = blimp_clamp((object->object.matrix.m[2][2] * 3051 / 4096 - object->vel.z) / 16, -64, 64);
                    object->vel.z += adjust;
                    ground = terrain_height_at(object->object.pos.x, object->object.pos.z);
                    if (ground < object->object.pos.y && (object->object.flags & 0x8000) == 0)
                    {
                        object_advance_damage_stage(base);
                        object->object.state = 5;
                    }
                }
                break;
                case 6:
                    if ((object->object.flags & 0x8000) == 0)
                    {
                        audio_stop_voice(object->object.voice, 0);
                        object->object.voice = 0;
                        object_remove_registered(base);
                    }
                    break;
                default:
                    XASSERT(0);
            }
        }
        animate:
            if (val != 0)
            {
                OBJECT *node = object->object.child;
                uint32 volume;
                while (node != 0)
                {
                    if (node->id == 0)
                    {
                        node->rot.z += val << 8;
                        object_update_matrix(node);
                    }
                    else if (node->id == 1)
                    {
                        uint32 raw = (uint16)node->rot.x;
                        if (object->object.state == 3)
                        {
                            if (node->rot.x < 853)
                            {
                                node->rot.x = raw + 32;
                                object_update_matrix(node);
                            }
                        }
                        else if (node->rot.x != 0)
                        {
                            node->rot.x = raw - 32;
                            object_update_matrix(node);
                        }
                    }
                    node = node->next;
                }
                volume = audio_loop_volume(base->pos.v);
                audio_set_voice_volume(object->object.voice, volume, volume);
            }
            return 0;
        case 2:
        {
            object->object.flags &= 0xFFFFFFDF;
        }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            if ((uint32)other->kind == 2 && other->id < 0)
            {
                if (object->object.state != 3)
                    goto collision_state;
                {
                    sint32 heading = matrix_get_yaw(&other->matrix);
                    sint32 difference = (sint32)((heading - (uint32)((uint16)object->object.rot.y)) << 20) >> 16;
                    if (difference < 0)
                        difference = -difference;
                    if (difference < 4096)
                    {
                        FOLLOW_CAMERA *camera = ((VEHICLE *)other)->camera;
                        uint32 flags;
                        uint32 src;
                        sint32 dst;
                        uint32 vel_z;
                        sint32 voice;
                        const SOUND_BANK *table;
                        flags = other->flags;
                        other->handler = &blimp_rider_handler;
                        object_ref_set(&other->target.link, other, base);
                        other->flags = (flags | 0x1000020) & 0xFFFFFFF7;
                        src = object->object.pos.x;
                        dst = other->matrix.t[0];
                        ((VEHICLE *)other)->rigid.vel.v[0] = (src - dst) << 2;
                        src = object->object.pos.y;
                        dst = other->matrix.t[1];
                        ((VEHICLE *)other)->rigid.vel.v[1] = (src - dst) << 2;
                        vel_z = (object->object.pos.z - other->matrix.t[2]) * 4;
                        ((VEHICLE *)other)->rigid.vel.v[2] = vel_z;
                        voice = other->voice;
                        ((VEHICLE *)other)->controls.steering = 0;
                        audio_set_voice_volume(voice, 0, vel_z);
                        object_schedule(other, 32);
                        if (camera != 0)
                        {
                            TIMED_PATH_POINT *points = malloc(2 * sizeof(*points));
                            XASSERT(points != NULL);
                            sint32 x = camera->object.pos.x;
                            sint32 y = camera->object.pos.y;
                            sint32 z = camera->object.pos.z;
                            sint32 component;
                            sint32 coord;
                            points[0].pos.x = x;
                            points[0].pos.y = y;
                            points[0].pos.z = z;
                            points[0].time = 120;
                            component = object->object.matrix.m[0][2];
                            coord = object->object.matrix.t[0];
                            points[1].pos.x = coord - component * 100;
                            coord = object->object.matrix.t[1];
                            points[1].pos.y = coord - 204800;
                            component = object->object.matrix.m[2][2];
                            coord = object->object.matrix.t[2];
                            points[1].pos.z = coord - component * 100;
                            points[1].time = 0;
                            follow_camera_start_path(camera, points);
                            camera->range = 1024000;
                        }
#if USE_NET
                        if (camera != NULL || online_game_active())
#else
                        if (camera != NULL)
#endif
                        {
                            object->timer = 0;
                            object->object.state = 0;
                        }
                        src = audio_find_voice();
                        const RESOURCE *sound_res = base->res;
                        table = sound_res->sound_bank;
                        audio_play_at_point(src, table, 0, base->pos.v);
                        return 0;
                    }
                }
            }
        collision_state:
            if (object->object.state < 4)
            {
                if ((uint32)other->kind == 7)
                {
                    if (object_apply_damage(base, other->counter) != 0)
                    {
                        object->object.state = 4;
                        blimp_attach_smoke(base, 0x8000);
                        blimp_attach_smoke(base, 0x8001);
                    }
                }
                else if ((uint32)other->kind != 3)
                {
                    sint32 impact;
                    uint32 voice;
                    const SOUND_BANK *table;
                    col_resolve_contact(base, event->contact);
                    resolved = &event->contact->result;
                    impact = (object->vel.x * resolved->world_n.vx + object->vel.y * resolved->world_n.vy + object->vel.z * resolved->world_n.vz) / 2048;
                    if (impact >= 0)
                        return 0;
                    object->vel.x -= impact * resolved->world_n.vx / 4096;
                    object->vel.y -= impact * resolved->world_n.vy / 4096;
                    object->vel.z -= impact * resolved->world_n.vz / 4096;
                    voice = audio_find_voice();
                    table = audio_playback.main_bank;
                    audio_play_at_point(voice, table, 7, base->pos.v);
                }
            }
            else if (object->object.state < 5)
            {
                if ((uint32)other->kind == 0 && (object->object.flags & 0x8000) == 0)
                {
                    object_advance_damage_stage(base);
                    object->object.state = 5;
                }
            }
        }
            return 0;
        case 1:
        {
            LEVEL_AREA *bounds;
            uint32 voice;
            const SOUND_BANK *table;
            object->object.flags = 132;
            bounds = level_area_find(0);
            object->bounds = &bounds->rect;
            voice = audio_find_voice();
            object->object.voice = voice;
            table = object->object.res->sound_bank;
            audio_start_voice((sint8)voice, table, 4, 0, voice << 24);
        }
            return 0;
        case 4:
        {
            navigation_release_path(&object->navigation);
            /* the stop result and its input v0 carrier are unobserved */
            audio_stop_voice(object->object.voice, 0);
        }
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY casnocty_blimp_1_factory = {&blimp_type, NULL};
const OBJECT_HANDLER casnocty_blimp_1_handler = {blimp_callback};
const OBJECT_HANDLER blimp_rider_handler = {blimp_rider_callback};
const OBJECT_HANDLER blimp_smoke_handler = {blimp_smoke_callback};

static const VECTOR3 casino_water_damage_point = {
    .v = {0, 0, 0}
};

static CASINO_WATER_ENTRY *casino_water_add(CASINO_WATER *water, OBJECT *other)
{
    CASINO_WATER_ENTRY *node = calloc(1, sizeof(*node));
    XASSERT(node != NULL);
    node->prev = water->last;
    if (water->last != NULL)
        water->last->next = node;
    else
        water->first = node;
    water->last = node;
    object_ref_set(&node->target, &water->object, other);
    return node;
}

static CASINO_WATER_ENTRY *casino_water_find(const CASINO_WATER *water, const OBJECT *other)
{
    CASINO_WATER_ENTRY *node = water->first;
    while (node != NULL)
    {
        if (node->target.object == other)
            return node;
        node = node->next;
    }
    return NULL;
}

static void casino_water_remove(CASINO_WATER *water, CASINO_WATER_ENTRY *node)
{
    if (node->prev != NULL)
        node->prev->next = node->next;
    else
        water->first = node->next;
    if (node->next != NULL)
        node->next->prev = node->prev;
    else
        water->last = node->prev;
    object_ref_clear(&node->target);
    free(node);
}

void casino_water_release(OBJECT *object)
{
    CASINO_WATER *water = (CASINO_WATER *)object;
    while (water->first != NULL)
    {
        casino_water_remove(water, water->first);
    }
}

const OBJECT_TYPE casino_water_type = {sizeof(CASINO_WATER), casino_water_release};

static sint32 casino_water_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CASINO_WATER *water = (CASINO_WATER *)object;
    FUNCTION_MARKER(0x00001D00, "CASNOCTY.DLL");
    if (mode == 1)
    {
        object->kind = 3;
        water->first = water->last = NULL;
    }
    else if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
        {
            if ((other->flags & 0x4000) != 0)
            {
                CASINO_WATER_ENTRY *node = casino_water_add(water, other);
                node->deadline = game_clock.sim_tick + 300 | 1;
                if ((object->flags & 1) == 0)
                    object_schedule(object, 60);
                effect_splash_create(0, other->matrix.t, level_objects.controller->res, 0x58B, 0x58A, 4, 60);
                other->flags &= 0xFFFFBFFF;
                object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = other}}, 0xFFFFBFFF);
            }
            else
            {
                CASINO_WATER_ENTRY *node = casino_water_find(water, other);
                XASSERT(node != NULL);
                if (node != NULL)
                    node->deadline |= 1;
            }
        }
    }
    else if (mode == 2)
    {
        CASINO_WATER_ENTRY *node = water->first;
        uint32 active = 0;
        uint32 carrier = 0;
        sint32 voice;
        while (node != NULL)
        {
            CASINO_WATER_ENTRY *next = node->next;
            if ((node->deadline & 1) != 0)
            {
                OBJECT *other = node->target.object;
                if ((uint32)(other != NULL ? other->counter : 0) != 0)
                {
                    uint32 frame = game_clock.sim_tick;
                    uint32 cleared = node->deadline & 0xFFFFFFFE;
                    node->deadline = cleared;
                    carrier = cleared < frame;
                    if (carrier != 0)
                    {
                        vehicle_apply_damage((VEHICLE *)node->target.object, -20, casino_water_damage_point.v, 1);
                        voice = object->voice;
                        carrier = voice;
                        active = 1;
                        if (voice == 0)
                        {
                            uint32 allocated = audio_find_voice();
                            const SOUND_BANK *table;
                            object->voice = allocated;
                            table = object->res->sound_bank;
                            carrier = audio_start_voice((sint8)allocated, table, 2, 0, allocated << 24);
                        }
                    }
                    other = node->target.object;
                    if (other != NULL)
                        carrier = (uint32)object_list_send_event(&object_active, 9, &(OBJECT_EVENT){OBJECT_EVENT_OBJECT, {.object = other}}, carrier);
                    node = next;
                    continue;
                }
            }
            {
                OBJECT *other = node->target.object;
                if (other != NULL)
                    other->flags |= 0x4000;
                casino_water_remove(water, node);
            }
            node = next;
        }
        if (active == 0)
        {
            voice = object->voice;
            if (voice == 0)
                goto timer;
            audio_stop_voice(voice, carrier);
            object->voice = 0;
        }
        if (object->voice != 0)
        {
            uint32 volume = audio_pos_volume(object->pos.v);
            audio_set_voice_volume(object->voice, volume, volume);
        }
    timer:
        if (water->last != NULL)
            object_schedule(object, 60);
    }
    return 0;
}

static sint32 casino_ambient_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00001FE0, "CASNOCTY.DLL");
    if (mode == 1)
    {
        object_schedule(object, object->phase + 120);
    }
    else if (mode == 0)
    {
        uint32 volume = audio_loop_volume(object->pos.v);
        if (volume != 0)
        {
            audio_set_voice_volume(object->voice, volume, volume);
        }
        else
        {
            object_disable_updates(object);
            object_schedule(object, 120);
            audio_stop_voice(object->voice, 0);
            object->voice = 0;
        }
    }
    else if (mode == 2)
    {
        uint32 volume = audio_loop_volume(object->pos.v);
        if (volume != 0)
        {
            uint32 voice;
            const RESOURCE *res;
            const SOUND_BANK *bank;
            XASSERT(object->voice == 0);
            voice = audio_find_voice();
            res = object->res;
            object->voice = voice;
            bank = res->sound_bank;
            audio_start_voice((sint8)voice, bank, 3, volume, voice << 24);
            object_enable_updates(object);
        }
        else
        {
            object_schedule(object, 120);
        }
    }
    else
    {
        return object_default_callback(object, mode, event);
    }
    return 0;
}

const OBJECT_FACTORY casnocty_water_1_factory = {&casino_water_type, NULL};
const OBJECT_HANDLER casnocty_water_1_handler = {casino_water_callback};
const OBJECT_FACTORY casnocty_pelicana_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_pelicana_1_handler = {casino_ambient_callback};

const OBJECT_TYPE casino_steam_type = {sizeof(CASINO_STEAM), NULL};
static sint32 casino_steam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
const OBJECT_HANDLER casino_steam_handler = {casino_steam_callback};
static const VECTOR3 casino_steam_force = {
    .v = {0, -8192, 0}
};

static const struct
{
    COLLISION_BOX box;
    COLLISION_SHAPE end;
} casino_steam_shape = {
    {{1, 0}, {{-10240, -262144, -10240}, {10240, 0, 10240}}},
    {0,      0                                             }
};

const COLLISION_VIEW casino_steam_view = {&casino_steam_shape.box.header, sizeof(casino_steam_shape)};

static sint32 casino_palm_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x00000168, "CASNOCTY.DLL");
    if (mode == 1)
    {
        if (object->state != 0)
        {
            model_destroy(object->model);
            object->model = NULL;
            object_retarget_hierarchy(object, res_library[14], 36, 8);
            object->flags |= 0x34;
        }
        else
        {
            object->handler = &object_default_handler;
        }
    }
    else if (mode == 5)
    {
        const SOUND_BANK *table = audio_playback.main_bank;
        audio_play_nearby(table, 59, object->pos.v);
    }
    return 0;
}

static sint32 casino_sign_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x0000020C, "CASNOCTY.DLL");
    if (mode == 0)
    {
        OBJECT *node = object->child;
        node->rot.y += 17;
        if (val != 0)
        {
            object_update_matrix(object->child);
        }
        return 0;
    }
    if (mode == 1)
    {
        OBJECT *node;
        object->flags |= 0x80;
        node = object->child;
        node->rot.y = random_next();
    }
    return object_default_callback(object, mode, event);
}

static sint32 casino_steam_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    CASINO_STEAM *steam = (CASINO_STEAM *)object;
    uint32 val = event != NULL ? event->val.scalar : 0;
    FUNCTION_MARKER(0x000002BC, "CASNOCTY.DLL");
    if (mode == 2)
    {
        steam->timer = 65535;
        return 0;
    }
    if (mode == 3)
    {
        OBJECT *other = event->contact->object;
        if (other->kind == 2)
            object_apply_force(&((VEHICLE *)other)->rigid, casino_steam_force.v, object->pos.v);
        return 0;
    }
    if (mode == 0)
    {
        uint16 timer = steam->timer - 1;
        OBJECT *node;
        steam->timer = timer;
        if (timer == 65535)
        {
            RESOURCE *asset = res_library[14];
            OBJECT *child = object_create_hierarchy(asset, 32, &effect_particle_type, 8);
            if (child != 0)
            {
                EFFECT_PARTICLE *particle = (EFFECT_PARTICLE *)child;
                uint32 trig_phase = random_next() & 4095;
                child->flags |= 0x410;
                particle->vel.x = (sint32)(steam->speed * ((sint16)rsin(trig_phase))) / 4096;
                particle->vel.z = (sint32)(steam->speed * ((sint16)rcos(trig_phase))) / 4096;
                child->pos.x = 0;
                particle->vel.y = steam->vertical + ((sint32)(random_next() * steam->vertical) >> 15);
                child->pos.y = 0;
                child->pos.z = 0;
                child->handler = &object_anim_destroy_handler;
                object_append_child(object, child);
            }
            steam->timer = steam->period;
        }
        node = object->child;
        if (node == 0)
        {
            object_remove_registered(object);
            return -1;
        }
        do
        {
            EFFECT_PARTICLE *particle = (EFFECT_PARTICLE *)node;
            node->rot.z += 32;
            node->pos.x += particle->vel.x;
            node->pos.y += particle->vel.y;
            node->pos.z += particle->vel.z;
            if (val != 0)
                object_update_matrix(node);
            node = node->next;
        } while (node != 0);
    }
    return 0;
}

static sint32 casino_manhole_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    FUNCTION_MARKER(0x000004E8, "CASNOCTY.DLL");
    if (mode == 1)
    {
        object->flags = 256;
        object->kind = 3;
    }
    else if (mode == 2)
    {
        OBJECT *child = object_allocate(&casino_steam_type);
        CASINO_STEAM *steam = (CASINO_STEAM *)child;
        uint32 flags, voice;
        const SOUND_BANK *table;
        memmove(&child->matrix, &object->matrix, sizeof(MATRIX));
        child->matrix.t[1] = terrain_height_at(child->matrix.t[0], child->matrix.t[2]);
        flags = child->flags;
        child->handler = &casino_steam_handler;
        child->extent = 0x40000;
        child->kind = 7;
        child->shape = (COLLISION_VIEW){&casino_steam_shape.box.header, sizeof(casino_steam_shape)};
        steam->period = 4;
        steam->speed = 512;
        child->counter = mode;
        child->flags = flags | 0x184;
        steam->vertical = 0xFFFFF800;
        object_register(child);
        object_schedule(child, 60);
        object_restart_anim(object);
        object_enable_anim(object);
        voice = audio_find_voice();
        table = audio_playback.main_bank;
        audio_play_at_point(voice, table, 59, object->pos.v);
    }
    else if (mode == 3)
    {
        if (event->contact->object->kind == 2)
        {
            object->flags |= 0x20;
            object_schedule(object, 15);
        }
    }
    else if (mode == 5)
    {
        object_update_matrix(object);
        object->flags &= 0xFFFFFFDF;
        object_disable_anim(object);
        return -1;
    }
    return 0;
}

const OBJECT_FACTORY casnocty_palm1_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_palm1_1_handler = {casino_palm_callback};
const OBJECT_FACTORY casnocty_burger_sign_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_burger_sign_1_handler = {casino_sign_callback};
const OBJECT_FACTORY casnocty_manhole_1_factory = {&object_base_type, NULL};
const OBJECT_HANDLER casnocty_manhole_1_handler = {casino_manhole_callback};
