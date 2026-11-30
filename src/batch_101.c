#include "batch.h"
#include <string.h>

static uint32 flare_packets(uint32 effect, uint32 ordering, uint32 *host_ordering)
{
    uint32 packet, descriptor, square, color, component, background, channel, brightness;
    uint32 high_u, low_u, high_v, low_v, index, count, next_packet, old_ordering, first_packet;
    uint32 negative_x_width, y_height, negative_y_width, x_height, x_width, y_width;
    sint32 center_x, center_y, delta_x, delta_y, distance, normal_x = 4096, normal_y = 0;
    sint32 factor, x, y, half_width, half_height;
    packet = r_u32(effect + 16);
    center_x = (sint32)xport_gte_read_control(24) >> 16;
    center_y = (sint32)xport_gte_read_control(25) >> 16;
    delta_x = r_s16(effect + 8) - center_x;
    square = (uint32)delta_x * delta_x;
    delta_y = r_s16(effect + 10) - center_y;
    square += (uint32)delta_y * delta_y;
    distance = SquareRoot0PSX(square, 0x80060494);
    if (distance < 64) {
        descriptor = r_u32(effect + 12);
        if ((r_u32(descriptor) & 0xFFFFFF) != 0) {
            brightness = 64 - distance;
            color = 0;
            for (channel = 3; channel != 0; --channel) {
                component = r_u8(descriptor + channel - 1);
                component = (brightness * component) >> 6;
                background = r_u8(0x80065984 + channel - 1);
                component += background;
                if (component >= 255) component = 255;
                color |= component << (8 * (channel - 1));
            }
            w_u32(0x80065984, color);
        }
    }
    if (distance != 0) {
        normal_x = (delta_x * 4096 + distance / 2) / distance;
        normal_y = (delta_y * 4096 + distance / 2) / distance;
    }
    descriptor = r_u32(effect + 12);
    count = r_u16(descriptor + 10);
    index = 0;
    if (count != 0) {
        do {
            factor = r_s16(descriptor + 12 + 4 * index);
            x = center_x + delta_x * factor / 4096;
            y = center_y + delta_y * factor / 4096;
            high_u = r_u8(packet + 20);
            low_u = r_u8(packet + 12);
            high_v = r_u8(packet + 29);
            half_width = (sint32)(high_u - low_u) / 2;
            low_v = r_u8(packet + 13);
            half_height = (sint32)(high_v - low_v) / 2;
            negative_x_width = (0 - (uint32)normal_x) * half_width;
            y_height = (uint32)normal_y * half_height;
            negative_y_width = (0 - (uint32)normal_y) * half_width;
            x_height = (uint32)normal_x * half_height;
            x_width = (uint32)normal_x * half_width;
            y_width = (uint32)normal_y * half_width;
            next_packet = packet + 40;
            w_u32(packet, (next_packet & 0xFFFFFF) | 0x09000000);
            w_u16(packet + 8, x + (sint32)(negative_x_width + y_height) / 4096);
            w_u16(packet + 10, y + (sint32)(negative_y_width - x_height) / 4096);
            w_u16(packet + 16, x + (sint32)(x_width + y_height) / 4096);
            w_u16(packet + 18, y + (sint32)(y_width - x_height) / 4096);
            w_u16(packet + 24, x + (sint32)(negative_x_width - y_height) / 4096);
            w_u16(packet + 26, y + (sint32)(negative_y_width + x_height) / 4096);
            w_u16(packet + 32, x + (sint32)(x_width - y_height) / 4096);
            w_u16(packet + 34, y + (sint32)(y_width + x_height) / 4096);
            descriptor = r_u32(effect + 12);
            count = r_u16(descriptor + 10);
            ++index;
            packet = next_packet;
        } while (index < count);
    }
    first_packet = r_u32(effect + 16);
    old_ordering = host_ordering != NULL ? *host_ordering : r_u32(ordering);
    if (host_ordering != NULL) *host_ordering = first_packet & 0xFFFFFF;
    else w_u32(ordering, first_packet & 0xFFFFFF);
    w_u32(packet - 40, old_ordering | 0x09000000);
    return 0x09000000;
}

uint32 sub_80029E48(uint32 effect, uint32 ordering)
{
    FUNCTION_MARKER(0x80029E48, "SLUS_005.10");
    return flare_packets(effect, ordering, NULL);
}

uint32 v8_native_29E48_host(uint32 effect, uint32 *ordering)
{
    FUNCTION_MARKER(0x80029E48, "SLUS_005.10");
    return flare_packets(effect, 0, ordering);
}

static uint32 flush_flare_queue(uint32 x, uint32 y, uint32 ordering, uint32 *host_ordering)
{
    uint32 queue, effect, index, result, pixels[2];
    uint16 pixel;
    PSX_RECT rectangle;
    queue = r_u32(0x80065308) != 0 ? 0x800A1E20 : 0x800A2324;
    rectangle.w = 1;
    rectangle.h = 1;
    effect = queue + 4;
    index = 0;
    result = r_u32(queue);
    if ((sint32)result > 0) {
        do {
            rectangle.x = (sint16)(r_u16(effect + 8) + x);
            rectangle.y = (sint16)(r_u16(effect + 10) + y);
            StoreImage(&rectangle, pixels);
            memcpy(&pixel, pixels, sizeof(pixel));
            if (pixel == 0x7FFF) {
                if (host_ordering != NULL) v8_native_29E48_host(effect, host_ordering);
                else sub_80029E48(effect, ordering);
            }
            ++index;
            result = (sint32)index < r_s32(queue);
            effect += 20;
        } while (result != 0);
    }
    w_u32(queue, 0);
    return result;
}

uint32 sub_8002A25C(uint32 x, uint32 y, uint32 ordering)
{
    FUNCTION_MARKER(0x8002A25C, "SLUS_005.10");
    return flush_flare_queue(x, y, ordering, NULL);
}

uint32 v8_native_2A25C_host(uint32 x, uint32 y, uint32 *ordering)
{
    FUNCTION_MARKER(0x8002A25C, "SLUS_005.10");
    return flush_flare_queue(x, y, 0, ordering);
}
