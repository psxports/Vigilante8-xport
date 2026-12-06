#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "game_text.h"
#include "game.h"
#include "psx_gpu.h"
#include "game_diagnostics.h"
#include "asset_stream.h"

TEXTURE hud_texs[2];
HUD_MESSAGE hud_messages[3];

static MODEL *hud_marker_models[4];
static MODEL *hud_indicator_model;

static uint32 hud_message_set(HUD_MESSAGE *message, const char *text, uint32 x, uint32 y)
{
    size_t len;
    FUNCTION_MARKER(0x80019CBCu, "SLUS_005.10");
    len = strlen(text);
    XASSERT(len < sizeof(message->text));
    if (len >= sizeof(message->text))
        game_fatal("HUD message exceeds its text buffer");
    memcpy(message->text, text, len + 1u);
    message->elapsed = 0u;
    message->lifetime = 512;
    message->x = (sint16)x;
    message->y = (sint16)y;
    return 512u;
}

uint32 hud_message_show_at(const char *text, uint32 player, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x800129ACu, "SLUS_005.10");
    XASSERT(player < 3u);
    if (player >= 3u)
        abort();
    return hud_message_set(&hud_messages[player], text, x, y);
}

uint32 hud_message_center(uint32 player, const char *text)
{
    uint32 width, viewport, y;
    uint32 x;
    FUNCTION_MARKER(0x800129E8u, "SLUS_005.10");
    XASSERT(player < 3u);
    if (player >= 3u)
        abort();
    width = font_word_width(main_font, text);
    viewport = player != 0u ? camera_view.width : 320u;
    x = (sint32)(viewport - width) / 2;
    if (player != 0u)
        y = ((sint32)camera_view.height / 2);
    else
        y = video_state.split_layout == 2u ? 152u : 120u;
    return hud_message_set(&hud_messages[player], text, x, y);
}

uint32 hud_message_draw(HUD_MESSAGE *message, FONT *font, uint32 *ordering, uint32 ticks)
{
    sint32 lifetime;
    sint32 offset;
    sint32 remaining;
    uint32 x;
    uint32 y;
    uint32 intensity, elapsed, cursor;
    uint8 *pos, saved_byte0, saved_byte1;
    FUNCTION_MARKER(0x80019D10u, "SLUS_005.10");
    lifetime = message->lifetime;
    if (lifetime == 0)
        return 0u;
    intensity = lifetime * 2 < 128 ? lifetime * 2 : 128;
    offset = (sint16)message->elapsed;
    cursor = message->elapsed;
    offset /= 4;
    XASSERT(offset >= 0 && offset < (sint32)sizeof(message->text) - 1);
    if (offset < 0 || (uint32)offset >= sizeof(message->text) - 1u)
        game_fatal("HUD message reveal exceeds its text buffer");
    pos = message->text + offset;
    saved_byte0 = pos[0];
    saved_byte1 = pos[1];
    pos[0] = (cursor & 2u) != 0u ? 95u : 0u;
    pos[1] = 0u;
    font->tint.r = (uint8)intensity;
    font->tint.g = (uint8)intensity;
    font->tint.b = (uint8)intensity;
    x = message->x;
    y = message->y;
    font_attach_text(font, message->text, x, y, ordering);
    pos[0] = saved_byte0;
    pos[1] = saved_byte1;
    elapsed = message->elapsed;
    lifetime = message->lifetime;
    remaining = lifetime - ticks;
    message->elapsed = (uint16)(elapsed + ticks);
    message->lifetime = (sint16)(remaining > 0 ? remaining : 0);
    return 1u;
}

typedef struct HUD_LAYOUT
{
    XY frame[4];
    uint32 auxiliary;
} HUD_LAYOUT;

typedef struct HUD_TARGET_PACKET
{
    SPRITE_PACKET icon;
    TILE r;
    TILE g;
} HUD_TARGET_PACKET;

