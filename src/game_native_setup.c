#include "batch.h"
#include "game_diagnostics.h"
#include "psx.h"
#include <stdio.h>
#include <stdlib.h>
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);
void sub_800290D8(void);
uint32 sub_8001D370(void);
void sub_80041FD4(void);
void sub_800206F0(uint32 list);
void sub_80021460(void);
void sub_80029750(void);
void sub_80022CD0(uint32 object, uint32 light, uint32 ordering);

void sub_800290B4(void)
{
    uint32 restored_ra, restored_sp;
    FUNCTION_MARKER(0x800290B4, "SLUS_005.10");
    /* The sole original caller is 21600 under the fixed startup frame chain */
    w_u32(0x1F8003F0, 0x80021610);
    w_u32(0x1F8003F4, 0x801FFED0);
    sub_800290D8();
    restored_ra = r_u32(0x1F8003F0);
    restored_sp = r_u32(0x1F8003F4);
    if (restored_ra != 0x80021610 || restored_sp != 0x801FFED0)
    {
        V8_DEBUG_FPRINTF(stderr, "Unresolved terrain return RA=%08X SP=%08X\n", restored_ra, restored_sp);
        abort();
    }
}

void sub_800215D0(void)
{
    FUNCTION_MARKER(0x800215D0, "SLUS_005.10");
    sub_800206F0(0x80065A18);
    sub_80021460();
}

void sub_80021600(void)
{
    uint32 object, callback;
    FUNCTION_MARKER(0x80021600, "SLUS_005.10");
    sub_800290B4();
    (void)sub_8001D370();
    sub_80041FD4();
    sub_800215D0();
    sub_80029750();
    object = r_u32(0x800659FC);
    callback = r_u32(0x80065A34);
    (void)v8_native_terrain_call3(callback, object, 16, 0);
    object = r_u32(0x80065ADC);
    if (object != 0)
        sub_80022CD0(object, 0x80065AB0, r_u32(0x80065910) + 0xFFC);
}

uint32 sub_80021394(uint32 time)
{
    uint32 node, object, next, previous, tail, callback;
    FUNCTION_MARKER(0x80021394, "SLUS_005.10");
    while (r_u32(0x80065AC8) != 0x80065AC0)
    {
        node = r_u32(0x80065AC0);
        if (time < r_u32(node + 12))
            return 1;
        object = r_u32(node + 8);
        w_u32(object, r_u32(object) & ~1);
        previous = r_u32(node + 4);
        next = r_u32(node);
        w_u32(next + 4, previous);
        w_u32(previous, next);
        tail = r_u32(0x80065A78);
        w_u32(0x80065A78, node);
        w_u32(tail, node);
        w_u32(node + 4, tail);
        w_u32(node, 0x80065A74);
        w_u32(node + 8, 0);
        callback = r_u32(object + 100);
        if (callback != 0)
            (void)v8_native_terrain_call3(callback, object, 2, 0);
    }
    return 0x80065AC0;
}

uint32 v8_native_1BE5C(uint32 model, const MATRIX *matrix, uint32 ordering_table);

void sub_80022CD0(uint32 object, uint32 light, uint32 ordering)
{
    uint32 index;
    FUNCTION_MARKER(0x80022CD0u, "SLUS_005.10");
    for (index = 0u; index < 5u; ++index)
        xport_gte_write_control(index, r_u32(0x8006F680u + index * 4u));
    xport_gte_write_data(0u, r_u32(light));
    xport_gte_write_data(1u, r_u32(light + 4u));
    xport_gte_execute(0x00486012u);
    for (index = 0u; index < 3u; ++index)
        w_u32(0x8005E958u + index * 4u, xport_gte_read_data(25u + index) << 6u);
    (void)v8_native_1BE5C(r_u32(object + 48u), (const MATRIX *)psx_addr(0x8005E944u, sizeof(MATRIX)), ordering);
}

uint32 sub_8001DB54(uint32 position, uint32 bound);
uint32 render_object(uint32 object);

void sub_800206F0(uint32 list)
{
    uint32 node, next;
    FUNCTION_MARKER(0x800206F0, "SLUS_005.10");
    node = r_u32(list);
    next = r_u32(node);
    while (next != 0)
    {
        (void)render_object(r_u32(node + 8));
        node = next;
        next = r_u32(next);
    }
}

void sub_800209CC(uint32 node, sint32 min_x, sint32 max_x, sint32 min_z, sint32 max_z)
{
    uint32 kind = r_u32(node);
    sint32 split;
    FUNCTION_MARKER(0x800209CC, "SLUS_005.10");
    if (kind == 0)
    {
        sub_800206F0(node + 4);
    }
    else if (kind == 1 || kind == 2)
    {
        split = r_s32(node + 4);
        if ((kind == 1 ? min_x : min_z) < split)
            sub_800209CC(r_u32(node + 8), min_x, max_x, min_z, max_z);
        if (split < (kind == 1 ? max_x : max_z))
            sub_800209CC(r_u32(node + 12), min_x, max_x, min_z, max_z);
    }
}

static SVECTOR *rotate_short_direction_result(SVECTOR *destination)
{
    sint16 x, y, z;
    xport_gte_execute(0x486012);
    x = (sint16)xport_gte_read_data(9);
    y = (sint16)xport_gte_read_data(10);
    z = (sint16)xport_gte_read_data(11);
    destination->vx = x;
    destination->vy = y;
    destination->vz = z;
    return destination;
}

static SVECTOR *sub_8004316C(const SVECTOR *source, SVECTOR *destination)
{
    FUNCTION_MARKER(0x8004316C, "SLUS_005.10");
    xport_gte_write_data(0, (uint16)source->vx | ((uint32)(uint16)source->vy << 16));
    xport_gte_write_data(1, (uint16)source->vz);
    return rotate_short_direction_result(destination);
}

SVECTOR *v8_native_4316C(uint32 source, SVECTOR *destination)
{
    FUNCTION_MARKER(0x8004316C, "SLUS_005.10");
    xport_gte_write_data(0, r_u32(source));
    xport_gte_write_data(1, r_u32(source + 4));
    return rotate_short_direction_result(destination);
}

void sub_80021460(void)
{
    SVECTOR left, right;
    uint32 width = r_u32(0x800659DC), distance = r_u16(0x800659D8);
    sint32 minimum, maximum;
    uint32 base_x, base_z, min_x, max_x, min_z, max_z, root;
    FUNCTION_MARKER(0x80021460, "SLUS_005.10");
    left.vx = (sint16)((sint32)(0 - width) / 2);
    left.vy = 0;
    left.vz = (sint16)distance;
    right.vx = (sint16)((sint32)width / 2);
    right.vy = 0;
    right.vz = (sint16)distance;
    (void)VectorNormalSS(&left, &left);
    (void)VectorNormalSS(&right, &right);
    SetRotMatrix(psx_addr(0x8006F6E0, 20));
    (void)sub_8004316C(&left, &left);
    (void)sub_8004316C(&right, &right);
    root = r_u32(0x80065A00);
    base_x = r_u32(0x8006F6F4);
    minimum = left.vx < right.vx ? left.vx : right.vx;
    maximum = left.vx > right.vx ? left.vx : right.vx;
    min_x = base_x + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    max_x = base_x + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    base_z = r_u32(0x8006F6FC);
    minimum = left.vz < right.vz ? left.vz : right.vz;
    maximum = left.vz > right.vz ? left.vz : right.vz;
    min_z = base_z + ((uint32)(minimum < 0 ? minimum : 0) << 10);
    max_z = base_z + ((uint32)(maximum > 0 ? maximum : 0) << 10);
    sub_800209CC(root, (sint32)min_x, (sint32)max_x, (sint32)min_z, (sint32)max_z);
}

static sint32 scene_divide_product(uint32 first, uint32 second, sint32 divisor)
{
    sint32 product = (sint32)(first * second);
    if (divisor == 0)
        return product < 0 ? 1 : -1;
    return (sint32)((sint64)product / divisor);
}

static void scene_background_link(uint32 primitive)
{
    uint32 ordering = r_u32(0x80065910u) + 0x3FFCu, head = r_u32(ordering);
    w_u32(ordering, primitive & 0xFFFFFFu);
    w_u32(primitive, ((uint32)r_u8(primitive + 3u) << 24) | head);
}

void sub_80029750(void)
{
    const uint32 matrix = 0x801FFE78, inverse = 0x801FFE98;
    uint32 index, horizon, backdrop, i, first_word, second_word, third_word;
    uint32 yaw_word, pitch_word, width, height;
    sint32 yaw, pitch, angle, x0, x1, y0, y1;
    sint32 center_x, center_y, direction_x, direction_z, first, second;
    FUNCTION_MARKER(0x80029750, "SLUS_005.10");
    index = r_u32(0x80065308);
    for (i = 0; i < 6; i += 3)
    {
        first_word = r_u32(0x8006F740 + i * 4);
        second_word = r_u32(0x8006F744 + i * 4);
        third_word = r_u32(0x8006F748 + i * 4);
        w_u32(matrix + i * 4, first_word);
        w_u32(matrix + i * 4 + 4, second_word);
        w_u32(matrix + i * 4 + 8, third_word);
    }
    first_word = r_u32(0x8006F758);
    second_word = r_u32(0x8006F75C);
    w_u32(matrix + 24, first_word);
    w_u32(matrix + 28, second_word);
    horizon = 0x800910C0 + index * 48;
    backdrop = 0x80091020 + index * 80;
    yaw = sub_80016C88(matrix);
    (void)RotMatrixY(-yaw, (MATRIX *)psx_addr(matrix, 32));
    angle = sub_80016C54(matrix);
    pitch_word = angle;
    if ((angle < 0 ? -angle : angle) > 1024)
        pitch_word = 2048 - pitch_word;
    pitch = -(sint32)(sint16)pitch_word;
    (void)RotMatrixX(pitch, (MATRIX *)psx_addr(matrix, 32));
    yaw_word = ((uint32)yaw & 0xFFF) * 5;
    w_u32(matrix + 20, yaw_word & 0xFFF);
    w_u32(matrix + 24, pitch * 5);
    w_u32(matrix + 28, -3328);
    (void)sub_80016DFC(matrix, inverse);
    sub_80043974(inverse);
    for (i = 0; i < 6; ++i)
        xport_gte_write_data(i, r_u32(0x8005E9B4 + i * 4));
    xport_gte_execute(0x280030);
    scene_background_link(backdrop);
    w_u32(backdrop + 8, xport_gte_read_data(12));
    w_u32(backdrop + 16, xport_gte_read_data(13));
    w_u32(backdrop + 56, xport_gte_read_data(14));
    w_u32(backdrop + 48, xport_gte_read_data(13));
    for (i = 0; i < 6; ++i)
        xport_gte_write_data(i, r_u32(0x8005E9CC + i * 4));
    xport_gte_execute(0x280030);
    scene_background_link(backdrop + 40);
    w_u32(backdrop + 24, xport_gte_read_data(12));
    w_u32(backdrop + 32, xport_gte_read_data(13));
    w_u32(backdrop + 72, xport_gte_read_data(14));
    w_u32(backdrop + 64, xport_gte_read_data(13));
    x0 = r_s16(backdrop + 16);
    x1 = r_s16(backdrop + 32);
    y0 = r_s16(backdrop + 18);
    y1 = r_s16(backdrop + 34);
    direction_x = r_s16(inverse);
    center_x = (x0 + x1) / 2;
    center_y = (y0 + y1) / 2;
    direction_z = r_s16(inverse + 6);
    if (direction_x >= 2897 || direction_x < -2896)
    {
        first = scene_divide_product(0 - (uint32)center_x, (uint32)direction_z, direction_x);
        second = scene_divide_product(r_u32(0x800659DC) - (uint32)center_x, (uint32)direction_z, direction_x);
        height = r_u16(0x800659E0);
        width = r_u16(0x800659DC);
        w_u16(horizon + 22, direction_x >= 2897 ? 0 : height);
        w_u16(horizon + 18, direction_x >= 2897 ? 0 : height);
        w_u16(horizon + 46, direction_x >= 2897 ? height : 0);
        w_u16(horizon + 42, direction_x >= 2897 ? height : 0);
        w_u16(horizon + 16, 0);
        w_u16(horizon + 8, 0);
        w_u16(horizon + 40, 0);
        w_u16(horizon + 32, 0);
        w_u16(horizon + 20, width);
        w_u16(horizon + 12, width);
        w_u16(horizon + 44, width);
        w_u16(horizon + 36, width);
        w_u16(horizon + 34, (uint32)center_y + (uint32)first);
        w_u16(horizon + 10, (uint32)center_y + (uint32)first);
        w_u16(horizon + 38, (uint32)center_y + (uint32)second);
        w_u16(horizon + 14, (uint32)center_y + (uint32)second);
    }
    else
    {
        first = scene_divide_product(0 - (uint32)center_y, (uint32)direction_x, direction_z);
        second = scene_divide_product(r_u32(0x800659E0) - (uint32)center_y, (uint32)direction_x, direction_z);
        width = r_u16(0x800659DC);
        height = r_u16(0x800659E0);
        w_u16(horizon + 20, direction_z > 0 ? width : 0);
        w_u16(horizon + 16, direction_z > 0 ? width : 0);
        w_u16(horizon + 44, direction_z > 0 ? 0 : width);
        w_u16(horizon + 40, direction_z > 0 ? 0 : width);
        w_u16(horizon + 18, 0);
        w_u16(horizon + 10, 0);
        w_u16(horizon + 42, 0);
        w_u16(horizon + 34, 0);
        w_u16(horizon + 22, height);
        w_u16(horizon + 14, height);
        w_u16(horizon + 46, height);
        w_u16(horizon + 38, height);
        w_u16(horizon + 32, (uint32)center_x + (uint32)first);
        w_u16(horizon + 8, (uint32)center_x + (uint32)first);
        w_u16(horizon + 36, (uint32)center_x + (uint32)second);
        w_u16(horizon + 12, (uint32)center_x + (uint32)second);
    }
    scene_background_link(horizon);
}

