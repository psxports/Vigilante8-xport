#include <stdlib.h>
#include "game.h"
#include "effect_particle.h"

typedef struct CASINO_BLIMP
{
    OBJECT object;
    VECTOR3 velocity;
    OBJECT *dst;
    NAV_PATH_STATE navigation;
    const PSX_RECT *bounds;
    sint16 steering;
    uint16 timer;
} CASINO_BLIMP;

static void blimp_release_payload(OBJECT *base)
{
    CASINO_BLIMP *object = (CASINO_BLIMP *)base;
    navigation_release_path(&object->navigation);
}

static const OBJECT_TYPE blimp_type = {sizeof(CASINO_BLIMP), blimp_release_payload};
static const OBJECT_HANDLER blimp_rider_handler, blimp_smoke_handler;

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
    sint32 velocity = object->velocity.v[0];
    const PSX_RECT *bounds;
    sint32 pos;
    sint32 low;
    if (velocity < 0)
    {
        bounds = object->bounds;
        pos = (sint16)((uint32)object->object.pos.x >> 16);
        low = bounds->x;
        if (pos < low)
            return 1;
    }
    else
    {
        sint32 extent;
        bounds = object->bounds;
        low = bounds->x;
        extent = bounds->w;
        pos = (sint16)((uint32)object->object.pos.x >> 16);
        if (low + extent < pos)
            return 1;
    }
    velocity = object->velocity.v[2];
    if (velocity < 0)
    {
        bounds = object->bounds;
        pos = (sint16)((uint32)object->object.pos.z >> 16);
        low = bounds->y;
        return pos < low;
    }
    else
    {
        sint32 extent;
        bounds = object->bounds;
        low = bounds->y;
        extent = bounds->h;
        pos = (sint16)((uint32)object->object.pos.z >> 16);
        return low + extent < pos;
    }
}

static uint32 blimp_smoke_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    PARTICLE_EMITTER *object = (PARTICLE_EMITTER *)base;
    FUNCTION_MARKER(0x00000A9C, "CASNOCTY.DLL");
    if (mode == 0)
    {
        uint16 timer = object->timer - 1;
        object->timer = timer;
        if (timer == 65535)
        {
            RESOURCE *asset = object->resource;
            uint32 kind = object->template_idx;
            EFFECT_PARTICLE *child = (EFFECT_PARTICLE *)object_create_hierarchy(asset, kind, &effect_particle_type, 8);
            uint32 random = random_next();
            uint32 flags = child->object.flags;
            uint32 trig_phase = random & 4095;
            uint32 s;
            uint32 c;
            uint32 speed;
            sint32 product;
            uint32 vertical;
            const MATRIX *matrix;
            uint32 x;
            uint32 y;
            uint32 z;
            child->object.flags = flags | 0x4B4;
            s = (sint16)rsin(trig_phase);
            speed = object->speed;
            product = speed * s;
            child->velocity.v[0] = product / 4096;
            c = (sint16)rcos(trig_phase);
            speed = object->speed;
            product = speed * c;
            child->velocity.v[2] = product / 4096;
            random = random_next();
            vertical = object->vertical;
            product = random * vertical;
            child->velocity.v[1] = vertical + (product >> 15);
            matrix = object_world_matrix(base);
            x = matrix->t[0];
            y = matrix->t[1];
            z = matrix->t[2];
            child->object.transform.t[0] = x;
            child->object.transform.t[1] = y;
            child->object.transform.t[2] = z;
            child->object.handler = &effect_particle_handler;
            object_register(&child->object);
            timer = object->period;
            object->timer = timer;
        }
    }
    return 0;
}