/* composite commands retain draw-mode, sprite and merged NOP words */
typedef struct HUD_PACKETS
{
    HUD_TARGET_PACKET target[2];
    SPRITE_PACKET frame[2][4];
    SPRITE_PACKET status[3][2];
    SPRITE_PACKET sel[3][2];
    SPRITE_PACKET unselected[3][2];
    SPRITE_PACKET health[2];
    TILE radar[64];
    SPRITE_PACKET ammo[2];
    DR_TPAGE mode[2];
} HUD_PACKETS;

static HUD_PACKETS hud_packets;
static uint32 *hud_frame_tail[2];
static uint32 hud_radar_cursor;
static uint8 hud_health_v;

static const HUD_LAYOUT hud_layouts[6] = {{{{0x0014011Du}, {0x00140010u}, {0x0014006Au}, {0x00C50010u}}, 0x00CC0102u}, {{{0x0014011Du}, {0x00140010u}, {0x0014006Au}, {0x00C50010u}}, 0x00CC0102u}, {{{0x0010011Du}, {0x00100010u}, {0x0010006Au}, {0x005D0010u}}, 0x00640102u}, {{{0x0004011Du}, {0x00040010u}, {0x0004006Au}, {0x00510010u}}, 0x00580102u}, {{{0x0010008Cu}, {0x00100008u}, {0x00100042u}, {0x00C90008u}}, 0x00D00066u}, {{{0x00100088u}, {0x00100004u}, {0x0010003Eu}, {0x00C90004u}}, 0x00D00062u}};

static const uint8 hud_marker_model_idxs[4] = {11, 10, 12, 12};

void hud_reset(void)
{
    memset(hud_texs, 0, sizeof(hud_texs));
    memset(hud_messages, 0, sizeof(hud_messages));
    memset(&hud_packets, 0, sizeof(hud_packets));
    memset(hud_frame_tail, 0, sizeof(hud_frame_tail));
    hud_radar_cursor = 0u;
    hud_health_v = 0u;
}

static uint32 *hud_merge_frame(SPRITE_PACKET *packets, uint32 count)
{
    uint32 *cursor = &packets[0].page.tag, *next;
    uint32 idx;
    sint32 limit = count - 1u;
    FUNCTION_MARKER(0x80018D64u, "SLUS_005.10");
    for (idx = 0u; (sint32)idx < limit; ++idx)
    {
        next = (uint32 *)((uint8 *)cursor + ((*cursor >> 24u) + 1u) * sizeof(*cursor));
        if (MargePrimNative(cursor, next) < 0)
        {
            setaddr(cursor, next);
            cursor = next;
        }
    }
    return cursor;
}

static uint32 hud_build_target_packet(SPRITE_PACKET *packet)
{
    DR_TPAGE *mode = &packet->page;
    SPRT *spr = &packet->spr;
    FUNCTION_MARKER(0x80018BD0u, "SLUS_005.10");
    setlen(mode, 1);
    setlen(spr, 4);
    mode->code[0] = 0xE1000400u;
    spr->rgbc.code = 101u;
    return MargePrimNative(&packet->page.tag, &packet->spr.tag);
}

