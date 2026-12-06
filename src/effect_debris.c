#include "game.h"
#include "effect_debris.h"
#include "vehicle.h"

static void advance_debris_pos(OBJECT *object)
{
    uint32 x, y, z, velocity_x, velocity_y, velocity_z;
    x = object->transform.t[0];
    velocity_x = object->debris.velocity.v[0];
    object->transform.t[0] = x + velocity_x;
    y = object->transform.t[1];
    velocity_y = object->debris.velocity.v[1];
    z = object->transform.t[2];
    object->transform.t[1] = y + velocity_y;
    velocity_z = object->debris.velocity.v[2];
    object->transform.t[2] = z + velocity_z;
}

static sint32 debris_contact_proj(OBJECT *object, const COLLISION_RESULT *resolved, uint32 *velocity_x_ret, sint32 *n_x_ret)
{
    sint32 n_x, n_y, n_z;
    uint32 velocity_x;
    uint32 velocity_y;
    uint32 velocity_z;
    sint32 product;
    n_x = resolved->world_n.vx;
    velocity_x = object->debris.velocity.v[0];
    n_y = resolved->world_n.vy;
    velocity_y = object->debris.velocity.v[1];
    n_z = resolved->world_n.vz;
    velocity_z = object->debris.velocity.v[2];
    product = velocity_x * n_x + velocity_y * n_y + velocity_z * n_z;
    *velocity_x_ret = velocity_x;
    if (n_x_ret != NULL)
        *n_x_ret = n_x;
    return product / 2048;
}

static uint32 bounce_debris_from_ground(OBJECT *object, uint32 height)
{
    uint32 velocity;
    uint32 count;
    sint32 negative_velocity;
    sint32 rebound;
    velocity = object->debris.velocity.v[1];
    count = object->debris.bounces;
    object->transform.t[1] = height;
    negative_velocity = 0 - velocity;
    rebound = negative_velocity / 2;
    count -= 1;
    object->debris.bounces = count;
    object->debris.velocity.v[1] = rebound;
    if ((count & 0xFF) != 0)
        return 0;
    return 0xFFFFFFFF;
}

static void reset_debris_bounce_count(OBJECT *object)
{
    sint32 extent = object->extent;
    object->debris.bounces = extent < 0x2800 ? 3 : extent < 0x7800 ? 2 : 1;
}

static uint32 debris_billboard_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *object = base;
    COLLISION_RESULT *resolved;
    uint32 x;
    uint32 z;
    uint32 velocity;
    uint32 height;
    uint32 velocity_x;
    sint32 product;
    sint32 proj, n_x, n_y, n_z, correction;
    FUNCTION_MARKER(0x8003E8A0, "SLUS_005.10");
    if (mode == 0)
    {
        advance_debris_pos(object);
        x = object->transform.t[0];
        velocity = object->debris.velocity.v[1];
        z = object->transform.t[2];
        object->debris.velocity.v[1] = velocity + 90;
        height = terrain_height_at(x, z);
        if ((sint32)height < object->transform.t[1])
        {
            uint32 result = bounce_debris_from_ground(object, height);
            if ((sint32)result < 0)
                object_remove_registered(base);
            return result;
        }
        return 0;
    }
    if (mode == 1)
    {
        base->debris.active = 1;
        reset_debris_bounce_count(object);
        return 0;
    }
    if (mode != 3)
        return 0;
    col_resolve_contact(base, event->contact);
    resolved = &event->contact->result;
    proj = debris_contact_proj(object, resolved, &velocity_x, &n_x);
    if (proj < 0)
    {
        product = (uint32)proj * n_x;
        correction = product / 4096;
        object->debris.velocity.v[0] = velocity_x - correction;
        n_y = resolved->world_n.vy;
        product = (uint32)proj * n_y;
        correction = product / 4096;
        velocity = object->debris.velocity.v[1];
        object->debris.velocity.v[1] = velocity - correction;
        n_z = resolved->world_n.vz;
        product = (uint32)proj * n_z;
        correction = product / 4096;
        velocity = object->debris.velocity.v[2];
        object->debris.velocity.v[2] = velocity - correction;
    }
    reset_debris_bounce_count(object);
    return 0;
}

static uint32 debris_step(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    OBJECT *object = base;
    COLLISION_RESULT *resolved;
    VECTOR3 impulse;
    sint32 angle_x;
    sint32 angle_y;
    sint32 angle_z;
    sint32 proj;
    sint32 kind;
    sint32 n;
    sint32 correction;
    uint32 velocity;
    uint32 velocity_x;
    sint32 height;
    sint32 product;
    OBJECT *other;
    if (mode == 1)
    {
        base->debris.active = 1;
        return 0;
    }
    if (mode == 0)
    {
        advance_debris_pos(object);
        angle_x = object->debris.spin.x;
        angle_y = object->debris.spin.y;
        angle_z = object->debris.spin.z;
        matrix_rotate_axes(&base->transform.sdk, angle_x, angle_y, angle_z);
        velocity = object->debris.velocity.v[1] + 90u;
        object->debris.velocity.v[1] = velocity;
        if ((sint32)velocity <= 0)
            return 0;
        height = object_ground_height(base, base->transform.t, NULL, NULL);
        if (height < object->transform.t[1])
            return bounce_debris_from_ground(object, height);
        return 0;
    }
    if (mode != 3)
        return 0;
    other = event->contact->object;
    if (other->kind != 2)
        return 0;
    col_resolve_contact(base, event->contact);
    resolved = &event->contact->result;
    proj = debris_contact_proj(object, resolved, &velocity_x, NULL);
    if (proj >= 0)
        return 0;
    impulse.v[0] = velocity_x << 7;
    impulse.v[1] = (uint32)object->debris.velocity.v[1] << 7;
    impulse.v[2] = (uint32)object->debris.velocity.v[2] << 7;
    object_apply_force(&((VEHICLE *)other)->rigid, impulse.v, base->transform.t);
    kind = other->id;
    if (kind < 0)
        input_rumble_set_decay(~(uint32)kind, 255, 2, 128);
    n = resolved->world_n.vx;
    product = (uint32)proj * n;
    correction = product / 4096;
    velocity = object->debris.velocity.v[0];
    object->debris.velocity.v[0] = velocity - correction;
    n = resolved->world_n.vy;
    product = (uint32)proj * n;
    correction = product / 4096;
    velocity = object->debris.velocity.v[1];
    object->debris.velocity.v[1] = velocity - correction;
    n = resolved->world_n.vz;
    product = (uint32)proj * n;
    correction = product / 4096;
    velocity = object->debris.velocity.v[2];
    object->debris.velocity.v[2] = velocity - correction;
    return 0;
}