void v8_native_43408(uint32 matrix, uint32 vector, uint32 *destination);
uint32 v8_native_1BE5C(uint32 model, const MATRIX *matrix, uint32 ordering_table);
static void scene_subdivide_object(uint32 model, uint32 vertex, uint32 ordering_base, uint32 subdivision_base, uint32 quad);

void sub_80041C5C(uint32 object)
{
    const uint32 output = 0x801FFE58, matrix = 0x801FFE68;
    uint32 model, exponent, radius, bound, i, first, second, third, ordering;
    FUNCTION_MARKER(0x80041C5C, "SLUS_005.10");
    model = r_u32(object + 24);
    exponent = r_u16(model + 38);
    radius = r_u16(model + 36);
    bound = radius << ((16 - exponent) & 31);
    if (sub_8001DB54(object, bound) == 0)
        return;
    (void)sub_80043408(0x8006F680, object, output);
    if (r_s32(output + 8) > 0x1FFFFF)
        return;
    for (i = 0; i < 6; i += 3)
    {
        first = r_u32(0x8006F680 + i * 4);
        second = r_u32(0x8006F684 + i * 4);
        third = r_u32(0x8006F688 + i * 4);
        w_u32(matrix + i * 4, first);
        w_u32(matrix + i * 4 + 4, second);
        w_u32(matrix + i * 4 + 8, third);
    }
    first = r_u32(0x8006F698);
    second = r_u32(0x8006F69C);
    w_u32(matrix + 24, first);
    w_u32(matrix + 28, second);
    first = r_u32(output);
    second = r_u32(output + 4);
    third = r_u32(output + 8);
    w_u32(matrix + 20, first);
    w_u32(matrix + 24, second);
    w_u32(matrix + 28, third);
    model = r_u32(object + 24);
    ordering = r_u32(0x80065910);
    (void)sub_8001BE5C(model, matrix, ordering);
}

static void scene_project_vertex(uint32 vertex)
{
    xport_gte_write_data(0, r_u32(vertex));
    xport_gte_write_data(1, r_u32(vertex + 4));
    xport_gte_execute(0x180001);
}

void sub_80040E5C(uint32 object)
{
    uint32 model, ordering_base, palette, quad, stride, primitive;
    uint32 vertex, iteration = 0, ordering, head, i, color, offset;
    uint32 cursor, capacity, count, primitive_base, subdivision_base = 0;
    uint32 color_count;
    sint32 threshold;
    FUNCTION_MARKER(0x80040E5C, "SLUS_005.10");
    model = r_u32(object + 8);
    ordering_base = r_u32(0x80065910) + 64;
    palette = r_u16(model + 10);
    threshold = r_u16(model + 46);
    scene_project_vertex(object + 32);
    scene_project_vertex(object + 40);
    cursor = r_u32(model + 24);
    count = r_u32(object + 28);
    capacity = r_u32(model + 20);
    if ((sint32)(cursor + count) >= (sint32)capacity)
        w_u32(model + 24, 0);
    quad = (r_u16(model + 44) & 2) != 0;
    color_count = quad ? 4 : 1;
    stride = quad ? 52 : 40;
    cursor = r_u32(model + 24);
    primitive_base = r_u32(model + 12);
    count = r_u32(object + 28);
    if (quad)
        subdivision_base = r_u32(model + 16);
    primitive = primitive_base + stride * cursor;
    vertex = object + 56;
    while ((sint32)iteration < (sint32)count)
    {
        scene_project_vertex(vertex - 8);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) >= 0)
        {
            scene_project_vertex(vertex);
        }
        else if ((sint32)xport_gte_read_data(18) < threshold)
        {
            scene_subdivide_object(model, vertex, ordering_base, subdivision_base, quad);
        }
        else if ((sint32)xport_gte_read_flag() >= 0)
        {
            if (quad)
            {
                w_u32(primitive + 8, xport_gte_read_data(12));
                w_u32(primitive + 20, xport_gte_read_data(13));
                w_u32(primitive + 32, xport_gte_read_data(14));
            }
            else
            {
                w_u32(primitive + 8, xport_gte_read_data(12));
                w_u32(primitive + 16, xport_gte_read_data(13));
                w_u32(primitive + 24, xport_gte_read_data(14));
            }
            scene_project_vertex(vertex);
            for (i = 0; i < color_count; ++i)
            {
                color = r_u16(vertex - 18 + i * 8);
                offset = primitive + 4 + i * 12;
                w_u8(offset, color);
                w_u8(offset + 1, color);
                w_u8(offset + 2, color);
            }
            w_u32(primitive + (quad ? 44 : 32), xport_gte_read_data(14));
            xport_gte_execute(0x168002E);
            w_u16(primitive + 14, palette + ((xport_gte_read_data(8) >> 8) << 6));
            ordering = ordering_base + ((xport_gte_read_data(7) >> 1) << 2);
            head = r_u32(ordering);
            w_u32(ordering, primitive & 0xFFFFFF);
            w_u32(primitive, head | (quad ? 0x0C000000 : 0x09000000));
            primitive += stride;
            w_u32(model + 24, r_u32(model + 24) + 1);
        }
        count = r_u32(object + 28);
        ++iteration;
        vertex += 16;
    }
}

void sub_80040E38(uint32 object)
{
    uint32 restored_ra, restored_sp;
    FUNCTION_MARKER(0x80040E38, "SLUS_005.10");
    /* The sole original caller is 41FD4 under the reviewed startup frame chain */
    w_u32(0x1F8003F0, 0x80042074);
    w_u32(0x1F8003F4, 0x801FFE98);
    sub_80040E5C(object);
    restored_ra = r_u32(0x1F8003F0);
    restored_sp = r_u32(0x1F8003F4);
    if (restored_ra != 0x80042074 || restored_sp != 0x801FFE98)
    {
        V8_DEBUG_FPRINTF(stderr, "Unresolved object renderer return RA=%08X SP=%08X\n", restored_ra, restored_sp);
        abort();
    }
}

void sub_80041FD4(void)
{
    const uint32 output = 0x801FFEA8;
    uint32 object, next, position, i, bound, objects;
    sint32 count, x, y, z;
    FUNCTION_MARKER(0x80041FD4, "SLUS_005.10");
    object = r_u32(0x80065BC8);
    next = r_u32(object);
    while (next != 0)
    {
        bound = r_u32(object + 24);
        position = object + 12;
        if (sub_8001DB54(position, bound) != 0)
        {
            (void)sub_80043408(0x8006F680, position, output);
            if (r_s32(output + 8) <= 0x1FFFFF)
            {
                SetRotMatrix((MATRIX *)psx_addr(0x8006F680, 20));
                x = r_s32(output);
                y = r_s32(output + 4);
                z = r_s32(output + 8);
                xport_gte_write_control(5, x >> 8);
                xport_gte_write_control(6, y >> 8);
                xport_gte_write_control(7, z >> 8);
                sub_80040E38(object);
            }
        }
        object = next;
        next = r_u32(next);
    }
    count = r_s32(0x80065BC4);
    i = 0;
    while ((sint32)i < count)
    {
        objects = r_u32(0x80065BD8);
        object = r_u32(objects + i * 4);
        if (r_u32(object + 24) != 0)
            sub_80041C5C(object);
        count = r_s32(0x80065BC4);
        ++i;
    }
}

static void scene_store_midpoint(uint32 slot, sint32 x, sint32 y, sint32 z)
{
    x /= 2;
    y /= 2;
    z /= 2;
    xport_gte_write_data(slot * 2, (uint16)x | ((uint32)(uint16)y << 16));
    xport_gte_write_data(slot * 2 + 1, z);
}

static void scene_midpoint_fan(uint32 a, uint32 b, uint32 c)
{
    sint32 ax = r_s16(a), bx = r_s16(b);
    sint32 ay = r_s16(a + 2), by = r_s16(b + 2);
    sint32 az = r_s16(a + 4), bz = r_s16(b + 4);
    sint32 cx, cy, cz;
    scene_store_midpoint(1, ax + bx, ay + by, az + bz);
    cx = r_s16(c);
    cy = r_s16(c + 2);
    cz = r_s16(c + 4);
    scene_store_midpoint(2, ax + cx, ay + cy, az + cz);
}

static void scene_midpoint_center(uint32 b, uint32 c, uint32 d)
{
    sint32 bx = r_s16(b), dx = r_s16(d);
    sint32 by = r_s16(b + 2), dy = r_s16(d + 2);
    sint32 bz = r_s16(b + 4), dz = r_s16(d + 4);
    sint32 cx, cy, cz;
    scene_store_midpoint(0, bx + dx, by + dy, bz + dz);
    cx = r_s16(c);
    cy = r_s16(c + 2);
    cz = r_s16(c + 4);
    scene_store_midpoint(1, cx + dx, cy + dy, cz + dz);
    scene_store_midpoint(2, bx + cx, by + cy, bz + cz);
}

static void scene_mid_color(uint32 pool, uint32 first, uint32 second, const uint32 *offsets, uint32 count)
{
    sint32 first_value = r_s16(first + 6);
    sint32 second_value = r_s16(second + 6);
    sint32 value = (first_value + second_value) / 2;
    uint32 color = (((uint32)value << 8) + value);
    uint32 i;
    color = ((color << 8) + value) | 0x3C000000;
    for (i = 0; i < count; ++i)
        w_u32(pool + offsets[i], color);
}