static void hud_initialize_packets(void)
{
    static const uint8 used_slots[] = {0, 1, 2, 3, 12, 13, 6, 5, 7};
    uint32 offsets[14], bytes = 0u;
    uint8 *data = asset_read_file("HUD\\HUD.TBL", &bytes);
    TEXTURE tex, sel_tex;
    TEXTURE *global_tex;
    SPRT *spr, *other;
    DR_TPAGE *mode;
    TILE *tile, *r, *g;
    SPRITE_PACKET *packet;
    HUD_TARGET_PACKET *target;
    uint32 idx;
    uint8 tex_byte;
    if (data == NULL || bytes < 4u + sizeof(offsets))
        game_fatal("Invalid HUD texture table");
    memcpy(offsets, data + 4u, sizeof(offsets));
    for (idx = 0u; idx < sizeof(used_slots) / sizeof(used_slots[0]); ++idx)
        if (offsets[used_slots[idx]] > bytes)
            game_fatal("Invalid HUD texture offset");
    if (!gpu_register_packet_range(&hud_packets, sizeof(hud_packets)))
        game_fatal("Cannot register HUD packets");
    for (idx = 0u; idx < 4u; ++idx)
    {
        tex_load_data(data + offsets[idx], bytes - offsets[idx], &tex);
        packet = &hud_packets.frame[0][idx];
        (void)spr_build_packet(packet, &tex);
        spr = &packet->spr;
        spr->rgbc.code |= 2u;
    }
    memcpy(hud_packets.frame[1], hud_packets.frame[0], sizeof(hud_packets.frame[0]));
    hud_frame_tail[0] = hud_merge_frame(hud_packets.frame[0], 4u);
    hud_frame_tail[1] = hud_merge_frame(hud_packets.frame[1], 4u);
    global_tex = &hud_texs[0];
    tex_load_data(data + offsets[12], bytes - offsets[12], global_tex);
    global_tex->page |= 0x20u;
    packet = &hud_packets.ammo[0];
    (void)spr_build_packet(packet, global_tex);
    spr = &packet->spr;
    tex_byte = hud_texs[0].uv.u;
    spr->h = 16;
    spr->rgbc.code |= 2u;
    spr->p[0].uv.u = tex_byte;
    memcpy(&hud_packets.ammo[1], packet, sizeof(hud_packets.ammo[0]));
    global_tex = &hud_texs[1];
    tex_load_data(data + offsets[13], bytes - offsets[13], global_tex);
    global_tex->page |= 0x20u;
    for (idx = 0u; idx < 3u; ++idx)
    {
        packet = &hud_packets.status[idx][0];
        (void)spr_build_packet(packet, global_tex);
        spr = &packet->spr;
        spr->rgbc.code |= 2u;
        tex_byte = spr->p[0].uv.v;
        spr->h = 16;
        spr->p[0].uv.v = (uint8)(tex_byte + idx * 16u);
        memcpy(&hud_packets.status[idx][1], packet, sizeof(hud_packets.status[idx][0]));
    }
    for (idx = 0u; idx < 64u; ++idx)
    {
        tile = &hud_packets.radar[idx];
        setlen(tile, 3);
        tile->rgbc.code = 96u;
        tile->wh = 0x00020002u;
    }
    tex_load_data(data + offsets[6], bytes - offsets[6], &tex);
    tex_load_data(data + offsets[5], bytes - offsets[5], &sel_tex);
    tex.page |= 0x20u;
    sel_tex.page |= 0x20u;
    for (idx = 0u; idx < 3u; ++idx)
    {
        packet = &hud_packets.unselected[idx][0];
        (void)spr_build_packet(packet, &tex);
        (void)spr_build_packet(&hud_packets.sel[idx][0], &sel_tex);
        spr = &packet->spr;
        other = &hud_packets.sel[idx][0].spr;
        spr->rgbc.code |= 2u;
        other->rgbc.code |= 2u;
        memcpy(&hud_packets.unselected[idx][1], packet, sizeof(hud_packets.unselected[idx][0]));
        memcpy(&hud_packets.sel[idx][1], &hud_packets.sel[idx][0], sizeof(hud_packets.sel[idx][0]));
    }
    tex_load_data(data + offsets[7], bytes - offsets[7], &tex);
    tex.page |= 0x20u;
    packet = &hud_packets.health[0];
    (void)spr_build_packet(packet, &tex);
    spr = &packet->spr;
    tex_byte = tex.uv.v;
    spr->rgbc.code |= 2u;
    memcpy(&hud_packets.health[1], packet, sizeof(hud_packets.health[0]));
    hud_health_v = tex_byte;
    free(data);
    tex_forget_src();
    target = &hud_packets.target[0];
    hud_build_target_packet(&target->icon);
    spr = &target->icon.spr;
    r = &target->r;
    g = &target->g;
    setlen(r, 3);
    r->rgbc.code = 96u;
    g->rgbc.code = 96u;
    setlen(g, 3);
    r->rgbc.r = 255u;
    r->rgbc.g = 0u;
    r->rgbc.b = 0u;
    g->rgbc.g = 255u;
    g->rgbc.r = 0u;
    g->rgbc.b = 0u;
    g->h = 2;
    r->h = 2;
    spr->rgbc.code |= 2u;
    (void)MargePrimNative(&r->tag, &g->tag);
    (void)MargePrimNative(&target->icon.page.tag, &r->tag);
    memcpy(&hud_packets.target[1], target, sizeof(hud_packets.target[0]));
    mode = &hud_packets.mode[0];
    setlen(mode, 1);
    mode->code[0] = 0xE1000400u;
    mode = &hud_packets.mode[1];
    setlen(mode, 1);
    mode->code[0] = 0xE1000400u;
}

