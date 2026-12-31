#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "text.h"
#include "game.h"
#include "psx_gpu.h"
#include "asset_stream.h"

TEXTURE hud_texs[2];
HUD_MESSAGE hud_messages[3];

static MODEL *hud_marker_models[4];
static MODEL *hud_indicator_model;

static uint32 hud_message_set(HUD_MESSAGE *message, const char *text, uint32 x, uint32 y)
{
    size_t len;
    FUNCTION_MARKER(0x80019CBC, "SLUS_005.10");
    len = strlen(text);
    XASSERT(len < sizeof(message->text));
    memcpy(message->text, text, len + 1);
    message->elapsed = 0;
    message->lifetime = 512;
    message->x = (sint16)x;
    message->y = (sint16)y;
    return 512;
}

uint32 hud_message_show_at(const char *text, uint32 player, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x800129AC, "SLUS_005.10");
    XASSERT(player < 3u);
    return hud_message_set(&hud_messages[player], text, x, y);
}

uint32 hud_message_center(uint32 player, const char *text)
{
    uint32 width, y;
    uint32 x;
    FUNCTION_MARKER(0x800129E8, "SLUS_005.10");
    XASSERT(player < 3u);
    width = font_word_width(main_font, text);
    x = (sint32)((player != 0 ? camera_view.width : 320) - width) / 2;
    if (player != 0)
        y = (sint32)camera_view.height / 2;
    else
        y = video_state.split_layout == 2 ? 152 : 120;
    return hud_message_set(&hud_messages[player], text, x, y);
}

uint32 hud_message_player(sint32 identifier, const char *text)
{
#if USE_NET
    if (input_players_active())
        return input_local_port(~(uint32)identifier) < 2 ? hud_message_center(0, text) : 0;
#endif
    return hud_message_center(video_state.split_layout != 0 ? 0u - (uint32)identifier : 0, text);
}