static void scene_subdivide_object(uint32 model, uint32 vertex, uint32 ordering_base, uint32 subdivision_base, uint32 quad)
{
    uint32 pool, cursor, i, xy, depth, delta_b, delta_c, depths[4], ordering, head;
    uint32 a = vertex - 24, b = vertex - 16, c = vertex - 8, d = vertex;
    uint32 packet_stride = quad ? 52 : 40, initial_stride = quad ? 64 : 48;
    uint32 color_count = quad ? 4 : 1;
    sint32 minimum, maximum, x;
    const uint32 ab[2] = {56, 16}, ac[2] = {108, 28};
    const uint32 cd[2] = {184, 144}, bd[2] = {172, 92};
    const uint32 bc[4] = {160, 120, 80, 40};
    if ((sint32)xport_gte_read_data(17) <= 0 && (sint32)xport_gte_read_data(18) <= 0 && (sint32)xport_gte_read_data(19) <= 0)
        return;
    cursor = r_u32(model + 32);
    if (!quad)
        subdivision_base = r_u32(model + 16);
    pool = subdivision_base + cursor * (packet_stride * 4);
    for (i = 0; i < 3; ++i)
        w_u32(pool + 8 + i * initial_stride, xport_gte_read_data(12 + i));
    minimum = maximum = (sint16)xport_gte_read_data(12);
    for (i = 1; i < 3; ++i)
    {
        xy = xport_gte_read_data(12 + i);
        x = (sint16)xy;
        if (x < minimum)
            minimum = x;
        if (x > maximum)
            maximum = x;
    }
    depth = xport_gte_read_data(17);
    delta_b = xport_gte_read_data(18) - depth;
    delta_c = xport_gte_read_data(19) - depth;
    depth = (depth << 2) + delta_b + delta_c;
    xport_gte_write_data(0, r_u32(d));
    xport_gte_write_data(1, r_u32(d + 4));
    scene_midpoint_fan(a, b, c);
    xport_gte_execute(0x280030);
    for (i = 0; i < color_count; ++i)
    {
        uint32 color = r_u16(a + i * 8 + 6);
        w_u8(pool + 4 + i * 64, color);
        w_u8(pool + 5 + i * 64, color);
        w_u8(pool + 6 + i * 64, color);
    }
    x = (sint16)xport_gte_read_data(12);
    if ((minimum < x ? minimum : x) < 320 && (maximum > x ? maximum : x) >= 0)
    {
        w_u32(pool + (quad ? 200 : 152), xport_gte_read_data(12));
        xy = xport_gte_read_data(13);
        w_u32(pool + (quad ? 60 : 48), xy);
        w_u32(pool + (quad ? 20 : 16), xy);
        xy = xport_gte_read_data(14);
        w_u32(pool + (quad ? 112 : 88), xy);
        w_u32(pool + (quad ? 32 : 24), xy);
        depths[0] = depth;
        depths[1] = depth + (delta_b << 1);
        depths[2] = depth + (delta_c << 1);
        depths[3] = depth + (delta_b << 1) + (delta_c << 1);
        for (i = 0; i < 4; ++i)
        {
            ordering = ordering_base + ((uint32)((sint32)depths[i] >> 5) << 2);
            head = r_u32(ordering);
            w_u32(ordering, (pool + i * packet_stride) & 0xFFFFFF);
            w_u32(pool + i * packet_stride, head | (quad ? 0x0C000000 : 0x09000000));
        }
        scene_midpoint_center(b, c, d);
        xport_gte_execute(0x280030);
        if (quad)
        {
            scene_mid_color(pool, a, b, ab, 2);
            scene_mid_color(pool, a, c, ac, 2);
            scene_mid_color(pool, c, d, cd, 2);
            scene_mid_color(pool, b, d, bd, 2);
            scene_mid_color(pool, b, c, bc, 4);
        }
        else
        {
            xy = r_u32(pool + 4);
            w_u32(pool + 124, xy);
            w_u32(pool + 84, xy);
            w_u32(pool + 44, xy);
        }
        xy = xport_gte_read_data(12);
        w_u32(pool + (quad ? 176 : 136), xy);
        w_u32(pool + (quad ? 96 : 72), xy);
        xy = xport_gte_read_data(13);
        w_u32(pool + (quad ? 188 : 144), xy);
        w_u32(pool + (quad ? 148 : 112), xy);
        xy = xport_gte_read_data(14);
        w_u32(pool + (quad ? 164 : 128), xy);
        w_u32(pool + (quad ? 124 : 96), xy);
        w_u32(pool + (quad ? 84 : 64), xy);
        w_u32(pool + (quad ? 44 : 32), xy);
        cursor = r_u32(model + 32);
        head = r_u32(model + 28);
        ++cursor;
        w_u32(model + 32, cursor == head ? 0 : cursor);
    }
    xport_gte_write_data(0, r_u32(b));
    xport_gte_write_data(1, r_u32(b + 4));
    xport_gte_write_data(2, r_u32(c));
    xport_gte_write_data(3, r_u32(c + 4));
    xport_gte_write_data(4, r_u32(d));
    xport_gte_write_data(5, r_u32(d + 4));
    xport_gte_execute(0x280030);
}

static void terrain_gte_vertex(uint32 slot, const SVECTOR *vertex)
{
    xport_gte_write_data(slot * 2, (uint32)(uint16)vertex->vx | ((uint32)(uint16)vertex->vy << 16));
    xport_gte_write_data(slot * 2 + 1, (uint16)vertex->vz);
}

static uint32 terrain_triangle_depth(void)
{
    uint32 first = xport_gte_read_data(16), second = xport_gte_read_data(17);
    uint32 third = xport_gte_read_data(18);
    if ((sint32)second < (sint32)first)
        second = first;
    return (sint32)third < (sint32)second ? second : third;
}

static void terrain_triangle_xy(uint32 primitive)
{
    w_u32(primitive + 8, xport_gte_read_data(12));
    w_u32(primitive + 20, xport_gte_read_data(13));
    w_u32(primitive + 32, xport_gte_read_data(14));
}

static void terrain_triangle_link(uint32 primitive, uint32 depth, uint32 palette_shift)
{
    uint32 palette = r_u16(0x80065B04), ordering = r_u32(0x1F800000), head;
    ordering += (depth >> 3) << 2;
    w_u16(primitive + 14, palette + palette_shift);
    head = r_u32(ordering);
    w_u32(ordering, primitive & 0xFFFFFF);
    w_u32(primitive, head | 0x09000000);
    w_u32(primitive + 4, xport_gte_read_data(20));
    w_u32(primitive + 16, xport_gte_read_data(21));
    w_u32(primitive + 28, xport_gte_read_data(22));
}

void sub_80025B20(SVECTOR *output, const SVECTOR *first, const SVECTOR *second, uint32 output_uv, uint32 first_uv, uint32 second_uv, uint32 factor)
{
    FUNCTION_MARKER(0x80025B20, "SLUS_005.10");
    (void)LoadAverageShort12((SVECTOR *)first, (SVECTOR *)second, (sint32)(4096 - factor), (sint32)factor, output);
    (void)LoadAverageByte((uint8 *)psx_addr(first_uv, 2), (uint8 *)psx_addr(second_uv, 2), (sint32)(4096 - factor), (sint32)factor, (uint8 *)psx_addr(output_uv, 2));
    (void)LoadAverageCol((uint8 *)psx_addr(first_uv - 8, 3), (uint8 *)psx_addr(second_uv - 8, 3), (sint32)(4096 - factor), (sint32)factor, (uint8 *)psx_addr(output_uv - 8, 3));
}

static uint32 terrain_clip_factor(uint32 first, uint32 second)
{
    sint32 numerator = (sint32)((144 - first) << 12);
    sint32 denominator = (sint32)(second - first);
    if (denominator == 0)
        return numerator < 0 ? 1 : 0xFFFFFFFF;
    return (uint32)((sint64)numerator / denominator);
}

static void terrain_clip_copy(uint32 output, uint32 input)
{
    w_u16(output, r_u16(input));
    w_u32(output - 8, r_u32(input - 8));
}

void sub_80025BC0(uint32 primitive, const SVECTOR *a, const SVECTOR *b, const SVECTOR *c, uint32 winding)
{
    SVECTOR q[4];
    uint32 quad = r_u32(0x1F80001C);
    uint32 da = xport_gte_read_data(17), db = xport_gte_read_data(18);
    uint32 dc = xport_gte_read_data(19);
    uint32 output = primitive, depth, ordering, head, is_quad = 0;
    FUNCTION_MARKER(0x80025BC0, "SLUS_005.10");
    w_u32(primitive + 4, xport_gte_read_data(20));
    w_u32(primitive + 16, xport_gte_read_data(21));
    w_u32(primitive + 28, xport_gte_read_data(22));
    if ((sint32)da < 144)
    {
        if ((sint32)db < 144)
        {
            if ((sint32)dc < 144)
                return;
            q[2] = *c;
            sub_80025B20(q, a, c, primitive + 12, primitive + 12, primitive + 36, terrain_clip_factor(da, dc));
            sub_80025B20(q + 1, b, c, primitive + 24, primitive + 24, primitive + 36, terrain_clip_factor(db, dc));
        }
        else if ((sint32)dc < 144)
        {
            q[1] = *b;
            sub_80025B20(q, a, b, primitive + 12, primitive + 12, primitive + 24, terrain_clip_factor(da, db));
            sub_80025B20(q + 2, c, b, primitive + 36, primitive + 36, primitive + 24, terrain_clip_factor(dc, db));
        }
        else
        {
            is_quad = 1;
            q[3] = *c;
            terrain_clip_copy(quad + 48, primitive + 36);
            sub_80025B20(q + 2, a, c, quad + 36, primitive + 12, primitive + 36, terrain_clip_factor(da, dc));
            sub_80025B20(q, a, b, quad + 12, primitive + 12, primitive + 24, terrain_clip_factor(da, db));
            q[1] = *b;
            terrain_clip_copy(quad + 24, primitive + 24);
        }
    }
    else if ((sint32)db < 144)
    {
        if ((sint32)dc < 144)
        {
            q[0] = *a;
            sub_80025B20(q + 1, b, a, primitive + 24, primitive + 24, primitive + 12, terrain_clip_factor(db, da));
            sub_80025B20(q + 2, c, a, primitive + 36, primitive + 36, primitive + 12, terrain_clip_factor(dc, da));
        }
        else
        {
            is_quad = 1;
            sub_80025B20(q + 3, c, b, quad + 48, primitive + 36, primitive + 24, terrain_clip_factor(dc, db));
            sub_80025B20(q + 1, b, a, quad + 24, primitive + 24, primitive + 12, terrain_clip_factor(db, da));
            q[0] = *a;
            terrain_clip_copy(quad + 12, primitive + 12);
            q[2] = *c;
            terrain_clip_copy(quad + 36, primitive + 36);
        }
    }
    else
    {
        is_quad = 1;
        sub_80025B20(q + 3, b, c, quad + 48, primitive + 24, primitive + 36, terrain_clip_factor(db, dc));
        sub_80025B20(q + 2, c, a, quad + 36, primitive + 36, primitive + 12, terrain_clip_factor(dc, da));
        q[0] = *a;
        terrain_clip_copy(quad + 12, primitive + 12);
        q[1] = *b;
        terrain_clip_copy(quad + 24, primitive + 24);
    }
    terrain_gte_vertex(0, q);
    terrain_gte_vertex(1, q + 1);
    terrain_gte_vertex(2, q + 2);
    xport_gte_execute(0x280030);
    if (is_quad)
    {
        output = quad;
        w_u8(quad + 7, 0x3C);
        w_u16(quad + 26, r_u16(primitive + 26));
    }
    if ((xport_gte_read_flag() & 0x7F85E000) != 0)
        return;
    xport_gte_execute(0x1400006);
    if ((sint32)(xport_gte_read_data(24) ^ winding) <= 0)
        return;
    depth = terrain_triangle_depth();
    terrain_triangle_xy(output);
    if (is_quad)
    {
        terrain_gte_vertex(0, q + 3);
        xport_gte_execute(0x180001);
    }
    w_u16(output + 14, r_u16(0x80065B04));
    if (is_quad)
        w_u32(output + 44, xport_gte_read_data(14));
    depth = (uint32)((sint32)depth / 8);
    ordering = r_u32(0x1F800000) + (depth << 2);
    head = r_u32(ordering);
    w_u32(ordering, output & 0xFFFFFF);
    w_u32(output, head | (is_quad ? 0x0C000000 : 0x09000000));
    if (is_quad)
        w_u32(0x1F80001C, r_u32(0x1F80001C) + 52);
}

