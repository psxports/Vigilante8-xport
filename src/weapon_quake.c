#include <string.h>

#include "game.h"
#include "weapon.h"

/* buffers retain signed packed-height deltas for exact restoration */
typedef struct QUAKE_EFFECT
{
    OBJECT object;
    VEHICLE *owner;
    uint32 tick;
    sint16 cur[32][32], prev[32][32];
    uint8 radial[32][32];
} QUAKE_EFFECT;

static const OBJECT_TYPE quake_type = {sizeof(QUAKE_EFFECT), NULL};
static const OBJECT_TYPE quake_impact_type = {sizeof(OWNED_PROJECTILE), NULL};

static uint32 quake_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event)
{
    const COLLISION_BOUNDS *created_bounds;
    QUAKE_EFFECT *quake = (QUAKE_EFFECT *)object;
    VEHICLE *owner;
    VEHICLE_WHEEL *wheel0, *wheel1;
    RESOURCE *asset;
    SOUND_BANK *table;
    OWNED_PROJECTILE *impact;
    OBJECT *created, *child;
    uint32 val, voice;
    uint32 owner_kind, pos_x, pos_y, pos_z, row, column, grid_x, grid_z;
    uint16 *page;
    uint32 wave;
    sint32 mag;
    uint32 trig_phase;
    uint32 packed;
    uint32 angular;
    sint32 phase, base_x, base_z, front, radial, delta, weight, product, c, height, prev, cur, difference;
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
    phase = quake->tick;
    owner = quake->owner;
    if (phase < 60)
    {
        val = owner->controls.throttle_limit;
        owner->controls.throttle = -(val * 2);
    }
    wheel1 = (VEHICLE_WHEEL *)owner->nodes[VEHICLE_NODE_WHEEL_1];
    if (wheel1 != 0)
    {
        wheel0 = (VEHICLE_WHEEL *)owner->nodes[VEHICLE_NODE_WHEEL_0];
        if (wheel0 != 0)
        {
            phase = quake->tick;
            if (phase < 15 || phase - 30u < 15)
            {
                val = wheel0->rest_y;
                val += 768;
                wheel0->rest_y = val;
                wheel1->rest_y = val;
            }
            else if (phase < 30 || phase - 45u < 15)
            {
                val = wheel0->rest_y;
                val -= 768;
                wheel0->rest_y = val;
                wheel1->rest_y = val;
            }
        }
    }
    phase = quake->tick;
    if (phase == 30 || phase == 60)
    {
        voice = audio_find_voice();
        asset = object->resource;
        table = asset->sound_bank;
        (void)audio_start_voice_at_point(voice, table, 2, object->pos.v);
    }
    if (quake->tick == 0)
    {
        asset = object->resource;
        created = object_create_hierarchy(asset, 51, &quake_impact_type, 8);
        impact = (OWNED_PROJECTILE *)created;
        owner_kind = (uint16)object->id;
        created_bounds = &((const COLLISION_BOX *)created->shape.recs)->bounds;
        created->kind = 7;
        created->flags = 0x01800004;
        created->id = owner_kind;
        val = created_bounds->upper.x;
        created->extent = val;
        pos_x = object->pos.x;
        pos_y = object->pos.y;
        pos_z = object->pos.z;
        created->pos.x = pos_x;
        created->pos.y = pos_y;
        created->pos.z = pos_z;
        child = created->child;
        created->handler = &effect_ground_handler;
        created->health = 15;
        child->handler = &object_forward_parent_handler;
        object_ref_set(&impact->owner, created, &owner->rigid.object);
        (void)object_activate(created);
        voice = audio_find_voice();
        asset = object->resource;
        table = asset->sound_bank;
        (void)audio_play_at_point(voice, table, 1, object->pos.v);
    }
    if (event != NULL && event->val.scalar != 0)
    {
        phase = quake->tick;
        if (phase >= 60)
        {
            base_x = object->pos.x / 65536 - 16;
            base_z = object->pos.z / 65536 - 16;
            front = (phase - 60) / 2 + 48;
            for (row = 0; row < 32; ++row)
            {
                grid_x = base_x + row;
                for (column = 0; column < 32; ++column)
                {
                    radial = quake->radial[row][column];
                    delta = 128 - radial;
                    weight = delta * delta;
                    wave = (uint32)(radial - front) << 7;
                    mag = (sint32)wave < 0 ? -wave : wave;
                    if (mag < 4096)
                    {
                        trig_phase = wave & 0xFFF;
                        product = (sint16)rsin(trig_phase) * weight;
                        c = (sint16)rcos(trig_phase);
                        height = product / 1048576;
                        angular = 0 - c / 512;
                        packed = height | (angular << 11);
                    }
                    else
                    {
                        packed = 0;
                    }
                    prev = quake->prev[row][column];
                    quake->cur[row][column] = packed;
                    cur = (sint16)packed;
                    difference = cur - prev;
                    if (difference != 0)
                    {
                        grid_z = base_z + column;
                        page = terrain_height_cell(grid_x, grid_z);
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
        grid_x = base_x + row;
        for (column = 0; column < 32; ++column)
        {
            prev = quake->prev[row][column];
            if (prev != 0)
            {
                grid_z = base_z + column;
                page = terrain_height_cell(grid_x, grid_z);
                val = *page;
                *page = val - prev;
            }
        }
    }
    (void)object_remove_registered(object);
    val = game_flow.special_effect_count;
    game_flow.special_effect_count = val - 1;
    return 0xFFFFFFFF;
}

static const OBJECT_HANDLER quake_handler = {quake_callback};

static uint32 weapon_quake_callback(OBJECT *weapon, uint32 mode, const OBJECT_EVENT *event)
{
    VEHICLE *owner;
    QUAKE_EFFECT *effect;
    uint32 advance, voice;
    sint32 distance;
    FUNCTION_MARKER(0x80036910, "SLUS_005.10");
    switch (mode)
    {
        case 0:
            advance = event == NULL || (event->val_kind == OBJECT_EVENT_OBJECT ? event->val.object == NULL : event->val.scalar <= 0x80000000u);
            weapon_update_mount(weapon, advance);
            return 0;
        case 1:
            weapon->ammo = 3;
            weapon->state = 6;
            return 0;
        case 11:
            owner = (VEHICLE *)event->val.object;
            if ((owner->rigid.object.flags & 0x200000) == 0)
            {
                voice = audio_find_voice();
                audio_start_effect(voice, audio_playback.main_bank, 21);
                return 180;
            }
            effect = (QUAKE_EFFECT *)object_allocate(&quake_type);
            effect->owner = owner;
            effect->object.id = owner->rigid.object.id;
            effect->object.handler = &quake_handler;
            effect->object.resource = weapon->resource;
            effect->object.pos = owner->rigid.object.pos;
            effect->object.flags = 160;
            object_activate(&effect->object);
            voice = audio_find_voice();
            audio_start_effect(voice, weapon->resource->sound_bank, 0);
            --weapon->ammo;
            ++game_flow.special_effect_count;
            if (weapon->ammo == 0)
                vehicle_remove_equipped_weapon(weapon);
            return 180;
        case 12:
            owner = (VEHICLE *)event->val.object;
            if (game_flow.special_effect_count != 0 || owner->rigid.angular_velocity.v[0] >= 1525 || (owner->rigid.object.flags & 0x200000) == 0)
                return 0;
            distance = vector_distance(&owner->rigid.object.pos, &owner->target.object->pos);
            return distance <= 0xC7FFF;
        case 13:
            return 6;
        case 14:
            return 0x801F;
        default:
            return 0;
    }
}

const OBJECT_HANDLER weapon_special_3_handler = {weapon_quake_callback};