static sint32 hud_divide(sint32 val, sint32 denominator)
{
    if (denominator == 0)
        return val < 0 ? 1 : -1;
    if (val == (-2147483647 - 1) && denominator == -1)
        return val;
    return val / denominator;
}

static void hud_add_packet(uint32 *ordering, void *packet)
{
    AddPrim(ordering, packet);
}

static sint32 hud_ammo_argument(void *context, PsxFormatArgumentKind kind, PsxFormatArgument *argument)
{
    uint32 *state = context;
    if (state[1] != 0 || kind != PSX_FORMAT_SIGNED_WORD)
        return 0;
    state[1] = 1;
    argument->value = state[0];
    return 1;
}

static void hud_ammo_text(uint8 *dst, uint32 count)
{
    static const char expected[] = "%02i";
    uint32 arguments[2] = {count, 0};
    (void)psx_format_arguments(xport_host_ref(dst), xport_host_ref((void *)expected), xport_host_ref((void *)text_format_defaults), hud_ammo_argument, arguments);
}

static void hud_draw_target_model(const sint32 *pos, uint32 radius, MODEL *model, const MATRIX *matrix, uint32 scale, uint32 *ordering)
{
    FUNCTION_MARKER(0x8002B610u, "SLUS_005.10");
    VECTOR3 point;
    uint32 x;
    uint32 y;
    uint32 z;
    sint32 bound;
    uint32 trig_phase;
    sint32 product;
    sint32 coefficient, c, s;
    MATRIX marker = {0};
    matrix_transform_long(matrix, pos, point.v);
    x = (sint32)(point.v[0] * scale) >> 8;
    y = (sint32)(point.v[1] * scale) >> 8;
    z = (sint32)(point.v[2] * scale) >> 8;
    marker.t[0] = x;
    marker.t[1] = y;
    marker.t[2] = z;
    bound = z * 160;
    if ((sint32)((x - radius) << 8) >= bound)
        return;
    if ((sint32)((-z) * 160) >= (sint32)((x + radius) << 8))
        return;
    bound = z * 120;
    if ((sint32)((y - radius) << 8) >= bound)
        return;
    if ((sint32)((-z) * 120) >= (sint32)((y + radius) << 8))
        return;
    trig_phase = ((scale << 5) & 0x3FE0) >> 2;
    coefficient = (sint16)rcos(trig_phase);
    product = coefficient * radius;
    c = product / 1048576;
    marker.m[1][1] = c;
    marker.m[0][0] = c;
    coefficient = (sint16)rsin(trig_phase);
    product = coefficient * radius;
    s = product / 1048576;
    marker.m[1][0] = s;
    marker.m[0][1] = -s;
    marker.m[2][2] = 4096;
    model_draw(model, &marker, ordering);
}