static void terrain_split_near(const SVECTOR *vertices, const uint32 *heights, uint32 material, uint32 alternate)
{
    uint32 primitive, depth, palette_shift, flag, first_uv;
    uint32 first = alternate ? 0 : 1, second = alternate ? 1 : 3;
    uint32 third = alternate ? 2 : 0, fourth = alternate ? 3 : 2;
    uint32 uv_first = alternate ? 0 : 4, uv_second = alternate ? 4 : 12;
    uint32 uv_third = alternate ? 8 : 0, uv_fourth = alternate ? 12 : 8;
    terrain_gte_vertex(0, vertices + first);
    terrain_gte_vertex(1, vertices + second);
    terrain_gte_vertex(2, vertices + third);
    xport_gte_execute(0x280030);
    primitive = r_u32(0x1F800018);
    first_uv = r_u16(material + uv_first);
    w_u32(0x1F800018, primitive + 80);
    w_u16(primitive + 12, first_uv);
    w_u32(primitive + 24, r_u32(material + uv_second));
    w_u16(primitive + 36, r_u16(material + uv_third));
    flag = xport_gte_read_flag();
    if ((sint32)flag >= 0)
    {
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) < 0)
        {
            depth = terrain_triangle_depth();
            palette_shift = (xport_gte_read_data(8) >> 8) << 6;
            terrain_triangle_xy(primitive);
            xport_gte_write_data(0, (heights[first] >> 11) << 7);
            xport_gte_write_data(2, (heights[second] >> 11) << 7);
            xport_gte_write_data(4, (heights[third] >> 11) << 7);
            xport_gte_execute(0x118043F);
            terrain_triangle_link(primitive, depth, palette_shift);
            terrain_gte_vertex(0, vertices + fourth);
            xport_gte_execute(0x180001);
            primitive += 40;
            w_u16(primitive + 12, r_u16(material + uv_second));
            w_u32(primitive + 24, r_u32(material + uv_third));
            w_u16(primitive + 36, r_u16(material + uv_fourth));
            flag = xport_gte_read_flag();
            if ((sint32)flag >= 0)
            {
                xport_gte_execute(0x1400006);
                if ((sint32)xport_gte_read_data(24) > 0)
                {
                    depth = terrain_triangle_depth();
                    terrain_triangle_xy(primitive);
                    xport_gte_write_data(0, (heights[fourth] >> 11) << 7);
                    xport_gte_execute(0x108041B);
                    terrain_triangle_link(primitive, depth, palette_shift);
                    return;
                }
            }
            if ((xport_gte_read_flag() & 0x20000) == 0)
                return;
            xport_gte_write_data(0, (heights[fourth] >> 11) << 7);
            xport_gte_execute(0x108041B);
            sub_80025BC0(primitive, vertices + second, vertices + third, vertices + fourth, 0);
            return;
        }
    }
    if ((xport_gte_read_flag() & 0x20000) != 0)
    {
        xport_gte_write_data(0, (heights[first] >> 11) << 7);
        xport_gte_write_data(2, (heights[second] >> 11) << 7);
        xport_gte_write_data(4, (heights[third] >> 11) << 7);
        xport_gte_execute(0x118043F);
        sub_80025BC0(primitive, vertices + first, vertices + second, vertices + third, 0xFFFFFFFF);
        terrain_gte_vertex(0, vertices + second);
        terrain_gte_vertex(1, vertices + third);
        terrain_gte_vertex(2, vertices + fourth);
        xport_gte_execute(0x280030);
    }
    else
    {
        terrain_gte_vertex(0, vertices + fourth);
        xport_gte_execute(0x180001);
    }
    primitive += 40;
    w_u16(primitive + 12, r_u16(material + uv_second));
    w_u32(primitive + 24, r_u32(material + uv_third));
    w_u16(primitive + 36, r_u16(material + uv_fourth));
    xport_gte_write_data(0, (heights[second] >> 11) << 7);
    xport_gte_write_data(2, (heights[third] >> 11) << 7);
    xport_gte_write_data(4, (heights[fourth] >> 11) << 7);
    flag = xport_gte_read_flag();
    if ((sint32)flag >= 0)
    {
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) > 0)
        {
            depth = terrain_triangle_depth();
            palette_shift = (xport_gte_read_data(8) >> 8) << 6;
            terrain_triangle_xy(primitive);
            xport_gte_execute(0x118043F);
            terrain_triangle_link(primitive, depth, palette_shift);
            return;
        }
    }
    if ((xport_gte_read_flag() & 0x20000) == 0)
        return;
    xport_gte_execute(0x118043F);
    sub_80025BC0(primitive, vertices + second, vertices + third, vertices + fourth, 0);
}

static uint32 terrain_far_link(uint32 primitive)
{
    uint32 depth, ordering, head;
    w_u32(primitive + 4, xport_gte_read_data(20));
    w_u32(primitive + 12, xport_gte_read_data(21));
    w_u32(primitive + 20, xport_gte_read_data(22));
    xport_gte_execute(0x158002D);
    depth = xport_gte_read_data(7);
    ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
    head = r_u32(ordering);
    w_u32(ordering, primitive & 0xFFFFFF);
    w_u32(primitive, head | 0x06000000);
    return primitive + 28;
}

static void terrain_far_plain(const SVECTOR *vertices, const uint32 *heights, uint32 primitive)
{
    uint32 i;
    const uint32 order[3] = {2, 0, 3};
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, vertices + order[i]);
        xport_gte_execute(0x180001);
        w_u32(primitive + 8 + i * 8, xport_gte_read_data(14));
        xport_gte_write_data(9, (heights[order[i]] >> 11) << 7);
        xport_gte_execute(0x1280414);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        primitive = terrain_far_link(primitive);
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        xport_gte_write_data(9, (heights[1] >> 11) << 7);
        xport_gte_execute(0x1280414);
        w_u32(primitive + 8, xport_gte_read_data(12));
        w_u32(primitive + 16, xport_gte_read_data(13));
        w_u32(primitive + 24, xport_gte_read_data(14));
        primitive = terrain_far_link(primitive);
    }
    w_u32(0x1F800014, primitive);
}

static void terrain_far_left(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, uint32 primitive, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR middle;
    uint32 mz = z + (step >> 1), block, height, i, depth, ordering, head;
    const SVECTOR *initial[3] = {vertices, vertices + 1, &middle};
    uint32 light[3];
    block = r_u32(0x800911A0 + ((mz >> 6) << 2) + ((x >> 6) << 7));
    height = r_u16(block + ((mz & 63) << 1) + ((x & 63) << 7));
    middle.vx = vertices[0].vx;
    middle.vy = (sint16)(origin_y + ((height & 0x7FF) << 3));
    middle.vz = (sint16)(origin_z + ((step << 8) >> 1));
    light[0] = heights[0];
    light[1] = heights[1];
    light[2] = height;
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, initial[i]);
        xport_gte_execute(0x180001);
        w_u32(primitive + 8 + i * 8, xport_gte_read_data(14));
        xport_gte_write_data(9, (light[i] >> 11) << 7);
        xport_gte_execute(0x1280414);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        primitive = terrain_far_link(primitive);
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    xport_gte_write_data(9, (heights[3] >> 11) << 7);
    xport_gte_execute(0x1280414);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        w_u32(primitive + 8, xport_gte_read_data(12));
        w_u32(primitive + 16, xport_gte_read_data(13));
        w_u32(primitive + 24, xport_gte_read_data(14));
        primitive = terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices + 2);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        xport_gte_write_data(9, (heights[2] >> 11) << 7);
        xport_gte_execute(0x1280414);
        ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
        head = r_u32(ordering);
        w_u32(ordering, primitive & 0xFFFFFF);
        w_u32(primitive, head | 0x06000000);
        w_u32(primitive + 8, xport_gte_read_data(12));
        w_u32(primitive + 16, xport_gte_read_data(13));
        w_u32(primitive + 24, xport_gte_read_data(14));
        w_u32(primitive + 4, xport_gte_read_data(20));
        w_u32(primitive + 12, xport_gte_read_data(21));
        w_u32(primitive + 20, xport_gte_read_data(22));
        primitive += 28;
    }
    w_u32(0x1F800014, primitive);
}

static uint32 terrain_height(uint32 x, uint32 z)
{
    uint32 block = r_u32(0x800911A0 + ((z >> 6) << 2) + ((x >> 6) << 7));
    return r_u16(block + ((z & 63) << 1) + ((x & 63) << 7));
}

static void terrain_far_light(uint32 height)
{
    xport_gte_write_data(9, (height >> 11) << 7);
    xport_gte_execute(0x1280414);
}

static void terrain_far_xy(uint32 primitive)
{
    w_u32(primitive + 8, xport_gte_read_data(12));
    w_u32(primitive + 16, xport_gte_read_data(13));
    w_u32(primitive + 24, xport_gte_read_data(14));
}

static void terrain_far_left_bottom(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, uint32 primitive, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR left, bottom;
    uint32 half = step >> 1, left_height, bottom_height, depth, ordering, head;
    left_height = terrain_height(x, z + half);
    left.vx = vertices[0].vx;
    left.vz = (sint16)(origin_z + ((step << 8) >> 1));
    left.vy = (sint16)(origin_y + ((left_height & 0x7FF) << 3));
    terrain_gte_vertex(0, vertices);
    xport_gte_execute(0x180001);
    w_u32(primitive + 8, xport_gte_read_data(14));
    terrain_far_light(heights[0]);
    terrain_gte_vertex(0, &left);
    xport_gte_execute(0x180001);
    w_u32(primitive + 16, xport_gte_read_data(14));
    terrain_far_light(left_height);
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    w_u32(primitive + 24, xport_gte_read_data(14));
    terrain_far_light(heights[1]);
    bottom_height = terrain_height(x + half, z + step);
    bottom.vx = (sint16)(origin_x + ((step << 8) >> 1));
    bottom.vz = vertices[2].vz;
    bottom.vy = (sint16)(origin_y + ((bottom_height & 0x7FF) << 3));
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
        primitive = terrain_far_link(primitive);
    terrain_gte_vertex(0, &bottom);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    terrain_far_light(bottom_height);
    w_u32(primitive + 60, xport_gte_read_data(20));
    w_u32(primitive + 64, xport_gte_read_data(12));
    w_u32(primitive + 68, xport_gte_read_data(22));
    w_u32(primitive + 72, xport_gte_read_data(14));
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        terrain_far_xy(primitive);
        (void)terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    terrain_far_light(heights[3]);
    primitive += 28;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        terrain_far_xy(primitive);
        (void)terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices + 2);
    xport_gte_execute(0x180001);
    w_u32(primitive + 52, xport_gte_read_data(14));
    xport_gte_write_data(12, r_u32(primitive + 36));
    xport_gte_write_data(13, r_u32(primitive + 44));
    primitive += 28;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[2]);
        ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
        head = r_u32(ordering);
        w_u32(ordering, primitive & 0xFFFFFF);
        w_u32(primitive, head | 0x06000000);
        w_u32(primitive + 20, xport_gte_read_data(22));
        primitive += 28;
    }
    w_u32(0x1F800014, primitive);
}