uint32 hud_message_draw(HUD_MESSAGE *message, FONT *font, uint32 *ordering, uint32 ticks)
{
    sint32 offset;
    sint32 remaining;
    uint32 intensity, cursor;
    uint8 *pos, saved_byte0, saved_byte1;
    FUNCTION_MARKER(0x80019D10, "SLUS_005.10");
    if (message->lifetime == 0)
        return 0;
    intensity = message->lifetime * 2 < 128 ? message->lifetime * 2 : 128;
    offset = (sint16)message->elapsed;
    cursor = message->elapsed;
    offset /= 4;
    XASSERT(offset >= 0 && offset < (sint32)sizeof(message->text) - 1);
    XASSERT((offset >= 0) && ((uint32)offset < sizeof(message->text) - 1u));
    pos = message->text + offset;
    saved_byte0 = pos[0];
    saved_byte1 = pos[1];
    pos[0] = (cursor & 2) != 0 ? 95 : 0;
    pos[1] = 0;
    font->tint.r = (uint8)intensity;
    font->tint.g = (uint8)intensity;
    font->tint.b = (uint8)intensity;
    if (ordering != NULL)
        font_attach_text(font, message->text, message->x, message->y, ordering);
    pos[0] = saved_byte0;
    pos[1] = saved_byte1;
    remaining = message->lifetime - ticks;
    message->elapsed = (uint16)(message->elapsed + ticks);
    message->lifetime = (sint16)(remaining > 0 ? remaining : 0);
    return 1;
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

sint32 hud_packet_anchor(const void *source, uint32 command_word, sint32 narrow)
{
    uintptr address = (uintptr)source + (uintptr)command_word * sizeof(uint32);
    for (uint32 buffer = 0; buffer < 2; ++buffer)
    {
        for (uint32 frame = 0; frame < 4; ++frame)
        {
            const SPRITE_PACKET *packet = &hud_packets.frame[buffer][frame];
            if (address >= (uintptr)packet && address < (uintptr)(packet + 1))
                return frame == 0 ? 1 : frame == 2 ? 0 : -1;
        }
        if (address >= (uintptr)&hud_packets.health[buffer] && address < (uintptr)(&hud_packets.health[buffer] + 1))
            return 1;
        if (address >= (uintptr)&hud_packets.target[buffer] && address < (uintptr)(&hud_packets.target[buffer] + 1))
            return -1;
        for (uint32 status = 0; status < 3; ++status)
        {
            const SPRITE_PACKET *packet = &hud_packets.status[status][buffer];
            if (address >= (uintptr)packet && address < (uintptr)(packet + 1))
                return narrow ? -1 : 1;
        }
    }
    if (address >= (uintptr)hud_packets.radar && address < (uintptr)(hud_packets.radar + 64))
        return -1;
    return 0;
}

static const HUD_LAYOUT hud_layouts[6] = {
    {{{0x0014011D}, {0x00140010}, {0x0014006A}, {0x00C50010}}, 0x00CC0102},
    {{{0x0014011D}, {0x00140010}, {0x0014006A}, {0x00C50010}}, 0x00CC0102},
    {{{0x0010011D}, {0x00100010}, {0x0010006A}, {0x005D0010}}, 0x00640102},
    {{{0x0004011D}, {0x00040010}, {0x0004006A}, {0x00510010}}, 0x00580102},
    {{{0x0010008C}, {0x00100008}, {0x00100042}, {0x00C90008}}, 0x00D00066},
    {{{0x00100088}, {0x00100004}, {0x0010003E}, {0x00C90004}}, 0x00D00062},
};

static const uint8 hud_marker_model_idxs[4] = {11, 10, 12, 12};

void hud_reset(void)
{
    memset(hud_texs, 0, sizeof(hud_texs));
    memset(hud_messages, 0, sizeof(hud_messages));
    memset(&hud_packets, 0, sizeof(hud_packets));
    memset(hud_frame_tail, 0, sizeof(hud_frame_tail));
    hud_radar_cursor = 0;
    hud_health_v = 0;
}

static uint32 *hud_merge_frame(SPRITE_PACKET *packets, uint32 count)
{
    uint32 *cursor = &packets[0].page.tag, *next;
    uint32 idx;
    FUNCTION_MARKER(0x80018D64, "SLUS_005.10");
    for (idx = 0; (sint32)idx < (sint32)(count - 1); ++idx)
    {
        next = (uint32 *)((uint8 *)cursor + ((*cursor >> 24) + 1) * sizeof(*cursor));
        if (MargePrimNative(cursor, next) < 0)
        {
            *cursor = *cursor & 0xFF000000 | gpu_packet_link((uintptr)next);
            cursor = next;
        }
    }
    return cursor;
}

static uint32 hud_build_target_packet(SPRITE_PACKET *packet)
{
    DR_TPAGE *mode = &packet->page;
    SPRT *spr = &packet->spr;
    FUNCTION_MARKER(0x80018BD0, "SLUS_005.10");
    setlen(mode, 1);
    setlen(spr, 4);
    mode->code[0] = 0xE1000400;
    spr->rgbc.code = 101;
    return MargePrimNative(&packet->page.tag, &packet->spr.tag);
}

static void hud_initialize_packets(void)
{
    static const uint8 used_slots[] = {0, 1, 2, 3, 12, 13, 6, 5, 7};
    uint32 offsets[14], bytes = 0;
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
    XASSERT((data != NULL) && (bytes >= 4u + sizeof(offsets)));
    memcpy(offsets, data + 4, sizeof(offsets));
    for (idx = 0; idx < sizeof(used_slots) / sizeof(used_slots[0]); ++idx)
    {
        XASSERT(offsets[used_slots[idx]] <= bytes);
    }
    if (!gpu_register_packet_range(&hud_packets, sizeof(hud_packets)))
        XASSERT(0 && "Cannot register HUD packets");
    for (idx = 0; idx < 4; ++idx)
    {
        tex_load_data(data + offsets[idx], bytes - offsets[idx], &tex);
        packet = &hud_packets.frame[0][idx];
        spr_build_packet(packet, &tex);
        spr = &packet->spr;
        spr->rgbc.code |= 2;
    }
    memcpy(hud_packets.frame[1], hud_packets.frame[0], sizeof(hud_packets.frame[0]));
    hud_frame_tail[0] = hud_merge_frame(hud_packets.frame[0], 4);
    hud_frame_tail[1] = hud_merge_frame(hud_packets.frame[1], 4);
    global_tex = &hud_texs[0];
    tex_load_data(data + offsets[12], bytes - offsets[12], global_tex);
    global_tex->page |= 0x20;
    packet = &hud_packets.ammo[0];
    spr_build_packet(packet, global_tex);
    spr = &packet->spr;
    tex_byte = hud_texs[0].uv.u;
    spr->h = 16;
    spr->rgbc.code |= 2;
    spr->p[0].uv.u = tex_byte;
    memcpy(&hud_packets.ammo[1], packet, sizeof(hud_packets.ammo[0]));
    global_tex = &hud_texs[1];
    tex_load_data(data + offsets[13], bytes - offsets[13], global_tex);
    global_tex->page |= 0x20;
    for (idx = 0; idx < 3; ++idx)
    {
        packet = &hud_packets.status[idx][0];
        spr_build_packet(packet, global_tex);
        spr = &packet->spr;
        spr->rgbc.code |= 2;
        tex_byte = spr->p[0].uv.v;
        spr->h = 16;
        spr->p[0].uv.v = (uint8)(tex_byte + idx * 16);
        memcpy(&hud_packets.status[idx][1], packet, sizeof(hud_packets.status[idx][0]));
    }
    for (idx = 0; idx < 64; ++idx)
    {
        tile = &hud_packets.radar[idx];
        setlen(tile, 3);
        tile->rgbc.code = 96;
        tile->wh = 0x00020002;
    }
    tex_load_data(data + offsets[6], bytes - offsets[6], &tex);
    tex_load_data(data + offsets[5], bytes - offsets[5], &sel_tex);
    tex.page |= 0x20;
    sel_tex.page |= 0x20;
    for (idx = 0; idx < 3; ++idx)
    {
        packet = &hud_packets.unselected[idx][0];
        spr_build_packet(packet, &tex);
        spr_build_packet(&hud_packets.sel[idx][0], &sel_tex);
        spr = &packet->spr;
        other = &hud_packets.sel[idx][0].spr;
        spr->rgbc.code |= 2;
        other->rgbc.code |= 2;
        memcpy(&hud_packets.unselected[idx][1], packet, sizeof(hud_packets.unselected[idx][0]));
        memcpy(&hud_packets.sel[idx][1], &hud_packets.sel[idx][0], sizeof(hud_packets.sel[idx][0]));
    }
    tex_load_data(data + offsets[7], bytes - offsets[7], &tex);
    tex.page |= 0x20;
    packet = &hud_packets.health[0];
    spr_build_packet(packet, &tex);
    spr = &packet->spr;
    tex_byte = tex.uv.v;
    spr->rgbc.code |= 2;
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
    r->rgbc.code = 96;
    g->rgbc.code = 96;
    setlen(g, 3);
    r->rgbc.r = 255;
    r->rgbc.g = 0;
    r->rgbc.b = 0;
    g->rgbc.g = 255;
    g->rgbc.r = 0;
    g->rgbc.b = 0;
    g->h = 2;
    r->h = 2;
    spr->rgbc.code |= 2;
    MargePrimNative(&r->tag, &g->tag);
    MargePrimNative(&target->icon.page.tag, &r->tag);
    memcpy(&hud_packets.target[1], target, sizeof(hud_packets.target[0]));
    mode = &hud_packets.mode[0];
    setlen(mode, 1);
    mode->code[0] = 0xE1000400;
    mode = &hud_packets.mode[1];
    setlen(mode, 1);
    mode->code[0] = 0xE1000400;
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
    psx_format_arguments(xport_host_ref(dst), xport_host_ref((void *)expected), xport_host_ref((void *)text_format_defaults), hud_ammo_argument, arguments);
}

static void hud_draw_target_model(const sint32 *pos, uint32 radius, MODEL *model, const MATRIX *matrix, uint32 scale, uint32 *ordering)
{
    FUNCTION_MARKER(0x8002B610, "SLUS_005.10");
    VECTOR3 point;
    sint32 x;
    sint32 y;
    sint32 z;
    uint32 trig_phase;
    sint32 c, s;
    MATRIX marker = {0};
    matrix_transform_long(matrix, pos, point.v);
    x = (sint32)(point.x * scale) >> 8;
    y = (sint32)(point.y * scale) >> 8;
    z = (sint32)(point.z * scale) >> 8;
    marker.t[0] = x;
    marker.t[1] = y;
    marker.t[2] = z;
    if ((sint32)((x - radius) << 8) >= (sint32)((uint32)z * 160))
        return;
    if ((sint32)((0 - ((uint32)z)) * 160) >= (sint32)((x + radius) << 8))
        return;
    if ((sint32)((y - radius) << 8) >= (sint32)((uint32)z * 120))
        return;
    if ((sint32)((0 - ((uint32)z)) * 120) >= (sint32)((y + radius) << 8))
        return;
    trig_phase = (scale << 5 & 0x3FE0) >> 2;
    c = (sint32)(((sint16)rcos(trig_phase)) * radius) / 1048576;
    marker.m[1][1] = c;
    marker.m[0][0] = c;
    s = (sint32)(((sint16)rsin(trig_phase)) * radius) / 1048576;
    marker.m[1][0] = s;
    marker.m[0][1] = -s;
    marker.m[2][2] = 4096;
    model_draw(model, &marker, ordering);
}

uint32 hud_load_assets(void)
{
    uint8 *allocation;
    uint32 idx, header[2], remaining = 0;
    RESOURCE *res;
    MODEL *model;
    sint8 mode;
    uint32 weapon = 0xFFFFFFFF;
    FUNCTION_MARKER(0x8002A598, "SLUS_005.10");
    hud_initialize_packets();
    for (idx = 0; idx < 4; ++idx)
    {
        model = model_create_from_table(res_library[13], hud_marker_model_idxs[idx]);
        hud_marker_models[idx] = model;
        model->flags |= 2;
    }
    level_font = font_load_file("HUD\\Font.FNT", 34);
    asset_open_stream("HUD\\Arms.exp");
    asset_read_chunk(header, &remaining);
    remaining = header[1];
    while (remaining != 0)
    {
        allocation = asset_read_chunk(header, &remaining);
        if (allocation != 0)
            free(allocation);
        else if (header[0] == 0x46424F58)
        {
            ++weapon;
#if USE_NET
            if (input_players_active())
            {
                // arms contains the engine loop, common contains the vehicle effects
                sint32 local = weapon == match_state.cars[0];
                XASSERT(weapon < VEHICLE_VARIANT_COUNT);
                res = res_read_stream(header[1], local);
                XASSERT(res->sound_bank != NULL && res->sound_bank->sample_count == 1);
                res_library[weapon]->engine_bank = res->sound_bank;
                res->sound_bank = NULL;
                if (local)
                {
                    res_library[16] = res;
                    hud_indicator_model = model_create_from_table(res, 0);
                }
                else
                    res_destroy(res);
                if (weapon + 1 == VEHICLE_VARIANT_COUNT)
                    break;
                continue;
            }
#endif
            if (weapon == ((sint8)match_state.cars[0]))
            {
                res = res_read_stream(header[1], 1);
                mode = match_state.mode;
                res_library[16] = res;
                if (mode < 3)
                {
                    hud_indicator_model = model_create_from_table(res, 0);
                    break;
                }
                if ((sint8)match_state.mode < 3 == 0 && weapon == ((sint8)match_state.cars[1]))
                    res_library[17] = res;
            }
            else if ((sint8)match_state.mode >= 3 && weapon == ((sint8)match_state.cars[1]))
            {
                res = res_read_stream(header[1], 1);
                res_library[17] = res;
            }
            else
                asset_seek_stream(header[1], 1);
        }
        else
            asset_seek_stream(header[1], 1);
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
            uint32 cursor, color;
            const OBJECT *target;
            TILE *packet;
            dx = object->pos.x - base->matrix.t[0];
            cursor = hud_radar_cursor + 1 & 63;
            hud_radar_cursor = cursor;
            packet = &hud_packets.radar[cursor];
            dx /= 131072;
            dz = object->pos.z - base->matrix.t[2];
            dz /= 131072;
            distance = dx * (uint32)dx + dz * (uint32)dz;
            if (distance >= 730)
            {
                sint32 scale = 110592 / (sint32)SquareRoot0(distance);
                dx = (sint32)(dx * (uint32)scale) / 4096;
                dz = (sint32)(dz * (uint32)scale) / 4096;
            }
            target = player->target.object;
            color = 0x600000FF;
            if (target == object)
                color = 0x6000FF00;
            else if (object->id < 0 && (sint8)match_state.mode == 4)
                color = 0x60808080;
            packet->rgbc.rgbc = color;
            tx = (uint32)base->matrix.m[0][0] * dx + (uint32)base->matrix.m[2][0] * dz;
            packet->p[0].x = (sint16)(x + (uint32)(tx / 4096));
            ty = (uint32)base->matrix.m[0][2] * dx + (uint32)base->matrix.m[2][2] * dz;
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
    FUNCTION_MARKER(0x80018CB8, "SLUS_005.10");
    mode->code[0] = tex->page & 0x9FF | 0xE1000400;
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
    uint32 count = 0, offset = 0, timer;
    uint32 damage, width, head, tag;
    sint32 bar;
    FUNCTION_MARKER(0x8002AF98, "SLUS_005.10");
    idx = video_state.ot_buffer_idx;
    XASSERT(idx < 2u && view < 6u);
    layout = &hud_layouts[view];
    weapon = player->nodes[VEHICLE_NODE_WEAPON_0 + (uint32)player->controls.sel_weapon];
    for (i = 0; i < 4; ++i)
    {
        prim = &hud_packets.frame[idx][i].spr;
        prim->p[0].xy.x = layout->frame[i].x;
        prim->p[0].xy.y = layout->frame[i].y;
    }
    if (weapon != 0)
    {
        hud_ammo_text(text, weapon->counter);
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
        packet->spr.p[0].xy.y = (sint16)(layout->frame[2].y + 12);
        hud_add_packet(ordering, packet);
        font_attach_text(level_font, text, layout->frame[2].x + 52, layout->frame[2].y + 12, ordering);
    }
    for (i = 0; i < 3; ++i)
    {
        if (player->nodes[VEHICLE_NODE_WEAPON_0 + i] != 0)
        {
            sel = player->controls.sel_weapon;
            idx = video_state.ot_buffer_idx;
            packet = i == sel ? &hud_packets.sel[i][idx] : &hud_packets.unselected[i][idx];
            packet->spr.p[0].xy.x = (sint16)(layout->frame[2].x + 1 + i * 16);
            packet->spr.p[0].xy.y = (sint16)(layout->frame[2].y - 2);
            hud_add_packet(ordering, packet);
        }
    }
    for (i = 0; i < 3; ++i)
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
    if (base->counter != 0)
    {
        if (player->variant == 12)
        {
            bar = (sint32)((uint32)base->counter * 39) / (sint32)((uint32)base->attrib) + 3;
        }
        else
        {
            body0 = player->nodes[VEHICLE_NODE_BODY_0];
            body1 = player->nodes[VEHICLE_NODE_BODY_1];
            body2 = player->nodes[VEHICLE_NODE_BODY_2];
            bar = (sint32)(((uint32)body0->counter + (uint32)body1->counter + (uint32)body2->counter) * 39) / (sint32)((uint32)base->counter * 3) + 3;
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
            packet->spr.h = (sint16)bar;
            hud_add_packet(ordering, packet);
        }
    }
    hud_draw_radar(player, ordering, layout->frame[1].x + 27, layout->frame[1].y + 27);
    target = player->target.object;
    if (target != 0)
    {
        spr = target->hud_tex;
        if (spr != 0)
        {
            damage = 0;
            if (target->kind == 2)
            {
                if (target->counter == 0)
                {
                    damage = 32;
                }
                else if (((const VEHICLE *)target)->variant == 12)
                {
                    damage = 32u - (sint32)((uint32)target->counter * 32) / (sint32)((uint32)target->attrib);
                }
                else
                {
                    body0 = ((const VEHICLE *)target)->nodes[VEHICLE_NODE_BODY_0];
                    body2 = ((const VEHICLE *)target)->nodes[VEHICLE_NODE_BODY_2];
                    body1 = ((const VEHICLE *)target)->nodes[VEHICLE_NODE_BODY_1];
                    damage = 32u - (sint32)(((uint32)body0->counter + (uint32)body1->counter + (uint32)body2->counter) * 32) / (sint32)((uint32)target->counter * 3);
                }
            }
            idx = video_state.ot_buffer_idx;
            hud_update_target_tex(&hud_packets.target[idx].icon, spr);
            idx = video_state.ot_buffer_idx;
            val = (uint16)layout->frame[3].x;
            target_packet = &hud_packets.target[idx];
            target_packet->icon.spr.p[0].xy.x = (sint16)(val + 3);
            target_packet->icon.spr.p[0].xy.y = (sint16)(layout->frame[3].y + 2);
            r = &target_packet->r;
            g = &target_packet->g;
            val = (uint16)layout->frame[3].y + 18;
            g->p[0].y = (sint16)val;
            r->p[0].y = (sint16)val;
            val = (uint16)layout->frame[3].x;
            width = 32 - damage;
            g->w = (sint16)width;
            r->w = (sint16)damage;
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
    tag = *tail & 0xFF000000 | head;
    *tail = tag;
    return tag;
}

void hud_draw_target_markers(const VEHICLE *player, const MATRIX *matrix, uint32 *ordering)
{
    uint32 radius;
    const OBJECT *target, *weapon;
    const sint32 *pos;
    const OBJECT *base = &player->rigid.object;
    MODEL *model;
    sint32 scale;
    FUNCTION_MARKER(0x8002B7BC, "SLUS_005.10");
    target = player->target.object;
#if USE_NET
    if (input_players_active() && target && target->kind == 2 && !target->counter)
        target = NULL;
#endif
    if (target != 0)
    {
        weapon = player->nodes[VEHICLE_NODE_WEAPON_0 + (uint32)player->controls.sel_weapon];
        if ((uint32)(target->kind == 2 ? ((const VEHICLE *)target)->timer[VEHICLE_TIMER_POSITION] : 0) != 0)
        {
            model = hud_marker_models[2];
            scale = (sint16)player->controls.target_lock_timer;
            radius = target->extent;
            pos = target->pos.v;
        }
        else
        {
            pos = target->matrix.t;
            scale = (sint16)player->controls.target_lock_timer;
            radius = target->extent;
            model = hud_marker_models[(uint32)(weapon != 0 && (weapon->flags & 0x4000) != 0)];
        }
        if (pos != target->matrix.t || !hd_game_target(target, model, scale))
            hud_draw_target_model(pos, radius, model, matrix, scale, ordering);
    }
    if (player->timer[VEHICLE_TIMER_POSITION] != 0)
    {
        hud_draw_target_model(base->pos.v, base->extent, hud_marker_models[3], matrix, 256, ordering);
    }
    XASSERT(video_state.ot_buffer_idx < 2u);
    hud_add_packet(ordering, &hud_packets.mode[video_state.ot_buffer_idx]);
}

void hud_draw_indicator(const VEHICLE *player)
{
    SVECTOR angles;
    MATRIX matrix;
    MODEL *model;
    uint32 *ordering_table;
    FUNCTION_MARKER(0x8002B8D0, "SLUS_005.10");
    if (hud_indicator_model == 0)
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
    hd_game_indicator(model, &matrix);
    model_draw(model, &matrix, ordering_table);
}