uint32 hud_load_assets(void)
{
    uint8 *allocation;
    uint32 idx, header[2], remaining = 0u;
    RESOURCE *resource, *model_asset;
    MODEL *model;
    uint32 tex_byte, model_idx;
    sint8 mode;
    uint32 weapon = 0xFFFFFFFFu;
    FUNCTION_MARKER(0x8002A598u, "SLUS_005.10");
    hud_initialize_packets();
    for (idx = 0u; idx < 4u; ++idx)
    {
        model_asset = resource_library[13u];
        model_idx = hud_marker_model_idxs[idx];
        model = model_create_from_table(model_asset, model_idx);
        hud_marker_models[idx] = model;
        model->flags |= 2u;
    }
    FONT *level_font_instance = font_load_file("HUD\\Font.FNT", 34u);
    level_font = level_font_instance;
    (void)asset_open_stream("HUD\\Arms.exp");
    (void)asset_read_chunk(header, &remaining);
    remaining = header[1];
    while (remaining != 0u)
    {
        allocation = asset_read_chunk(header, &remaining);
        if (allocation != 0u)
            (void)free(allocation);
        else if (header[0] == 0x46424F58u)
        {
            ++weapon;
            if (weapon == (uint32)(sint32)(sint8)match_state.cars[0])
            {
                resource = resource_read_stream(header[1], 1u);
                mode = match_state.mode;
                resource_library[16] = resource;
                if (mode < 3)
                {
                    hud_indicator_model = model_create_from_table(resource, 0u);
                    break;
                }
                tex_byte = ((sint8)match_state.mode < 3);
                if (tex_byte == 0u && weapon == (uint32)(sint32)(sint8)match_state.cars[1])
                    resource_library[17] = resource;
            }
            else if ((sint8)match_state.mode >= 3 && weapon == (uint32)(sint32)(sint8)match_state.cars[1])
            {
                resource = resource_read_stream(header[1], 1u);
                resource_library[17] = resource;
            }
            else
                (void)asset_seek_stream(header[1], 1u);
        }
        else
            (void)asset_seek_stream(header[1], 1u);
    }
    return asset_close_stream();
}

uint32 hud_release_assets(void)
{
    uint32 idx;
    FUNCTION_MARKER(0x8002ACCC, "SLUS_005.10");
    model_destroy(hud_indicator_model);
    hud_indicator_model = NULL;
    for (idx = 0; idx < 4; ++idx)
    {
        model_destroy(hud_marker_models[idx]);
    }
    return font_destroy(level_font);
}

static void hud_draw_radar(const VEHICLE *player, uint32 *ordering, sint32 x, sint32 y)
{
    OBJECT_NODE *node, *next;
    const OBJECT *base = &player->rigid.object;
    FUNCTION_MARKER(0x8002AD30, "SLUS_005.10");
    node = object_active.head.next;
    next = node->next;
    while (next != 0)
    {
        OBJECT *object = node->object;
        if (object != base && object->kind != 3 && (object->flags & 0x4000) != 0)
        {
            sint32 dx;
            sint32 dz;
            sint32 distance;
            sint32 tx;
            sint32 ty;
            uint32 basis_x;
            uint32 basis_z;
            uint32 cursor, color;
            const OBJECT *target;
            TILE *packet;
            dx = (object->pos.x - (uint32)base->transform.t[0]);
            cursor = (hud_radar_cursor + 1u) & 63u;
            hud_radar_cursor = cursor;
            packet = &hud_packets.radar[cursor];
            dx /= 131072;
            dz = (object->pos.z - (uint32)base->transform.t[2]);
            dz /= 131072;
            distance = (dx * (uint32)dx + dz * (uint32)dz);
            if (distance >= 730)
            {
                uint32 scale = hud_divide(110592, SquareRoot0(distance));
                dx = (sint32)(dx * scale) / 4096;
                dz = (sint32)(dz * scale) / 4096;
            }
            target = player->target.object;
            color = 0x600000FF;
            if (target == object)
                color = 0x6000FF00;
            else if (object->id < 0 && (sint8)match_state.mode == 4)
                color = 0x60808080;
            packet->rgbc.rgbc = color;
            basis_x = base->transform.m[0][0];
            basis_z = base->transform.m[2][0];
            tx = (basis_x * dx + basis_z * dz);
            packet->p[0].x = (sint16)(x + (uint32)(tx / 4096));
            basis_x = base->transform.m[0][2];
            basis_z = base->transform.m[2][2];
            ty = (basis_x * dx + basis_z * dz);
            packet->p[0].y = (sint16)(y - (uint32)(ty / 4096));
            hud_add_packet(ordering, packet);
        }
        node = next;
        next = next->next;
    }
}