static uint32 debris_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    uint32 result;
    FUNCTION_MARKER(0x8003EAB0, "SLUS_005.10");
    result = debris_step(base, mode, event);
    if ((sint32)result < 0)
        object_remove_registered(base);
    return result;
}

static uint32 pickup_debris_callback(OBJECT *base, uint32 mode, const OBJECT_EVENT *event)
{
    static const sint8 respawn_kind[18] = {2, -1, -1, -1, -1, -1, -1, 6, -1, -1, 9, -1, -1, 8, -1, -1, -1, 4};
    OBJECT_MATRIX matrix;
    RESOURCE *asset;
    OBJECT *spawned;
    uint32 result, ammo, idx;
    sint32 kind;
    FUNCTION_MARKER(0x8003CB64, "SLUS_005.10");
    result = debris_step(base, mode, event);
    if ((sint32)result >= 0)
        return result;
    matrix = base->transform;
    asset = base->resource;
    ammo = base->health;
    idx = base->template_idx;
    object_remove_registered(base);
    if (asset == resource_library[15u])
    {
        if (idx >= 18)
            return result;
        kind = respawn_kind[idx];
        if (kind < 0)
            return result;
    }
    else
        kind = 14;
    asset = level_objects.pickup_resource;
    spawned = object_create_factory(&main_pu_weapon_upgrade_factory, asset, kind, 0);
    spawned->health = ammo;
    spawned->transform = matrix;
    spawned->pos.x = matrix.t[0];
    spawned->pos.y = matrix.t[1];
    spawned->pos.z = matrix.t[2];
    spawned->phase = random_next();
    spawned->handler = &main_pu_weapon_upgrade_handler;
    object_activate(spawned);
    object_prepare_lod(spawned);
    object_schedule(spawned, 600);
    return result;
}

const OBJECT_TYPE debris_type = {sizeof(OBJECT), NULL};
const OBJECT_HANDLER debris_billboard_handler = {debris_billboard_callback};
const OBJECT_HANDLER debris_handler = {debris_callback};

const OBJECT_HANDLER weapon_pickup_handler = {pickup_debris_callback};

static const OBJECT_FACTORY detached_debris_factory = {&debris_type, NULL};

OBJECT *object_detach_to_debris(OBJECT *object)
{
    OBJECT *parent, *child;
    uint32 flags;
    sint32 component;
    uint32 random;
    uint32 x;
    uint32 y;
    uint32 z;
    const MATRIX *matrix;
    MATRIX *parent_matrix, *object_matrix;
    FUNCTION_MARKER(0x8003FF28, "SLUS_005.10");
    XASSERT(object != NULL && (object->type == &object_base_type || object->type == &weapon_type || object->type == &vehicle_wheel_type || object->type == &debris_type));
    if (object == NULL || (object->type != &object_base_type && object->type != &weapon_type && object->type != &vehicle_wheel_type && object->type != &debris_type))
        game_fatal("Unsupported detached part type");
    parent = object_parent(object);
    XASSERT(parent != NULL);
    if (parent == NULL)
        game_fatal("Cannot detach a root part");
    matrix = object_world_matrix(parent);
    object_deactivate(object);
    parent_matrix = (MATRIX *)matrix;
    object_matrix = &object->transform.sdk;
    CompMatrixLV(parent_matrix, object_matrix, object_matrix);
    object_detach(object);
    flags = object->flags;
    object->kind = 1;
    object->handler = &debris_handler;
    object->flags = (flags | 0x80) & 0xFFFFBFFF;
    object->factory = &detached_debris_factory;
    object->debris.active = 1;
    child = object->child;
    if (child != 0)
        child->back = object;
    component = (uint32)object->pos.x << 9;
    object->debris.velocity.v[0] = component >> 12;
    component = (uint32)object->pos.y << 9;
    object->debris.velocity.v[1] = component >> 12;
    component = (uint32)object->pos.z << 9;
    object->debris.velocity.v[2] = component >> 12;
    random = random_next();
    object->debris.spin.x = random & 0xFF;
    random = random_next();
    object->debris.spin.y = random & 0xFF;
    random = random_next();
    object->debris.spin.z = random & 0xFF;
    x = object->transform.t[0];
    y = object->transform.t[1];
    z = object->transform.t[2];
    object->pos.x = x;
    object->pos.y = y;
    object->pos.z = z;
    object->debris.bounces = 2;
    matrix_rotate_long(matrix, object->debris.velocity.v, object->debris.velocity.v);
    object_activate(object);
    return object;
}