static void terrain_far_left_top(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, uint32 primitive, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR left, top;
    uint32 half = step >> 1, left_height, top_height, depth, ordering, head;
    left_height = terrain_height(x, z + half);
    left.vx = vertices[0].vx;
    left.vz = (sint16)(origin_z + ((step << 8) >> 1));
    left.vy = (sint16)(origin_y + ((left_height & 0x7FF) << 3));
    terrain_gte_vertex(0, vertices + 2);
    xport_gte_execute(0x180001);
    w_u32(primitive + 8, xport_gte_read_data(14));
    terrain_far_light(heights[2]);
    terrain_gte_vertex(0, &left);
    xport_gte_execute(0x180001);
    w_u32(primitive + 16, xport_gte_read_data(14));
    terrain_far_light(left_height);
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    w_u32(primitive + 24, xport_gte_read_data(14));
    terrain_far_light(heights[3]);
    top_height = terrain_height(x + half, z);
    top.vx = (sint16)(origin_x + ((step << 8) >> 1));
    top.vz = vertices[0].vz;
    top.vy = (sint16)(origin_y + ((top_height & 0x7FF) << 3));
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        primitive = terrain_far_link(primitive);
    terrain_gte_vertex(0, &top);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    terrain_far_light(top_height);
    w_u32(primitive + 60, xport_gte_read_data(20));
    w_u32(primitive + 64, xport_gte_read_data(12));
    w_u32(primitive + 68, xport_gte_read_data(22));
    w_u32(primitive + 72, xport_gte_read_data(14));
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        terrain_far_xy(primitive);
        (void)terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    terrain_far_light(heights[1]);
    primitive += 28;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        terrain_far_xy(primitive);
        (void)terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices);
    xport_gte_execute(0x180001);
    w_u32(primitive + 52, xport_gte_read_data(14));
    xport_gte_write_data(12, r_u32(primitive + 36));
    xport_gte_write_data(13, r_u32(primitive + 44));
    primitive += 28;
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[0]);
        ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
        head = r_u32(ordering);
        w_u32(ordering, primitive & 0xFFFFFF);
        w_u32(primitive, head | 0x06000000);
        w_u32(primitive + 20, xport_gte_read_data(22));
        primitive += 28;
    }
    w_u32(0x1F800014, primitive);
}

static void terrain_far_top(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, uint32 primitive, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR middle;
    uint32 height = terrain_height(x + (step >> 1), z);
    uint32 i, depth, ordering, head;
    const SVECTOR *initial[3] = {vertices, vertices + 2, &middle};
    uint32 lights[3] = {heights[0], heights[2], height};
    middle.vx = (sint16)(origin_x + ((step << 8) >> 1));
    middle.vy = (sint16)(origin_y + ((height & 0x7FF) << 3));
    middle.vz = vertices[0].vz;
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, initial[i]);
        xport_gte_execute(0x180001);
        w_u32(primitive + 8 + 8 * i, xport_gte_read_data(14));
        terrain_far_light(lights[i]);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
        primitive = terrain_far_link(primitive);
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    terrain_far_light(heights[3]);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        terrain_far_xy(primitive);
        primitive = terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[1]);
        ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
        head = r_u32(ordering);
        w_u32(ordering, primitive & 0xFFFFFF);
        w_u32(primitive, head | 0x06000000);
        terrain_far_xy(primitive);
        w_u32(primitive + 4, xport_gte_read_data(20));
        w_u32(primitive + 12, xport_gte_read_data(21));
        w_u32(primitive + 20, xport_gte_read_data(22));
        primitive += 28;
    }
    w_u32(0x1F800014, primitive);
}

static void terrain_far_bottom(const SVECTOR *vertices, const uint32 *heights, uint32 x, uint32 z, uint32 step, uint32 primitive, uint32 origin_x, uint32 origin_y, uint32 origin_z)
{
    SVECTOR middle;
    uint32 height = terrain_height(x + (step >> 1), z + step);
    uint32 i, depth, ordering, head;
    const SVECTOR *initial[3] = {vertices + 2, vertices, &middle};
    uint32 lights[3] = {heights[2], heights[0], height};
    middle.vx = (sint16)(origin_x + ((step << 8) >> 1));
    middle.vy = (sint16)(origin_y + ((height & 0x7FF) << 3));
    middle.vz = vertices[2].vz;
    for (i = 0; i < 3; ++i)
    {
        terrain_gte_vertex(0, initial[i]);
        xport_gte_execute(0x180001);
        w_u32(primitive + 8 + 8 * i, xport_gte_read_data(14));
        terrain_far_light(lights[i]);
    }
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
        primitive = terrain_far_link(primitive);
    terrain_gte_vertex(0, vertices + 1);
    xport_gte_execute(0x180001);
    (void)xport_gte_read_data(7);
    terrain_far_light(heights[1]);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) > 0)
    {
        terrain_far_xy(primitive);
        primitive = terrain_far_link(primitive);
    }
    terrain_gte_vertex(0, vertices + 3);
    xport_gte_execute(0x180001);
    xport_gte_execute(0x1400006);
    if ((sint32)xport_gte_read_data(24) < 0)
    {
        xport_gte_execute(0x158002D);
        depth = xport_gte_read_data(7);
        terrain_far_light(heights[3]);
        ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
        head = r_u32(ordering);
        w_u32(ordering, primitive & 0xFFFFFF);
        w_u32(primitive, head | 0x06000000);
        terrain_far_xy(primitive);
        w_u32(primitive + 4, xport_gte_read_data(20));
        w_u32(primitive + 12, xport_gte_read_data(21));
        w_u32(primitive + 20, xport_gte_read_data(22));
        primitive += 28;
    }
    w_u32(0x1F800014, primitive);
}

