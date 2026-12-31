#include <string.h>

#include "game.h"
#include "weapon.h"

const OBJECT_TYPE quake_type = {sizeof(QUAKE_EFFECT), NULL};
const OBJECT_TYPE quake_impact_type = {sizeof(OWNED_PROJECTILE), NULL};

static sint32 quake_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    const COLLISION_BOUNDS *created_bounds;
    QUAKE_EFFECT *quake = (QUAKE_EFFECT *)object;
    VEHICLE *owner;
    VEHICLE_WHEEL *wheel0, *wheel1;
    OWNED_PROJECTILE *impact;
    OBJECT *created, *child;
    uint32 val, voice;
    uint32 owner_kind, row, column;
    uint16 *page;
    uint32 wave;
    uint32 trig_phase;
    uint32 packed;
    sint32 base_x, base_z, front, radial, delta, prev, difference;
    sint32 row_delta, column_delta;
    FUNCTION_MARKER(0x800363E0, "SLUS_005.10");
    if (mode == 1)
    {
        for (row = 0; row < 32; ++row)
        {
            row_delta = row;
            row_delta -= 16;
            for (column = 0; column < 32; ++column)
            {
                column_delta = column;
                column_delta -= 16;
                val = (row_delta * row_delta + column_delta * column_delta) * 64;
                val = SquareRoot0(val);
                quake->radial[row][column] = val;
            }
        }
        return 0;
    }
    if (mode != 0)
        return 0;
    owner = (VEHICLE *)quake->owner.object;
    if (owner != NULL)
    {
        if ((sint32)quake->tick < 60)
        {
            owner->controls.throttle = -(owner->controls.throttle_limit * 2);
        }
        wheel1 = (VEHICLE_WHEEL *)owner->nodes[VEHICLE_NODE_WHEEL_1];
        if (wheel1 != 0)
        {
            wheel0 = (VEHICLE_WHEEL *)owner->nodes[VEHICLE_NODE_WHEEL_0];
            if (wheel0 != 0)
            {
                if ((sint32)quake->tick < 15 || (sint32)quake->tick - 30u < 15)
                {
                    val = wheel0->rest_y;
                    val += 768;
                    wheel0->rest_y = val;
                    wheel1->rest_y = val;
                }
                else if ((sint32)quake->tick < 30 || (sint32)quake->tick - 45u < 15)
                {
                    val = wheel0->rest_y;
                    val -= 768;
                    wheel0->rest_y = val;
                    wheel1->rest_y = val;
                }
            }
        }
    }
    if ((sint32)quake->tick == 30 || (sint32)quake->tick == 60)
    {
        voice = audio_find_voice();
        audio_start_voice_at_point(voice, object->res->sound_bank, 2, object->pos.v);
    }
    if (quake->tick == 0)
    {
        created = object_create_hierarchy(object->res, 51, &quake_impact_type, 8);
        impact = (OWNED_PROJECTILE *)created;
        owner_kind = (uint16)object->id;
        created_bounds = &((const COLLISION_BOX *)created->shape.recs)->bounds;
        created->kind = 7;
        created->flags = 0x01800004;
        created->id = owner_kind;
        created->extent = created_bounds->upper.x;
        created->pos = object->pos;
        child = created->child;
        created->handler = &effect_ground_handler;
        created->counter = 15;
        child->handler = &object_forward_parent_handler;
        object_ref_set(&impact->owner, created, owner != NULL ? &owner->rigid.object : NULL);
#if USE_NET
        object_inherit_credit(created, object);
#endif
        object_activate(created);
        voice = audio_find_voice();
        audio_play_at_point(voice, object->res->sound_bank, 1, object->pos.v);
    }
    if (event != NULL && event->val.scalar != 0)
    {
        if ((sint32)quake->tick >= 60)
        {
            base_x = object->pos.x / 65536 - 16;
            base_z = object->pos.z / 65536 - 16;
            front = ((sint32)quake->tick - 60) / 2 + 48;
            for (row = 0; row < 32; ++row)
            {
                for (column = 0; column < 32; ++column)
                {
                    radial = quake->radial[row][column];
                    delta = 128 - radial;
                    wave = (uint32)(radial - front) << 7;
                    if ((sint32)((sint32)wave < 0 ? (0 - wave) : wave) < 4096)
                    {
                        trig_phase = wave & 0xFFF;
                        packed = (sint16)rsin(trig_phase) * (delta * delta) / 1048576 | (uint32) - ((sint32)((sint16)rcos(trig_phase)) / 512) << 11;
                    }
                    else
                    {
                        packed = 0;
                    }
                    prev = quake->prev[row][column];
                    quake->cur[row][column] = packed;
                    difference = ((sint16)packed) - prev;
                    if (difference != 0)
                    {
                        page = terrain_height_cell(base_x + row, base_z + column);
                        val = *page;
                        *page = val + difference;
                    }
                }
            }
            memcpy(quake->prev, quake->cur, sizeof(quake->prev));
        }
    }
    val = quake->tick + 1;
    quake->tick = val;
    if (val != 317)
        return 0;
    base_x = object->pos.x / 65536 - 16;
    base_z = object->pos.z / 65536 - 16;
    for (row = 0; row < 32; ++row)
    {
        for (column = 0; column < 32; ++column)
        {
            prev = quake->prev[row][column];
            if (prev != 0)
            {
                page = terrain_height_cell(base_x + row, base_z + column);
                val = *page;
                *page = val - prev;
            }
        }
    }
    object_remove_registered(object);
    game_flow.special_effect_count -= 1;
    return -1;
}

const OBJECT_HANDLER quake_handler = {quake_callback};

static sint32 weapon_quake_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    QUAKE_EFFECT *effect;
    uint32 voice;
    FUNCTION_MARKER(0x80036910, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            weapon_update_mount(weapon, (uint32)(event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000)));
            return 0;
        case 1:
            weapon->counter = 3;
            weapon->state = 6;
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            if ((owner->rigid.object.flags & 0x200000) == 0)
            {
                voice = audio_find_voice();
                audio_vehicle_effect(owner, voice, audio_playback.main_bank, 21);
                return 180;
            }
            effect = (QUAKE_EFFECT *)object_allocate(&quake_type);
            object_ref_set(&effect->owner, &effect->object, &owner->rigid.object);
#if USE_NET
            object_inherit_credit(&effect->object, &owner->rigid.object);
#endif
            effect->object.id = owner->rigid.object.id;
            effect->object.handler = &quake_handler;
            effect->object.res = weapon->res;
            effect->object.pos = owner->rigid.object.pos;
            effect->object.flags = 160;
            object_activate(&effect->object);
            voice = audio_find_voice();
            audio_vehicle_effect(owner, voice, weapon->res->sound_bank, 0);
            --weapon->counter;
            ++game_flow.special_effect_count;
            if (weapon->counter == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0 || owner->rigid.angular_vel.x >= 1525 || (owner->rigid.object.flags & 0x200000) == 0)
                return 0;
            return (sint32)vector_distance(&owner->rigid.object.pos, &owner->target.object->pos) <= 0xC7FFF;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_3_handler = {weapon_quake_callback};