static void blimp_attach_smoke(OBJECT *parent, uint16 kind)
{
    PARTICLE_EMITTER *child;
    uint32 flags;
    RESOURCE *asset;
    const OBJECT_TEMPLATE *desc;
    FUNCTION_MARKER(0x00000BD0, "CASNOCTY.DLL");
    child = (PARTICLE_EMITTER *)object_allocate(&particle_emitter_type);
    flags = child->object.flags;
    child->object.handler = &blimp_smoke_handler;
    child->object.flags = flags | 0xA4;
    asset = resource_library[14u];
    child->template_idx = 18;
    child->period = 4;
    child->object.health = 2;
    child->speed = 512;
    child->resource = asset;
    child->vertical = 0xFFFFFA00;
    desc = object_find_template(parent, kind);
    object_attach_template(parent, desc, &child->object);
    (void)object_enable_updates(&child->object);
}

static uint32 blimp_rider_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *object = (VEHICLE *)base;
    FUNCTION_MARKER(0x000006D4, "CASNOCTY.DLL");
    if (mode == 2)
    {
        uint32 flags = object->rigid.object.flags;
        object->rigid.object.flags = flags | 2;
    }
    else if (mode == 0)
    {
        uint32 player = object->rigid.object.id;
        uint32 flags = object->rigid.object.flags;
        CASINO_BLIMP *blimp = (CASINO_BLIMP *)object->rigid.object.target.link.object;
        XASSERT(blimp != NULL);
        if (blimp == NULL)
            game_fatal("Expired blimp rider link");
        const PAD_INPUT *pad = &pad_input[(uintptr)~player];
        uint32 buttons = pad->buttons;
        sint32 state;
        if ((flags & 1) != 0)
        {
            sint32 velocity = object->rigid.velocity.v[0];
            uint32 pos = object->rigid.object.transform.t[0];
            sint32 next = object->rigid.velocity.v[1];
            object->rigid.object.transform.t[0] = pos + (velocity / 128);
            pos = object->rigid.object.transform.t[1];
            velocity = object->rigid.velocity.v[2];
            object->rigid.object.transform.t[1] = pos + (next / 128);
            pos = object->rigid.object.transform.t[2];
            object->rigid.object.transform.t[2] = pos + (velocity / 128);
        }
        else
        {
            sint32 kind = pad->type;
            if (kind == 2)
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
                    sint32 tilt = object->controls.steering;
                    uint32 raw = (uint16)object->controls.steering;
                    object->controls.steering = raw - (tilt / 16);
                }
            }
            else if (kind == 3)
            {
                sint32 axis = pad->axes.val[0] - 128;
                object->controls.steering = axis * 5;
            }
            else if (kind == 4 || kind == 5)
            {
                sint32 axis = pad->axes.val[0] - 128;
                sint32 tilt = object->controls.steering;
                sint32 adjusted = tilt + axis / 4;
                sint32 old;
                if (adjusted < -682)
                    adjusted = -682;
                else if (adjusted > 682)
                    adjusted = 682;
                old = object->controls.steering;
                object->controls.steering = adjusted - old / 16;
            }
            state = (sint8)blimp->object.state;
            if (state < 4)
            {
                sint32 tilt = object->controls.steering;
                sint32 mag = tilt < 0 ? -tilt : tilt;
                if (mag >= 43)
                    blimp->object.state = 255;
            }
            state = (sint8)blimp->object.state;
            if (state < 0)
            {
                sint32 tilt = object->controls.steering;
                uint32 yaw = (uint16)blimp->object.rotation.y;
                blimp->object.rotation.y = yaw + (tilt / 32);
            }
            object->rigid.object.transform = blimp->object.transform;
            {
                uint32 x = blimp->object.pos.x;
                uint32 y = blimp->object.pos.y;
                uint32 z = blimp->object.pos.z;
                object->rigid.object.pos.x = x;
                object->rigid.object.pos.y = y;
                object->rigid.object.pos.z = z;
            }
        }
        state = (sint8)blimp->object.state;
        if (state < 5)
        {
            flags = object->rigid.object.flags;
            if ((flags & 1) != 0 || state == 4)
                return 0;
            if (state != 2 && (buttons & 0x1000000) == 0)
                return 0;
        }
        {
            uint32 voice = audio_find_voice();
            const SOUND_BANK *table = audio_playback.main_bank;
            FOLLOW_CAMERA *camera;
            audio_play_at_point(voice, table, 20, blimp->object.pos.v);
            flags = blimp->object.flags;
            blimp->object.flags = flags | 0x20;
            object_schedule(&blimp->object, 120);
            vehicle_restore_handler(object);
            camera = object->camera;
            follow_camera_reset(camera);
            flags = object->rigid.object.flags;
            object->rigid.object.flags = (flags & 0xFEFFFFDD) | 8;
        }
        state = (sint8)blimp->object.state;
        if (state == 2 || state < 0)
            blimp->object.state = 0;
        else if (state >= 5)
            object->rigid.velocity.v[1] = 0xFFFFEE1F;
    }
    return 0;
}