void sub_8002623C(uint32 detail, sint32 x, sint32 z, uint32 flags)
{
    uint32 step, camera_x, camera_y, camera_z, sector, next_x, next_z;
    uint32 base_x, base_z, block, adjacent_x, adjacent_z, diagonal;
    uint32 heights[4], local_x, local_z, offset_x, offset_z, material;
    uint32 primitive, target;
    SVECTOR vertices[4];
    FUNCTION_MARKER(0x8002623C, "SLUS_005.10");
    step = 1u << (detail & 31);
    camera_x = r_u32(0x1F800004);
    base_z = ((uint32)z >> 6) << 2;
    camera_z = r_u32(0x1F80000C);
    base_x = ((uint32)x >> 6) << 7;
    sector = 0x80091120 + base_z + base_x;
    block = r_u32(sector + 128);
    next_x = (uint32)x + step;
    adjacent_x = r_u32(0x800911A0 + base_z + ((next_x >> 6) << 7));
    local_x = ((uint32)x & 63) << 7;
    local_z = ((uint32)z & 63) << 1;
    heights[0] = r_u16(block + local_z + local_x);
    offset_x = (next_x & 63) << 7;
    next_z = (uint32)z + step;
    heights[1] = r_u16(adjacent_x + local_z + offset_x);
    diagonal = r_u32(0x800911A0 + ((next_z >> 6) << 2) + ((next_x >> 6) << 7));
    adjacent_z = r_u32(0x800911A0 + ((next_z >> 6) << 2) + base_x);
    offset_z = (next_z & 63) << 1;
    heights[3] = r_u16(diagonal + offset_z + offset_x);
    heights[2] = r_u16(adjacent_z + offset_z + local_x);
    offset_x = ((uint32)x << 8) + camera_x;
    offset_z = ((uint32)z << 8) + camera_z;
    camera_y = r_u32(0x1F800008);
    vertices[0].vx = vertices[2].vx = (sint16)offset_x;
    vertices[1].vx = vertices[3].vx = (sint16)(offset_x + (step << 8));
    vertices[0].vz = vertices[1].vz = (sint16)offset_z;
    vertices[2].vz = vertices[3].vz = (sint16)(offset_z + (step << 8));
    vertices[0].vy = (sint16)(camera_y + ((heights[0] & 0x7FF) << 3));
    vertices[1].vy = (sint16)(camera_y + ((heights[1] & 0x7FF) << 3));
    vertices[2].vy = (sint16)(camera_y + ((heights[2] & 0x7FF) << 3));
    vertices[3].vy = (sint16)(camera_y + ((heights[3] & 0x7FF) << 3));
    if (detail == 0)
    {
        block = r_u32(sector + 128);
        material = 0x8008F020 + ((uint32)r_u8(block + 0x2000 + (((uint32)x & 63) << 6) + ((uint32)z & 63)) << 5);
        if (r_u16(material + 2) == 0)
            return;
        xport_gte_write_data(6, 0x34808080);
        terrain_split_near(vertices, heights, material, r_u16(material + 30) == 0);
        return;
    }
    primitive = r_u32(0x1F800014);
    xport_gte_write_data(6, r_u32(0x80065B2C));
    if (flags != 0)
    {
        target = flags - 1 < 10 ? r_u32(0x800104F4 + (flags - 1) * 4) : 0x800288C8;
        switch (target)
        {
            case 0x80026EEC:
                flags = 1;
                break;
            case 0x800271A4:
                flags = 2;
                break;
            case 0x80027464:
                flags = 4;
                break;
            case 0x800279DC:
                flags = 5;
                break;
            case 0x80027D98:
                flags = 6;
                break;
            case 0x80027724:
                flags = 8;
                break;
            case 0x8002815C:
                flags = 9;
                break;
            case 0x80028510:
                flags = 10;
                break;
            case 0x800288C8:
                w_u32(0x1F800014, primitive);
                return;
            default:
                V8_DEBUG_FPRINTF(stderr, "Unresolved terrain target %08X\n", target);
                abort();
        }
    }
    if (flags == 0)
    {
        terrain_far_plain(vertices, heights, primitive);
        return;
    }
    if (flags == 1)
    {
        terrain_far_left(vertices, heights, (uint32)x, (uint32)z, step, primitive, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 2)
    {
        SVECTOR middle;
        uint32 height, depth, ordering, head;
        height = terrain_height(next_x, (uint32)z + (step >> 1));
        middle.vx = (sint16)(offset_x + (step << 8));
        middle.vy = (sint16)(camera_y + ((height & 0x7FF) << 3));
        middle.vz = (sint16)(offset_z + ((step << 8) >> 1));
        terrain_gte_vertex(0, vertices + 1);
        xport_gte_execute(0x180001);
        w_u32(primitive + 8, xport_gte_read_data(14));
        terrain_far_light(heights[1]);
        terrain_gte_vertex(0, vertices);
        xport_gte_execute(0x180001);
        w_u32(primitive + 16, xport_gte_read_data(14));
        terrain_far_light(heights[0]);
        terrain_gte_vertex(0, &middle);
        xport_gte_execute(0x180001);
        w_u32(primitive + 24, xport_gte_read_data(14));
        terrain_far_light(height);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) > 0)
            primitive = terrain_far_link(primitive);
        terrain_gte_vertex(0, vertices + 2);
        xport_gte_execute(0x180001);
        (void)xport_gte_read_data(7);
        terrain_far_light(heights[2]);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) < 0)
        {
            terrain_far_xy(primitive);
            primitive = terrain_far_link(primitive);
        }
        terrain_gte_vertex(0, vertices + 3);
        xport_gte_execute(0x180001);
        xport_gte_execute(0x1400006);
        if ((sint32)xport_gte_read_data(24) > 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            terrain_far_light(heights[3]);
            ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
            head = r_u32(ordering);
            w_u32(ordering, primitive & 0xFFFFFF);
            w_u32(primitive, head | 0x06000000);
            terrain_far_xy(primitive);
            w_u32(primitive + 4, xport_gte_read_data(20));
            w_u32(primitive + 12, xport_gte_read_data(21));
            w_u32(primitive + 20, xport_gte_read_data(22));
            primitive += 28;
        }
        w_u32(0x1F800014, primitive);
        return;
    }
    if (flags == 6 || flags == 10)
    {
        SVECTOR right, middle;
        uint32 top = flags == 10;
        uint32 first = top ? 3 : 1, second = top ? 2 : 0;
        uint32 third = top ? 0 : 2, last = top ? 1 : 3;
        uint32 right_height, middle_height, depth, ordering, head;
        sint32 facing;
        right_height = terrain_height(next_x, (uint32)z + (step >> 1));
        right.vx = (sint16)(offset_x + (step << 8));
        right.vy = (sint16)(camera_y + ((right_height & 0x7FF) << 3));
        right.vz = (sint16)(offset_z + ((step << 8) >> 1));
        terrain_gte_vertex(0, vertices + first);
        xport_gte_execute(0x180001);
        w_u32(primitive + 8, xport_gte_read_data(14));
        terrain_far_light(heights[first]);
        terrain_gte_vertex(0, &right);
        xport_gte_execute(0x180001);
        w_u32(primitive + 16, xport_gte_read_data(14));
        terrain_far_light(right_height);
        terrain_gte_vertex(0, vertices + second);
        xport_gte_execute(0x180001);
        w_u32(primitive + 24, xport_gte_read_data(14));
        terrain_far_light(heights[second]);
        middle_height = terrain_height((uint32)x + (step >> 1), top ? (uint32)z : next_z);
        middle.vx = (sint16)(offset_x + ((step << 8) >> 1));
        middle.vy = (sint16)(camera_y + ((middle_height & 0x7FF) << 3));
        middle.vz = (sint16)(top ? offset_z : offset_z + (step << 8));
        xport_gte_execute(0x1400006);
        facing = (sint32)xport_gte_read_data(24);
        if (top ? facing > 0 : facing < 0)
            primitive = terrain_far_link(primitive);
        terrain_gte_vertex(0, &middle);
        xport_gte_execute(0x180001);
        (void)xport_gte_read_data(7);
        terrain_far_light(middle_height);
        w_u32(primitive + 60, xport_gte_read_data(20));
        w_u32(primitive + 64, xport_gte_read_data(12));
        w_u32(primitive + 68, xport_gte_read_data(22));
        w_u32(primitive + 72, xport_gte_read_data(14));
        xport_gte_execute(0x1400006);
        facing = (sint32)xport_gte_read_data(24);
        if (top ? facing < 0 : facing > 0)
        {
            terrain_far_xy(primitive);
            (void)terrain_far_link(primitive);
        }
        terrain_gte_vertex(0, vertices + third);
        xport_gte_execute(0x180001);
        (void)xport_gte_read_data(7);
        terrain_far_light(heights[third]);
        primitive += 28;
        xport_gte_execute(0x1400006);
        facing = (sint32)xport_gte_read_data(24);
        if (top ? facing > 0 : facing < 0)
        {
            terrain_far_xy(primitive);
            (void)terrain_far_link(primitive);
        }
        terrain_gte_vertex(0, vertices + last);
        xport_gte_execute(0x180001);
        w_u32(primitive + 52, xport_gte_read_data(14));
        xport_gte_write_data(12, r_u32(primitive + 36));
        xport_gte_write_data(13, r_u32(primitive + 44));
        primitive += 28;
        xport_gte_execute(0x1400006);
        facing = (sint32)xport_gte_read_data(24);
        if (top ? facing < 0 : facing > 0)
        {
            xport_gte_execute(0x158002D);
            depth = xport_gte_read_data(7);
            terrain_far_light(heights[last]);
            ordering = r_u32(0x1F800000) + ((depth >> 1) << 2);
            head = r_u32(ordering);
            w_u32(ordering, primitive & 0xFFFFFF);
            w_u32(primitive, head | 0x06000000);
            w_u32(primitive + 20, xport_gte_read_data(22));
            primitive += 28;
        }
        w_u32(0x1F800014, primitive);
        return;
    }
    if (flags == 5)
    {
        terrain_far_left_bottom(vertices, heights, (uint32)x, (uint32)z, step, primitive, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 4)
    {
        terrain_far_bottom(vertices, heights, (uint32)x, (uint32)z, step, primitive, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 8)
    {
        terrain_far_top(vertices, heights, (uint32)x, (uint32)z, step, primitive, offset_x, camera_y, offset_z);
        return;
    }
    if (flags == 9)
    {
        terrain_far_left_top(vertices, heights, (uint32)x, (uint32)z, step, primitive, offset_x, camera_y, offset_z);
        return;
    }
}

void sub_800288FC(uint32 detail, sint32 start, sint32 end, sint32 row, uint32 flags)
{
    uint32 step = 1u << (detail & 31);
    FUNCTION_MARKER(0x800288FC, "SLUS_005.10");
    if ((flags & 2) != 0)
    {
        sint32 last = end - step;
        sub_800288FC(detail, start, last, row, flags & ~2);
        if (start < end)
            sub_8002623C(detail, last, row, flags);
    }
    else
    {
        while (start < end)
        {
            sub_8002623C(detail, start, row, flags);
            start = start + step;
            flags &= ~1;
        }
    }
}

static sint32 terrain_scan_align(uint32 fixed, uint32 mask)
{
    return (sint32)((uint32)((sint32)fixed >> 16) & mask);
}

void sub_800289D8(uint32 detail, const sint16 *bounds)
{
    uint32 step = 1u << (detail & 31), mask = 0 - step;
    uint32 edge_mask = detail == 2 ? mask : mask << 1;
    uint32 left = 0, right = 0, previous_left, previous_right;
    uint32 left_x = 0, right_x = 0, left_delta = 0, right_delta = 0;
    sint32 row = 0x7FFFFFFF, limit = (sint32)0x80000001;
    sint32 left_rows = 0, right_rows = 0, inner_min, inner_max;
    uint32 orientation, i;
    FUNCTION_MARKER(0x800289D8, "SLUS_005.10");
    inner_min = bounds[1] < bounds[3] ? bounds[1] : bounds[3];
    inner_max = bounds[1] > bounds[3] ? bounds[1] : bounds[3];
    orientation = ((bounds[3] < bounds[1]) ? 2 : 0) | (bounds[2] < bounds[0]);
    for (i = 0; i < 4; ++i)
    {
        sint32 z = bounds[i * 2 + 1];
        if (z < row)
        {
            row = z;
            left = i;
        }
        if (limit < z)
            limit = z;
    }
    right = left;
    previous_left = previous_right = (uint32)(sint32)bounds[left * 2] << 16;
    if (detail != 0 && bounds[1] == bounds[3])
        limit = (sint32)((uint32)limit - step);
    while (row < limit)
    {
        sint32 start, end, first, second;
        uint32 flags = 0, fixed;
        if (left_rows <= 0)
        {
            do
            {
                left_x = (uint32)(sint32)bounds[left * 2] << 16;
                left = (left + 1) & 3;
                left_rows = (sint32)((uint32)(sint32)bounds[left * 2 + 1] - (uint32)row) >> ((detail + (detail != 2 && left == 3)) & 31);
            } while (left_rows <= 0);
            fixed = ((uint32)(sint32)bounds[left * 2] << 16) - left_x;
            left_delta = (uint32)((sint32)fixed / left_rows);
        }
        if (right_rows <= 0)
        {
            do
            {
                right_x = (uint32)(sint32)bounds[right * 2] << 16;
                right = (right + 3) & 3;
                right_rows = (sint32)((uint32)(sint32)bounds[right * 2 + 1] - (uint32)row) >> ((detail + (detail != 2 && right == 2)) & 31);
            } while (right_rows <= 0);
            fixed = ((uint32)(sint32)bounds[right * 2] << 16) - right_x;
            right_delta = (uint32)((sint32)fixed / right_rows);
        }
        if (detail == 0 || row < inner_min || inner_max < row)
        {
            start = terrain_scan_align(left_x, left == 3 ? edge_mask : mask);
            end = terrain_scan_align(right_x, right == 2 ? edge_mask : mask);
        }
        else if (orientation == 0)
        {
            uint32 next = left_x + left_delta;
            fixed = (sint32)right_x < (sint32)next ? right_x : next;
            first = terrain_scan_align(left_x, mask);
            second = terrain_scan_align(fixed, mask);
            sub_800288FC(detail, first, second, row, 5);
            start = terrain_scan_align(next, mask);
            end = terrain_scan_align(right_x, right == 2 ? edge_mask : mask);
            flags = first >= second;
        }
        else if (orientation == 1)
        {
            fixed = (sint32)right_x < (sint32)previous_left ? right_x : previous_left;
            first = terrain_scan_align(left_x, mask);
            second = terrain_scan_align(fixed, mask);
            sub_800288FC(detail, first, second, row, 9);
            start = terrain_scan_align(left_x - left_delta, mask);
            end = terrain_scan_align(right_x, right == 2 ? edge_mask : mask);
            flags = first >= second;
        }
        else if (orientation == 2)
        {
            fixed = right_x + right_delta;
            if ((sint32)fixed < (sint32)left_x)
                fixed = left_x;
            first = terrain_scan_align(fixed, mask);
            second = terrain_scan_align(right_x, mask);
            sub_800288FC(detail, first, second, row, 6);
            start = terrain_scan_align(left_x, left == 3 ? edge_mask : mask);
            fixed = right_x + right_delta;
            if ((sint32)fixed < (sint32)left_x)
                fixed = left_x;
            end = terrain_scan_align(fixed, mask);
            flags = first < second ? 0 : 2;
        }
        else
        {
            fixed = (sint32)previous_right < (sint32)left_x ? left_x : previous_right;
            first = terrain_scan_align(fixed, mask);
            second = terrain_scan_align(right_x, mask);
            sub_800288FC(detail, first, second, row, 10);
            start = terrain_scan_align(left_x, left == 3 ? edge_mask : mask);
            fixed = right_x - right_delta;
            if ((sint32)fixed < (sint32)left_x)
                fixed = left_x;
            end = terrain_scan_align(fixed, mask);
            flags = first < second ? 0 : 2;
        }
        sub_800288FC(detail, start, end, row, flags);
        previous_left = left_x;
        previous_right = right_x;
        if (detail == 2 || left != 3 || ((uint32)row & step) != 0)
        {
            left_x += left_delta;
            --left_rows;
        }
        if (detail == 2 || right != 2 || ((uint32)row & step) != 0)
        {
            right_x += right_delta;
            --right_rows;
        }
        row = (sint32)((uint32)row + step);
    }
    /* Caller S4=2 and camera-state S7=0..3 align to zero for an empty scan */
    if (detail != 0 && bounds[1] == bounds[3])
        sub_800288FC(detail, terrain_scan_align(left_x, mask), terrain_scan_align(right_x, mask), row, 4);
}

static sint32 terrain_truncate_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (sint32)value >> shift;
}

static sint16 terrain_project_extent(sint16 value, sint32 projection)
{
    sint32 numerator = value * 80;
    if (projection == 0)
        return (sint16)(numerator < 0 ? 1 : -1);
    return (sint16)(numerator / projection);
}