static uint32 hud_update_target_tex(SPRITE_PACKET *packet, const TEXTURE *tex)
{
    DR_TPAGE *mode = &packet->page;
    SPRT *spr = &packet->spr;
    FUNCTION_MARKER(0x80018CB8u, "SLUS_005.10");
    mode->code[0] = (tex->page & 0x9FFu) | 0xE1000400u;
    spr->p[0].attr = tex->clut;
    spr->w = tex->width;
    spr->h = tex->height;
    spr->p[0].uv = tex->uv;
    return tex->uv.uv;
}

uint32 hud_draw(const VEHICLE *player, uint32 view, uint32 *ordering)
{
    uint8 text[16];
    const HUD_LAYOUT *layout;
    SPRITE_PACKET *packet;
    HUD_TARGET_PACKET *target_packet;
    uint32 *tail;
    SPRT *prim;
    TILE *r, *g;
    uint32 idx, sel, i, val, kind;
    const OBJECT *base = &player->rigid.object;
    OBJECT *weapon, *target;
    const OBJECT *body0, *body1, *body2;
    const OBJECT_HANDLER *callback;
    const TEXTURE *spr;
    FONT *font;
    uint32 count = 0, offset = 0, timer;
    uint32 a, b, c, health, maximum, damage, width, head, tag;
    sint32 x, y, bar;
    FUNCTION_MARKER(0x8002AF98, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2u && view < 6u);
    if (idx >= 2u || view >= 6u)
        abort();
    layout = &hud_layouts[view];
    sel = player->controls.sel_weapon;
    weapon = player->nodes[VEHICLE_NODE_WEAPON_0 + sel];
    for (i = 0; i < 4; ++i)
    {
        prim = &hud_packets.frame[idx][i].spr;
        prim->p[0].xy.x = layout->frame[i].x;
        prim->p[0].xy.y = layout->frame[i].y;
    }
    if (weapon != 0)
    {
        hud_ammo_text(text, weapon->health);
        callback = weapon->handler;
        kind = object_event(callback, weapon, 13, NULL);
        idx = video_state.ot_buffer_idx;
        val = hud_texs[0].uv.uv;
        packet = &hud_packets.ammo[idx];
        packet->spr.p[0].uv.v = (uint8)((val >> 8) + (kind << 4));
        idx = video_state.ot_buffer_idx;
        val = (uint16)layout->frame[2].x;
        packet = &hud_packets.ammo[idx];
        packet->spr.p[0].xy.x = (sint16)(val + 2);
        packet->spr.p[0].xy.y = (sint16)((uint16)layout->frame[2].y + 12);
        hud_add_packet(ordering, packet);
        font = level_font;
        x = layout->frame[2].x;
        y = layout->frame[2].y;
        (void)font_attach_text(font, text, x + 52, y + 12, ordering);
    }
    for (i = 0; i < 3; ++i)
    {
        if (player->nodes[VEHICLE_NODE_WEAPON_0 + i] != 0)
        {
            sel = player->controls.sel_weapon;
            idx = video_state.ot_buffer_idx;
            packet = i == sel ? &hud_packets.sel[i][idx] : &hud_packets.unselected[i][idx];
            packet->spr.p[0].xy.x = (sint16)((uint16)layout->frame[2].x + 1 + i * 16);
            packet->spr.p[0].xy.y = (sint16)((uint16)layout->frame[2].y - 2);
            hud_add_packet(ordering, packet);
        }
    }
    for (i = 0u; i < 3u; ++i)
    {
        timer = player->timer[i];
        if (timer != 0)
        {
            idx = video_state.ot_buffer_idx;
            if ((sint32)view < 4)
            {
                val = (uint16)layout->frame[0].x;
                offset += 24;
                prim = &hud_packets.status[i][idx].spr;
                prim->p[0].xy.x = (sint16)(val - offset);
                val = (uint16)layout->frame[0].y;
                ++count;
            }
            else
            {
                prim = &hud_packets.status[i][idx].spr;
                prim->p[0].xy.x = view == 4 ? 8 : 128;
                idx = video_state.ot_buffer_idx;
                offset += 24;
                val = 80 + count * 16;
                ++count;
                prim = &hud_packets.status[i][idx].spr;
            }
            prim->p[0].xy.y = (sint16)val;
            timer = player->timer[i];
            if (timer >= 301 || (timer & 31) >= 21)
            {
                idx = video_state.ot_buffer_idx;
                hud_add_packet(ordering, &hud_packets.status[i][idx]);
            }
        }
    }
    if (base->health != 0)
    {
        if (player->variant == 12)
        {
            health = base->health;
            maximum = base->attributes;
            bar = hud_divide(health * 39, maximum) + 3;
        }
        else
        {
            body0 = player->nodes[VEHICLE_NODE_BODY_0];
            body1 = player->nodes[VEHICLE_NODE_BODY_1];
            body2 = player->nodes[VEHICLE_NODE_BODY_2];
            a = body0->health;
            b = body1->health;
            c = body2->health;
            health = base->health;
            bar = hud_divide((a + b + c) * 39, health * 3) + 3;
            if (bar >= 42)
                bar = 42;
        }
        if (bar >= 11 || (game_clock.sim_tick & 31) < 20)
        {
            idx = video_state.ot_buffer_idx;
            val = (uint16)layout->frame[0].x;
            packet = &hud_packets.health[idx];
            packet->spr.p[0].xy.x = (sint16)(val + 4);
            val = (uint16)layout->frame[0].y;
            kind = hud_health_v;
            packet->spr.p[0].xy.y = (sint16)(val - (bar - 46u));
            packet->spr.p[0].uv.v = (uint8)(kind - (bar - 42u));
            idx = video_state.ot_buffer_idx;
            packet = &hud_packets.health[idx];
            packet->spr.h = (sint16)(bar);
            hud_add_packet(ordering, packet);
        }
    }
    x = layout->frame[1].x;
    y = layout->frame[1].y;
    hud_draw_radar(player, ordering, x + 27, y + 27);
    target = player->target.object;
    if (target != 0)
    {
        spr = target->hud_tex;
        if (spr != 0)
        {
            damage = 0;
            if (target->kind == 2)
            {
                if (target->health == 0)
                {
                    damage = 32;
                }
                else if (((const VEHICLE *)target)->variant == 12)
                {
                    health = target->health;
                    maximum = target->attributes;
                    damage = 32u - hud_divide(health * 32, maximum);
                }
                else
                {
                    body0 = ((const VEHICLE *)target)->nodes[VEHICLE_NODE_BODY_0];
                    body2 = ((const VEHICLE *)target)->nodes[VEHICLE_NODE_BODY_2];
                    a = body0->health;
                    body1 = ((const VEHICLE *)target)->nodes[VEHICLE_NODE_BODY_1];
                    c = body2->health;
                    b = body1->health;
                    health = target->health;
                    damage = 32u - hud_divide((a + b + c) * 32, health * 3);
                }
            }
            idx = video_state.ot_buffer_idx;
            (void)hud_update_target_tex(&hud_packets.target[idx].icon, spr);
            idx = video_state.ot_buffer_idx;
            val = (uint16)layout->frame[3].x;
            target_packet = &hud_packets.target[idx];
            target_packet->icon.spr.p[0].xy.x = (sint16)(val + 3);
            target_packet->icon.spr.p[0].xy.y = (sint16)((uint16)layout->frame[3].y + 2);
            r = &target_packet->r;
            g = &target_packet->g;
            val = (uint16)layout->frame[3].y + 18;
            g->p[0].y = (sint16)(val);
            r->p[0].y = (sint16)(val);
            val = (uint16)layout->frame[3].x;
            width = 32 - damage;
            g->w = (sint16)(width);
            r->w = (sint16)(damage);
            g->p[0].x = (sint16)(val + 7);
            r->p[0].x = (sint16)(val + 7 + width);
            hud_add_packet(ordering, target_packet);
        }
    }
    idx = video_state.ot_buffer_idx;
    head = *ordering;
    packet = &hud_packets.frame[idx][0];
    tail = hud_frame_tail[idx];
    *ordering = gpu_packet_link((uintptr)packet);
    tag = (*tail & 0xFF000000u) | head;
    *tail = tag;
    return tag;
}

