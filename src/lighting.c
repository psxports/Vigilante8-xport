#include <string.h>

#include "lighting.h"
#include "xport_trace.h"

LEVEL_COLORS level_colors;
SVECTOR level_sun_dir;

MATRIX level_color_matrix = {{{4096, 0, 0}, {4096, 0, 0}, {3072, 0, 0}}, {0, 0, 0}};

const MATRIX level_light_matrix = {{{4096, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};

LIGHTING_STATE lighting;

void lighting_clear_color(void)
{
    FUNCTION_MARKER(0x8001D3D8u, "SLUS_005.10");
    memset(&lighting.color, 0, sizeof(lighting.color));
}

void lighting_set(uint32 light, const sint16 *vector, uint32 color)
{
    FUNCTION_MARKER(0x8001D404u, "SLUS_005.10");
    uint32 idx;
    XASSERT(light < 3);
    for (idx = 0; idx < 3; ++idx)
        lighting.world.m[light][idx] = vector[idx];
    lighting.color.m[0][light] = (color & 255u) << 4u;
    lighting.color.m[1][light] = (color >> 4u) & 0xFF0u;
    lighting.color.m[2][light] = (color >> 12u) & 0xFF0u;
}