void sub_800290D8(void)
{
    SVECTOR left, right;
    sint16 bounds[8];
    sint32 camera_x, camera_z, extent, shift, detail, direction, projection, count;
    uint32 dimension, ordering, frame, first, second, third, red, green, blue;
    FUNCTION_MARKER(0x800290D8, "SLUS_005.10");
    camera_x = terrain_truncate_shift(r_u32(0x8006F6F4), 16);
    camera_z = terrain_truncate_shift(r_u32(0x8006F6FC), 16);
    direction = r_s16(0x8006F6E8);
    dimension = r_u32(0x800659DC);
    if (direction > 0)
        extent = terrain_truncate_shift(dimension, 1) + 16;
    else
        extent = terrain_truncate_shift(0 - dimension, 1) - 16;
    right.vx = (sint16)extent;
    left.vx = (sint16)-extent;
    direction = r_s16(0x8006F6E6);
    dimension = r_u32(0x800659E0);
    if (direction >= 0)
        dimension = 0 - dimension;
    dimension = (dimension + (dimension >> 31)) >> 1;
    right.vy = (sint16)dimension;
    left.vy = (sint16)(0 - dimension);
    left.vz = right.vz = (sint16)r_u16(0x800659D8);
    left.pad = right.pad = 0;
    SetRotMatrix(psx_addr(0x8006F6E0, 20));
    (void)sub_8004316C(&left, &left);
    (void)sub_8004316C(&right, &right);
    projection = r_s32(0x800659D8);
    left.vx = terrain_project_extent(left.vx, projection);
    left.vz = terrain_project_extent(left.vz, projection);
    right.vx = terrain_project_extent(right.vx, projection);
    right.vz = terrain_project_extent(right.vz, projection);
    first = r_u32(0x8006F6F4);
    second = r_u32(0x8006F6F8);
    w_u32(0x1F800004, terrain_truncate_shift(0 - first, 8));
    third = r_u32(0x8006F6FC);
    w_u32(0x1F800008, terrain_truncate_shift(0 - second, 8));
    w_u32(0x1F80000C, terrain_truncate_shift(0 - third, 8));
    SetRotMatrix(psx_addr(0x8006F680, 20));
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    SetColorMatrix(psx_addr(0x8005E994, 20));
    SetLightMatrix(psx_addr(0x8005E974, 20));
    red = r_u8(0x80065B54);
    green = r_u8(0x80065B55);
    blue = r_u8(0x80065B56);
    SetBackColor(red, green, blue);
    red = r_u8(0x80065B00);
    green = r_u8(0x80065B01);
    blue = r_u8(0x80065B02);
    SetFarColor(red, green, blue);
    ordering = r_u32(0x80065910);
    frame = r_u32(0x80065308);
    w_u32(0x1F800000, ordering + 256);
    w_u32(0x1F800014, 0x80092220 + frame * 32256);
    w_u32(0x1F800018, 0x8007A9A0 + frame * 40960);
    w_u32(0x1F80001C, 0x8008E9A0 + frame * 832);
    bounds[0] = (sint16)((uint32)camera_x + (right.vz > 0 ? 2 : 0xFFFFFFFF));
    bounds[1] = (sint16)((uint32)camera_z + (right.vx < 0 ? 2 : 0xFFFFFFFF));
    bounds[2] = (sint16)((uint32)camera_x + (left.vz < 0 ? 2 : 0xFFFFFFFF));
    bounds[3] = (sint16)((uint32)camera_z + (left.vx > 0 ? 2 : 0xFFFFFFFF));
    bounds[4] = (sint16)(((uint32)camera_x + (uint32)(left.vx >> 2) + (left.vz < 0 ? 2 : 0)) & 0xFFFE);
    bounds[5] = (sint16)(((uint32)camera_z + (uint32)(left.vz >> 2) + (left.vx > 0 ? 2 : 0)) & 0xFFFE);
    bounds[6] = (sint16)(((uint32)camera_x + (uint32)(right.vx >> 2) + (right.vz > 0 ? 2 : 0)) & 0xFFFE);
    bounds[7] = (sint16)(((uint32)camera_z + (uint32)(right.vz >> 2) + (right.vx < 0 ? 2 : 0)) & 0xFFFE);
    (void)SetFogNearFar(1280, 4096, r_s32(0x800659D8));
    sub_800289D8(0, bounds);
    (void)SetFogNearFar(10240, 20480, r_s32(0x800659D8));
    shift = 1;
    for (detail = 1; detail < 3; ++detail, --shift)
    {
        uint32 mask = 0 - (2 << detail), increment = 1 << (detail + 1);
        bounds[2] = bounds[4];
        bounds[3] = bounds[5];
        bounds[0] = bounds[6];
        bounds[1] = bounds[7];
        bounds[4] = (sint16)(((uint32)camera_x + (uint32)(left.vx >> shift) + (left.vz < 0 ? increment : 0)) & mask);
        bounds[5] = (sint16)(((uint32)camera_z + (uint32)(left.vz >> shift) + (left.vx > 0 ? increment : 0)) & mask);
        bounds[6] = (sint16)(((uint32)camera_x + (uint32)(right.vx >> shift) + (right.vz > 0 ? increment : 0)) & mask);
        bounds[7] = (sint16)(((uint32)camera_z + (uint32)(right.vz >> shift) + (right.vx < 0 ? increment : 0)) & mask);
        sub_800289D8(detail, bounds);
    }
    first = r_u32(0x1F800014);
    frame = r_u32(0x80065308);
    second = r_u32(0x1F800018);
    third = r_u32(0x1F80001C);
    count = (sint32)((first - 0x80092220 - frame * 32256) * 0xB6DB6DB7) >> 2;
    if (r_s32(0x80065B0C) < count)
        w_u32(0x80065B0C, count);
    count = (sint32)((second - 0x8007A9A0 - frame * 40960) * 0xCCCCCCCD) >> 3;
    if (r_s32(0x80065B24) < count)
        w_u32(0x80065B24, count);
    count = (sint32)((third - 0x8008E9A0 - frame * 832) * 0xC4EC4EC5) >> 2;
    if (r_s32(0x80065B28) < count)
        w_u32(0x80065B28, count);
}

uint32 sub_800255F4(uint32 x, uint32 z);
uint32 v8_native_vector_length_host(const sint32 *vector);
uint32 sub_80017160(void);
uint32 sub_8003CF90(uint32 mask, uint32 source, uint32 incoming_v1);
uint32 sub_8002036C(uint32 object, uint32 incoming_s1);
void sub_80045088(uint32 address);
uint32 sub_8001FCB4(uint32 object, uint32 time);
uint32 v8_native_terrain_call3(uint32 callback, uint32 object, uint32 mode, uint32 value);

void sub_8002131C(uint32 ticks)
{
    uint32 node = r_u32(0x80065A60), next = r_u32(node), object, callback;
    FUNCTION_MARKER(0x8002131C, "SLUS_005.10");
    while (next != 0)
    {
        object = r_u32(node + 8);
        if (object == 0)
            break;
        callback = r_u32(object + 100);
        if (callback == 0x8003A084u)
            (void)sub_8003A084(object, 0u, ticks, 0x801FFF90u);
        else if (callback == 0x8002B98Cu)
            (void)sub_8002B98C(object, 0u, ticks, 0x801FFEC8u);
        else if (callback == 0x8002BDD0u)
            (void)sub_8002BDD0(object, 0u, ticks, 0x801FFEC8u);
        else if (callback == 0x8003733Cu)
            (void)sub_8003733C(object, 0u, ticks, ticks);
        else if (callback == 0x80030F34u)
            (void)sub_80030F34(object, 0u, ticks, ticks);
        else if (callback != 0)
            (void)v8_native_terrain_call3(callback, object, 0, ticks);
        node = next;
        next = r_u32(node);
    }
}

void sub_80012980(void)
{
    uint32 resource;
    FUNCTION_MARKER(0x80012980, "SLUS_005.10");
    resource = r_u32(0x8006590C);
    if (resource != 0)
    {
        sub_80045088(resource);
        w_u32(0x8006590C, 0);
    }
}

uint32 sub_800212C4(uint32 time)
{
    uint32 node, next;
    FUNCTION_MARKER(0x800212C4, "SLUS_005.10");
    node = r_u32(0x80065A80);
    next = r_u32(node);
    while (next != 0)
    {
        (void)sub_8001FCB4(r_u32(node + 8), time & 0xFFFF);
        node = next;
        next = r_u32(node);
    }
    return node;
}

uint32 sub_8001FE8C(uint32 list, uint32 object)
{
    uint32 node = r_u32(list), next = r_u32(node), previous, free_tail;
    FUNCTION_MARKER(0x8001FE8Cu, "SLUS_005.10");
    while (next != 0u)
    {
        if (r_u32(node + 8u) == object)
        {
            previous = r_u32(node + 4u);
            next = r_u32(node);
            w_u32(next + 4u, previous);
            w_u32(previous, next);
            free_tail = r_u32(0x80065A78u);
            w_u32(0x80065A78u, node);
            w_u32(free_tail, node);
            w_u32(node + 4u, free_tail);
            w_u32(node, 0x80065A74u);
            w_u32(node + 8u, 0u);
            return 1u;
        }
        node = next;
        next = r_u32(node);
    }
    return 0u;
}

uint32 sub_80020890(uint32 object, uint32 delay)
{
    uint32 node, next, position, previous, deadline, ticks;
    FUNCTION_MARKER(0x80020890u, "SLUS_005.10");
    if ((r_u32(object) & 1u) != 0u)
        (void)sub_8001FE8C(0x80065AC0u, object);
    node = r_u32(0x80065A70u);
    ticks = r_u32(0x80065310u);
    next = r_u32(node);
    w_u32(next + 4u, 0x80065A70u);
    w_u32(0x80065A70u, next);
    w_u32(node + 8u, object);
    deadline = delay + ticks;
    w_u32(object, r_u32(object) | 1u);
    w_u32(node + 12u, deadline);
    position = r_u32(0x80065AC0u);
    next = r_u32(position);
    while (next != 0u && r_u32(position + 12u) < deadline)
    {
        position = next;
        next = r_u32(position);
    }
    previous = r_u32(position + 4u);
    w_u32(previous, node);
    w_u32(position + 4u, node);
    w_u32(node, position);
    w_u32(node + 4u, previous);
    return previous;
}

uint32 sub_80020120(uint32 list, uint32 mask)
{
    uint32 node = r_u32(list), next = r_u32(node), count = 0u, object, flags;
    FUNCTION_MARKER(0x80020120u, "SLUS_005.10");
    while (next != 0u)
    {
        object = r_u32(node + 8u);
        if ((sint16)r_u16(object + 6u) >= 32)
        {
            flags = r_u32(object);
            if ((flags & mask) != 0u && (flags & 0x8002u) == 0u)
                ++count;
        }
        node = next;
        next = r_u32(node);
    }
    return count;
}

uint32 sub_80020190(uint32 list, uint32 mask, uint32 index)
{
    uint32 node = r_u32(list), next = r_u32(node), object, flags;
    FUNCTION_MARKER(0x80020190u, "SLUS_005.10");
    while (next != 0u)
    {
        object = r_u32(node + 8u);
        if ((sint16)r_u16(object + 6u) >= 32)
        {
            flags = r_u32(object);
            if ((flags & mask) != 0u && (flags & 0x8002u) == 0u && --index == 0xFFFFFFFFu)
                return object;
        }
        node = next;
        next = r_u32(node);
    }
    return 0u;
}

uint32 sub_8003D0D0(uint32 mask, uint32 source)
{
    uint32 node = source, count = 0, product, index, object;
    FUNCTION_MARKER(0x8003D0D0, "SLUS_005.10");
    while (node != 0)
    {
        node = r_u32(node + 52);
        ++count;
    }
    product = sub_80017160() * count;
    index = (sint32)product >> 15;
    node = source;
    while (index-- != 0)
        node = r_u32(node + 52);
    object = sub_8003CF90(mask, node, product);
    if (object != 0)
    {
        w_u32(source, r_u32(source) | 0x8000);
        (void)sub_8002036C(object, object);
    }
    return object;
}

uint32 sub_800239C0(uint32 mask)
{
    uint32 result, random, count, source, limit;
    FUNCTION_MARKER(0x800239C0, "SLUS_005.10");
    limit = r_s16(0x800658EA);
    count = r_u32(0x80065A10);
    result = count < limit;
    while (result != 0)
    {
        random = sub_80017160();
        count = sub_80020120(0x80065A50, mask);
        source = sub_80020190(0x80065A50, mask, (sint32)(random * count) >> 15);
        result = sub_8003D0D0(mask, source);
        if (result == 0)
            break;
        count = r_u32(0x80065A10);
        limit = r_s16(0x800658EA);
        ++count;
        w_u32(0x80065A10, count);
        result = count < limit;
    }
    return result;
}