void hud_draw_target_markers(const VEHICLE *player, const MATRIX *matrix, uint32 *ordering)
{
    uint32 sel, special, radius, kind;
    const OBJECT *target, *weapon;
    const sint32 *pos;
    const OBJECT *base = &player->rigid.object;
    MODEL *model;
    sint32 scale;
    FUNCTION_MARKER(0x8002B7BCu, "SLUS_005.10");
    target = player->target.object;
    if (target != 0u)
    {
        sel = player->controls.sel_weapon;
        special = target->kind == 2 ? ((const VEHICLE *)target)->timer[VEHICLE_TIMER_POSITION] : 0;
        weapon = player->nodes[VEHICLE_NODE_WEAPON_0 + sel];
        if (special != 0u)
        {
            model = hud_marker_models[2];
            scale = (sint16)player->controls.target_lock_timer;
            radius = target->extent;
            pos = target->pos.v;
        }
        else
        {
            kind = weapon != 0u && (weapon->flags & 0x4000u) != 0u;
            pos = target->transform.t;
            scale = (sint16)player->controls.target_lock_timer;
            radius = target->extent;
            model = hud_marker_models[kind];
        }
        hud_draw_target_model(pos, radius, model, matrix, scale, ordering);
    }
    if (player->timer[VEHICLE_TIMER_POSITION] != 0u)
    {
        radius = base->extent;
        model = hud_marker_models[3];
        hud_draw_target_model(base->pos.v, radius, model, matrix, 256, ordering);
    }
    XASSERT(video_state.ot_buffer_idx < 2u);
    if (video_state.ot_buffer_idx >= 2u)
        abort();
    hud_add_packet(ordering, &hud_packets.mode[video_state.ot_buffer_idx]);
}

void hud_draw_indicator(const VEHICLE *player)
{
    SVECTOR angles;
    MATRIX matrix;
    MODEL *model;
    uint32 *ordering_table;
    FUNCTION_MARKER(0x8002B8D0, "SLUS_005.10");
    model = hud_indicator_model;
    if (model == 0)
        return;
    angles.vx = -136;
    angles.vy = 0;
    angles.vz = (sint16)(player->controls.steering * 2);
    angles.pad = 0;
    memset((uint8 *)&matrix + sizeof(matrix.m), 0, offsetof(MATRIX, t) - sizeof(matrix.m));
    RotMatrixYXZ(&angles, &matrix);
    model = hud_indicator_model;
    ordering_table = video_state.ordering;
    matrix.t[0] = -1792;
    matrix.t[1] = 6144;
    matrix.t[2] = 8192;
    model_draw(model, &matrix, ordering_table);
}