static uint32 blimp_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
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
            uint32 x = object->object.pos.x;
            uint32 vx = object->velocity.v[0];
            uint32 y;
            uint32 vy;
            uint32 z;
            uint32 vz;
            uint32 state;
            object->object.pos.x = x + vx;
            y = object->object.pos.y;
            vy = object->velocity.v[1];
            z = object->object.pos.z;
            object->object.pos.y = y + vy;
            vz = object->velocity.v[2];
            object->object.pos.z = z + vz;
            state = (sint8)(object->object.state + 1);
            if (state >= 7)
                goto animate;
            switch (state)
            {
                case 1:
                {
                    uint32 random = random_next();
                    OBJECT *other = object_list_get_id_first(&object_srcs, (random * 8 >> 15) - 32);
                    NAV_PATH_POINT *path;
                    object->dst = other;
                    path = navigation_find_path(base->transform.t, other->pos.v, 70560, 0);
                    navigation_set_path(&object->navigation, path);
                    object->object.state = 1;
                }
                    /* fall through to path following */
                case 2:
                {
                    uint32 phase = object->object.phase;
                    uint32 frame = game_clock.sim_tick;
                    uint32 heading;
                    sint32 turn;
                    uint32 yaw;
                    if (((frame - phase) & 255) == 0)
                    {
                        OBJECT *other = object->dst;
                        NAV_PATH_POINT *path = navigation_find_path(base->transform.t, other->pos.v, 70560, 0);
                        navigation_set_path(&object->navigation, path);
                    }
                    if (object->navigation.status == 0)
                    {
                        OBJECT *dst0 = object->dst;
                        OBJECT *dst1 = object->dst;
                        uint32 coord = dst0->pos.x;
                        object->navigation.target_x = coord;
                        coord = dst1->pos.z;
                        object->navigation.target_z = coord;
                    }
                    heading = navigation_local_heading(base, &object->navigation, 0x40000);
                    if (object->navigation.status < 0)
                        object->object.state = 2;
                    yaw = (uint16)object->steering;
                    turn = blimp_clamp(blimp_angle12(heading - yaw), -8, 8);
                    yaw = (uint16)object->steering;
                    turn = (sint16)(yaw + turn);
                    object->steering = turn;
                    yaw = (uint16)object->object.rotation.y;
                    object->object.rotation.y = yaw + (turn / 64);
                }
                    /* fall through to cruising */
                case 0:
                {
                    sint32 component;
                    uint32 velocity;
                    sint32 error;
                    sint32 adjust;
                    sint32 desired;
                    uint32 coord;
                    uint32 ground;
                    if ((sint8)object->object.state < 0 && blimp_outside_bounds(object))
                    {
                        uint32 yaw = (uint16)object->object.rotation.y;
                        uint32 vx0 = object->velocity.v[0];
                        uint32 vz0 = object->velocity.v[2];
                        object->object.rotation.y = yaw + 16;
                        object->velocity.v[0] = -vx0;
                        object->velocity.v[2] = -vz0;
                    }
                    object_update_matrix(base);
                    component = object->object.transform.m[0][2];
                    velocity = object->velocity.v[0];
                    desired = component * 3051 / 4096;
                    error = desired - velocity;
                    adjust = blimp_clamp(error / 16, -64, 64);
                    component = object->object.transform.m[2][2];
                    velocity = object->velocity.v[0];
                    object->velocity.v[0] = velocity + adjust;
                    velocity = object->velocity.v[2];
                    desired = component * 3051 / 4096;
                    error = desired - velocity;
                    adjust = blimp_clamp(error / 16, -64, 64);
                    x = object->object.pos.x;
                    velocity = object->velocity.v[2];
                    z = object->object.pos.z;
                    object->velocity.v[2] = velocity + adjust;
                    ground = terrain_height_at(x, z);
                    coord = object->object.pos.y;
                    error = ground - (coord + 409600);
                    desired = error / 16;
                    if (desired < -762)
                        desired = -762;
                    velocity = object->velocity.v[1];
                    error = desired - velocity;
                    adjust = blimp_clamp(error, -64, 64);
                    velocity = object->velocity.v[1];
                    object->velocity.v[1] = velocity + adjust;
                }
                break;
                case 3:
                {
                    uint32 ground;
                    OBJECT *other;
                    uint32 coord;
                    uint32 yaw;
                    uint32 other_yaw;
                    sint32 turn;
                    sint32 error;
                    sint32 height;
                    uint32 velocity;
                    uint32 prev;
                    sint32 adjust;
                    sint32 desired;
                    x = object->object.pos.x;
                    z = object->object.pos.z;
                    ground = terrain_height_at(x, z);
                    other = object->dst;
                    coord = object->object.pos.y;
                    yaw = (uint16)object->object.rotation.y;
                    other_yaw = (uint16)other->rotation.y;
                    turn = object->steering;
                    height = ground - (coord + 20480);
                    error = blimp_angle12(other_yaw - yaw) - (uint32)turn;
                    adjust = blimp_clamp(error, -8, 8);
                    yaw = (uint16)object->steering;
                    turn = (sint16)(yaw + adjust);
                    object->steering = turn;
                    velocity = object->velocity.v[0];
                    yaw = (uint16)object->object.rotation.y;
                    prev = -velocity;
                    object->object.rotation.y = yaw + (turn / 64);
                    adjust = blimp_clamp((sint32)prev / 16, -64, 64);
                    prev = object->velocity.v[2];
                    velocity = object->velocity.v[0];
                    prev = -prev;
                    object->velocity.v[0] = velocity + adjust;
                    adjust = blimp_clamp((sint32)prev / 16, -64, 64);
                    velocity = object->velocity.v[2];
                    object->velocity.v[2] = velocity + adjust;
                    desired = height / 16;
                    if (desired > 762)
                        desired = 762;
                    velocity = object->velocity.v[1];
                    error = desired - velocity;
                    adjust = blimp_clamp(error, -64, 64);
                    velocity = object->velocity.v[1];
                    object->velocity.v[1] = velocity + adjust;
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
                    sint32 pitch;
                    uint32 raw;
                    sint32 component;
                    uint32 velocity;
                    uint32 desired;
                    sint32 error;
                    sint32 adjust;
                    sint32 ground;
                    sint32 coord;
                    if (blimp_outside_bounds(object))
                    {
                        object->velocity.v[2] = 0;
                        object->velocity.v[0] = 0;
                    }
                    pitch = object->object.rotation.x;
                    raw = (uint16)object->object.rotation.x;
                    if (pitch >= -511)
                        object->object.rotation.x = raw - 4;
                    object_update_matrix(base);
                    component = object->object.transform.m[0][2];
                    velocity = object->velocity.v[0];
                    desired = component * 3051 / 4096;
                    error = desired - velocity;
                    adjust = blimp_clamp(error / 16, -64, 64);
                    component = object->object.transform.m[1][2];
                    velocity = object->velocity.v[0];
                    object->velocity.v[0] = velocity + adjust;
                    velocity = object->velocity.v[1];
                    desired = component * 3051 / 4096;
                    error = desired - velocity;
                    adjust = blimp_clamp(error / 16, -64, 64);
                    component = object->object.transform.m[2][2];
                    velocity = object->velocity.v[1];
                    object->velocity.v[1] = velocity + adjust;
                    velocity = object->velocity.v[2];
                    desired = component * 3051 / 4096;
                    error = desired - velocity;
                    adjust = blimp_clamp(error / 16, -64, 64);
                    x = object->object.pos.x;
                    velocity = object->velocity.v[2];
                    z = object->object.pos.z;
                    object->velocity.v[2] = velocity + adjust;
                    ground = terrain_height_at(x, z);
                    coord = object->object.pos.y;
                    if (ground < coord && (object->object.flags & 0x8000) == 0)
                    {
                        object_advance_damage_stage(base);
                        object->object.state = 5;
                    }
                }
                break;
                case 6:
                    if ((object->object.flags & 0x8000) == 0)
                    {
                        sint32 voice = object->object.voice;
                        audio_stop_voice(voice, 0);
                        object->object.voice = 0;
                        object_remove_registered(base);
                    }
                    break;
                default:
                    abort();
            }
        }
        animate:
            if (val != 0)
            {
                OBJECT *node = object->object.child;
                uint32 spin = val << 8;
                uint32 volume;
                sint32 voice;
                while (node != 0)
                {
                    sint32 kind = node->id;
                    if (kind == 0)
                    {
                        uint32 yaw = (uint16)node->rotation.z;
                        node->rotation.z = yaw + spin;
                        object_update_matrix(node);
                    }
                    else if (kind == 1)
                    {
                        sint32 state = (sint8)object->object.state;
                        sint32 pitch = node->rotation.x;
                        uint32 raw = (uint16)node->rotation.x;
                        if (state == 3)
                        {
                            if (pitch < 853)
                            {
                                node->rotation.x = raw + 32;
                                object_update_matrix(node);
                            }
                        }
                        else if (pitch != 0)
                        {
                            node->rotation.x = raw - 32;
                            object_update_matrix(node);
                        }
                    }
                    node = node->next;
                }
                volume = audio_loop_volume(base->pos.v);
                voice = object->object.voice;
                audio_set_voice_volume(voice, volume, volume);
            }
            return 0;
        case 2:
        {
            uint32 flags = object->object.flags;
            object->object.flags = flags & 0xFFFFFFDF;
        }
            return 0;
        case 3:
        {
            OBJECT *other = event->contact->object;
            uint32 kind = other->kind;
            sint32 state;
            if (kind == 2 && other->id < 0)
            {
                state = (sint8)object->object.state;
                if (state != 3)
                    goto collision_state;
                {
                    uint32 heading = matrix_get_yaw(&other->transform.sdk);
                    uint32 yaw = (uint16)object->object.rotation.y;
                    sint32 difference = (sint32)((heading - yaw) << 20) >> 16;
                    if (difference < 0)
                        difference = -difference;
                    if (difference < 4096)
                    {
                        FOLLOW_CAMERA *camera = ((VEHICLE *)other)->camera;
                        uint32 flags;
                        uint32 src;
                        uint32 dst;
                        uint32 velocity_z;
                        sint32 voice;
                        const SOUND_BANK *table;
                        flags = other->flags;
                        other->handler = &blimp_rider_handler;
                        object_ref_set(&other->target.link, other, base);
                        other->flags = (flags | 0x1000020) & 0xFFFFFFF7;
                        src = object->object.pos.x;
                        dst = other->transform.t[0];
                        ((VEHICLE *)other)->rigid.velocity.v[0] = (src - dst) << 2;
                        src = object->object.pos.y;
                        dst = other->transform.t[1];
                        ((VEHICLE *)other)->rigid.velocity.v[1] = (src - dst) << 2;
                        src = object->object.pos.z;
                        dst = other->transform.t[2];
                        velocity_z = (src - dst) << 2;
                        ((VEHICLE *)other)->rigid.velocity.v[2] = velocity_z;
                        voice = other->voice;
                        ((VEHICLE *)other)->controls.steering = 0;
                        audio_set_voice_volume(voice, 0, velocity_z);
                        object_schedule(other, 32);
                        if (camera != 0)
                        {
                            TIMED_PATH_POINT *points = malloc(2u * sizeof(*points));
                            if (points == NULL)
                                game_fatal("Cannot allocate camera path");
                            uint32 x = camera->object.pos.x;
                            uint32 y = camera->object.pos.y;
                            uint32 z = camera->object.pos.z;
                            sint32 component;
                            uint32 coord;
                            points[0].pos.x = x;
                            points[0].pos.y = y;
                            points[0].pos.z = z;
                            points[0].time = 120;
                            component = object->object.transform.m[0][2];
                            coord = object->object.transform.t[0];
                            points[1].pos.x = coord - (component * 100);
                            coord = object->object.transform.t[1];
                            points[1].pos.y = coord - 204800;
                            component = object->object.transform.m[2][2];
                            coord = object->object.transform.t[2];
                            points[1].pos.z = coord - (component * 100);
                            points[1].time = 0;
                            follow_camera_start_path(camera, points);
                            camera->range = 1024000;
                            object->timer = 0;
                            object->object.state = 0;
                        }
                        src = audio_find_voice();
                        const RESOURCE *sound_resource = base->resource;
                        table = sound_resource->sound_bank;
                        audio_play_at_point(src, table, 0, base->pos.v);
                        return 0;
                    }
                }
            }
            state = (sint8)object->object.state;
        collision_state:
            if (state < 4)
            {
                kind = other->kind;
                if (kind == 7)
                {
                    uint32 damage = other->health;
                    if (object_apply_damage(base, damage) != 0)
                    {
                        object->object.state = 4;
                        blimp_attach_smoke(base, 0x8000);
                        blimp_attach_smoke(base, 0x8001);
                    }
                }
                else if (kind != 3)
                {
                    uint32 nx;
                    uint32 ny;
                    uint32 nz;
                    uint32 vx;
                    uint32 vy;
                    uint32 vz;
                    sint32 dot;
                    sint32 impact;
                    sint32 product;
                    uint32 voice;
                    const SOUND_BANK *table;
                    col_resolve_contact(base, event->contact);
                    resolved = &event->contact->result;
                    nx = resolved->world_n.vx;
                    vx = object->velocity.v[0];
                    ny = resolved->world_n.vy;
                    vy = object->velocity.v[1];
                    nz = resolved->world_n.vz;
                    vz = object->velocity.v[2];
                    dot = vx * nx + vy * ny + vz * nz;
                    impact = dot / 2048;
                    if (impact >= 0)
                        return 0;
                    product = impact * nx;
                    object->velocity.v[0] = vx - (product / 4096);
                    ny = resolved->world_n.vy;
                    product = impact * ny;
                    vy = object->velocity.v[1];
                    object->velocity.v[1] = vy - (product / 4096);
                    nz = resolved->world_n.vz;
                    product = impact * nz;
                    vz = object->velocity.v[2];
                    object->velocity.v[2] = vz - (product / 4096);
                    voice = audio_find_voice();
                    table = audio_playback.main_bank;
                    audio_play_at_point(voice, table, 7, base->pos.v);
                }
            }
            else if (state < 5)
            {
                kind = other->kind;
                if (kind == 0 && (object->object.flags & 0x8000) == 0)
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
            RESOURCE *asset;
            const SOUND_BANK *table;
            object->object.flags = 132;
            bounds = level_area_find(0);
            object->bounds = &bounds->rect;
            voice = audio_find_voice();
            asset = object->object.resource;
            object->object.voice = voice;
            table = asset->sound_bank;
            audio_start_voice((sint8)voice, table, 4, 0, voice << 24);
        }
            return 0;
        case 4:
        {
            sint32 voice;
            navigation_release_path(&object->navigation);
            voice = object->object.voice;
            /* the stop result and its input v0 carrier are unobserved */
            audio_stop_voice(voice, 0);
        }
            return 0;
        default:
            return 0;
    }
}

const OBJECT_FACTORY casnocty_blimp_1_factory = {&blimp_type, NULL};
const OBJECT_HANDLER casnocty_blimp_1_handler = {blimp_callback};
static const OBJECT_HANDLER blimp_rider_handler = {blimp_rider_callback};
static const OBJECT_HANDLER blimp_smoke_handler = {blimp_smoke_callback};