uint32 sub_80023A60(void)
{
    uint32 result, mask, random, count, source, limit;
    FUNCTION_MARKER(0x80023A60, "SLUS_005.10");
    limit = r_s16(0x800658EC);
    count = r_u32(0x80065AAC);
    result = count < limit;
    while (result != 0)
    {
        mask = 0x780000;
        if (r_s8(0x80065319) == 3)
        {
            limit = r_s16(0x800658EE);
            count = r_u32(0x800659EC);
            if (count >= limit)
                mask = 0x380000;
        }
        if (mask == 0x780000 && (sub_80017160() & 3) == 0)
            mask = 0x380000;
        random = sub_80017160();
        count = sub_80020120(0x80065A50, mask);
        source = sub_80020190(0x80065A50, mask, (sint32)(random * count) >> 15);
        result = sub_8003D0D0(mask, source);
        if (result == 0)
            break;
        count = r_u32(0x80065AAC);
        limit = r_s16(0x800658EC);
        ++count;
        w_u32(0x80065AAC, count);
        result = count < limit;
    }
    return result;
}

static void setup_missing(const char *name)
{
    V8_DEBUG_FPRINTF(stderr, "Missing gameplay setup dependency %s\n", name);
    abort();
}

uint32 sub_80016AAC(uint32 first, uint32 second)
{
    sint32 delta[3];
    uint32 i, first_component, second_component;
    FUNCTION_MARKER(0x80016AAC, "SLUS_005.10");
    for (i = 0; i < 3; ++i)
    {
        first_component = r_u32(first + i * 4);
        second_component = r_u32(second + i * 4);
        delta[i] = (sint32)(first_component - second_component);
    }
    return v8_native_vector_length_host(delta);
}

uint32 sub_80023B40(void);
uint32 sub_80021F30(uint32 record);
uint32 sub_8002D44C(uint32 object);
uint32 sub_800129E8(uint32 player, const char *message);

static sint32 setup_format_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = (uint32 *)context;
    if (state[1] != 0 || kind != PSX_FORMAT_STRING_REFERENCE)
        return 0;
    state[1] = 1;
    argument->value = state[0];
    argument->reference = xport_guest_ref(state[0]);
    return 1;
}

static void setup_announce(char *message, uint32 name)
{
    static const char format[] = "%s approaching...";
    uint32 i, length, arguments[2];
    /* Bound formatting before the original saved ABI slots */
    for (i = 0; i < sizeof(format); ++i)
        if (r_u8(0x800104C8 + i) != (uint8)format[i])
            setup_missing("80023D00 modified announcement format");
    for (i = 0; i < 3; ++i)
        if (r_u32(0x80065214 + i * 4) != 0)
            setup_missing("80023D00 modified announcement defaults");
    if (name != 0)
    {
        for (length = 0; length < 57; ++length)
            if (r_u8(name + length) == 0)
                break;
        if (length == 57)
            setup_missing("80023D00 announcement writes saved ABI slots");
    }
    arguments[0] = name;
    arguments[1] = 0;
    (void)psx_format_arguments(xport_host_ref(message), xport_guest_ref(0x800104C8), xport_guest_ref(0x80065214), setup_format_argument, arguments);
}

uint32 sub_80023D00(void)
{
    uint32 frame[0x108 / 4], count = 0, active = 0;
    uint32 mask = 0x7E000000, needed = 0, limit, node, next, object, i, result;
    uint32 flags, distance, target, other, state, sum, x, z, queued, queued_raw;
    FUNCTION_MARKER(0x80023D00, "SLUS_005.10");
    frame[0xD8 / 4] = 0;
    limit = (r_u32(0x80065908) & 0x1000) != 0 ? 3 : ((sint8)r_u8(0x8006531A) != 0 ? 2 : 1);
    result = r_u32(0x80065AE8);
    state = (uint32)(sint32)(sint8)r_u8(0x80065319);
    w_u32(0x80065AE8, result + 1);
    if (state == 1 || state == 4)
        (void)sub_80023B40();
    node = r_u32(0x80065A18);
    next = r_u32(node);
    while (next != 0)
    {
        object = r_u32(node + 8);
        if (r_u8(object + 4) != 2)
            goto advance;
        if ((sint16)r_u16(object + 6) < 0)
        {
            if (r_u32(object + 280) == 0)
                needed = 1;
            for (i = 0; i < 3; ++i)
            {
                other = r_u32(object + 272 + i * 4);
                if (other != 0)
                {
                    uint32 maximum = r_u16(other + 14);
                    if (r_u16(other + 12) >= 2 * maximum)
                        mask &= ~(0x01000000u << ((uint32)(sint32)(sint8)r_u8(other + 8) & 31));
                }
            }
            goto advance;
        }
        if (r_u16(object + 12) == 0)
            goto count_alive;
        flags = r_u32(object);
        if ((flags & 0x02000000) != 0)
            goto count_alive;
        if ((sint16)r_u16(object + 24) < 0)
        {
            w_u32(object + 152, r_u32(object + 152) + 0x10000);
            goto count_alive;
        }
        if ((flags & 0x200000) != 0)
        {
            uint32 outside;
            x = r_u32(object + 36);
            outside = x < r_u32(0x80065B34) || r_u32(0x80065B38) < x;
            if (outside == 0)
            {
                z = r_u32(object + 44);
                outside = z < r_u32(0x80065B3C) || r_u32(0x80065B40) < z || (sint16)r_u16(sub_800255F4(x, z) + 22) == 7;
            }
            if (outside != 0)
            {
                if ((sint8)r_u8(object + 8) != 1 || (r_u32(0x80065AE8) & 3) == 0)
                {
                    uint32 source = sub_80021DB0(object + 36), words[4], group, j, y, direction;
                    for (group = 0; group < 2; ++group)
                    {
                        for (j = 0; j < 4; ++j)
                            words[j] = r_u32(source + 16 + group * 16 + j * 4);
                        for (j = 0; j < 4; ++j)
                            w_u32(object + 16 + group * 16 + j * 4, words[j]);
                    }
                    y = r_u32(object + 40);
                    direction = (uint32)(sint32)r_s16(object + 20);
                    w_u8(object + 8, 1);
                    flags = r_u32(object);
                    w_u32(object, flags | 0x20);
                    w_u32(object + 40, y - 0x8000);
                    w_u32(object + 128, (uint32)((sint32)(direction * 4577) / 32));
                    w_u32(object + 132, 0);
                    direction = (uint32)(sint32)r_s16(object + 32);
                    w_u32(object + 136, (uint32)((sint32)(direction * 4577) / 32));
                    w_u32(object + 144, 0);
                    w_u32(object + 148, 0);
                    w_u32(object + 152, 0);
                    goto count_alive;
                }
            }
        }
        state = (uint32)(sint32)(sint8)r_u8(object + 8);
        if (state == 1 || state == 4)
            goto count_alive;
        target = r_u32(0x80065AD4);
        distance = sub_80016AAC(target + 36, object + 36);
        if ((sint8)r_u8(0x80065319) == 4)
        {
            other = sub_80016AAC(r_u32(0x80065AD8) + 36, object + 36);
            if (other < distance)
            {
                distance = other;
                target = r_u32(0x80065AD8);
            }
            else
                target = r_u32(0x80065AD4);
        }
        else
            target = r_u32(0x80065AD4);
        w_u32(object + 228, target);
        sum = r_u16(object + 172) * 3 / 4;
        other = (uint32)(sint32)r_s16(object + 166);
        if ((sint32)sum < (sint32)other && (sint32)r_u32(object + 140) < 457)
        {
            result = r_u16(object + 172);
            w_u8(object + 178, 255);
            w_u16(object + 164, 0);
            w_u8(object + 8, 0);
            w_u16(object + 166, result >> 2);
            goto check_pickup;
        }
        state = (uint32)(sint32)r_s8(object + 8);
        if (state == 0 || (state == 2 && distance > 0x1F4000))
        {
            w_u8(object + 8, 3);
            w_u16(object + 232, 0);
            goto enqueue;
        }
        if (r_u32(object + 276) != 0)
        {
            uint32 left = r_u32(object + 236), right = r_u32(object + 244), middle;
            sum = r_u16(left + 12);
            middle = r_u32(object + 240);
            other = r_u16(right + 12);
            sum += r_u16(middle + 12);
            sum += other;
            if ((sint32)r_u16(object + 12) < (sint32)sum)
            {
                if (state == 2)
                    ++active;
                else
                    goto enqueue;
                goto check_pickup;
            }
        }
        if (state == 2)
        {
            w_u8(object + 8, 3);
            w_u16(object + 232, 0);
        }
        goto check_pickup;
    enqueue:
        if (count >= 26)
            setup_missing("80023D00 candidate writes saved ABI slots");
        frame[4 + count * 2] = object;
        frame[5 + count * 2] = distance;
        ++count;
    check_pickup:
        if (r_u32(object + 272) == 0)
            needed = 1;
    count_alive:
        if ((r_u32(object) & 0x4000) != 0 || r_u16(object + 12) != 0)
            ++frame[0xD8 / 4];
    advance:
        node = next;
        next = r_u32(node);
    }
    if (needed != 0)
        (void)sub_800239C0(mask != 0 ? mask : 0x7F000000);
    (void)sub_80023A60();
    result = (sint32)active < (sint32)limit;
    if ((uint32)(r_u8(0x80065319) - 2) < 2)
        return result;
    if ((sint32)active < (sint32)limit)
    {
        uint32 swapped;
        do
        {
            swapped = 0;
            for (i = 0; i + 1 < count; ++i)
            {
                if (frame[7 + i * 2] < frame[5 + i * 2])
                {
                    uint32 first = frame[4 + i * 2], second = frame[5 + i * 2];
                    frame[0x90 / 4] = first;
                    frame[0x94 / 4] = second;
                    first = frame[6 + i * 2];
                    second = frame[7 + i * 2];
                    frame[4 + i * 2] = first;
                    frame[5 + i * 2] = second;
                    first = frame[0x90 / 4];
                    second = frame[0x94 / 4];
                    frame[6 + i * 2] = first;
                    frame[7 + i * 2] = second;
                    swapped = 1;
                    break;
                }
            }
        } while (swapped != 0);
        for (i = 0; (sint32)active < (sint32)limit; ++i)
        {
            result = i < count;
            if (i >= count)
                break;
            ++active;
            w_u8(frame[4 + i * 2] + 8, 2);
            result = (sint32)active < (sint32)limit;
        }
    }
    if (frame[0xD8 / 4] == 0)
    {
        result = r_u32(0x80065928);
        if (result == 0)
        {
            queued = 0;
            queued_raw = 0;
            if (r_s8(0x80065319) == 0)
            {
                state = (uint32)(sint32)r_s8(0x80065ACC);
                queued_raw = r_u8(0x80065ACC);
                queued = (sint32)state < 0;
            }
            if (queued != 0)
            {
                uint32 spawn_flags, difficulty, health, part, name;
                char *message = (char *)frame + 0x98;
                w_u8(0x80065ACC, queued_raw & 127);
                target = sub_80021F30(0x80065ACC);
                (void)sub_8002036C(target, target);
                spawn_flags = r_u32(target);
                w_u8(target + 8, 1);
                difficulty = (uint32)(sint32)r_s8(0x8006531A);
                w_u32(target, spawn_flags | 0x40000);
                if (difficulty != 0)
                {
                    health = r_u16(target + 12);
                    health = difficulty == 2 ? health << 1 : (health * 3) >> 1;
                    (void)sub_8002E604(target, health);
                }
                for (i = 0; i < 3; ++i)
                {
                    part = r_u32(target + 272 + i * 4);
                    if (r_s8(part + 8) == 6)
                        w_u16(part + 12, r_u16(part + 12) << 1);
                }
                state = (uint32)(sint32)r_s8(0x80065ACC);
                name = r_u32(0x800567EC + (state << 3));
                setup_announce(message, name);
                sub_8002D44C(target);
                return sub_800129E8(0, message);
            }
            target = r_u32(r_u32(0x80065AD4) + 224);
            flags = r_u32(target);
            w_u32(0x80065328, 1);
            w_u32(0x80065928, 1);
            result = 0x20000;
            w_u32(target, flags | result);
        }
    }
    return result;
}

SVECTOR *v8_native_4316C_host(const SVECTOR *source, SVECTOR *destination)
{
    return sub_8004316C(source, destination);
}
