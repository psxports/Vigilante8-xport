#include <string.h>

#include "visibility.h"
#include "camera_view.h"

uint32 visibility_test(const sint32 *pos, uint32 bound)
{
    uint32 gte_word0;
    uint32 gte_word1;
    uint32 gte_word2;
    uint32 x;
    uint32 y;
    uint32 z;
    uint32 tx;
    uint32 ty;
    uint32 tz;
    sint32 val;
    sint32 limit;
    FUNCTION_MARKER(0x8001DB54u, "SLUS_005.10");
    memcpy(&gte_word0, (const uint8 *)&camera_view.clip_planes + 0u, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)&camera_view.clip_planes + 4u, sizeof(gte_word1));
    xport_gte_write_control(0u, gte_word0);
    xport_gte_write_control(1u, gte_word1);
    memcpy(&gte_word0, (const uint8 *)&camera_view.clip_planes + 8u, sizeof(gte_word0));
    memcpy(&gte_word1, (const uint8 *)&camera_view.clip_planes + 12u, sizeof(gte_word1));
    memcpy(&gte_word2, (const uint8 *)&camera_view.clip_planes + 16u, sizeof(gte_word2));
    xport_gte_write_control(2u, gte_word0);
    xport_gte_write_control(3u, gte_word1);
    xport_gte_write_control(4u, gte_word2);
    x = pos[0];
    tx = camera_view.pose.t[0];
    y = pos[1];
    ty = camera_view.pose.t[1];
    z = pos[2];
    tz = camera_view.pose.t[2];
    xport_gte_write_data(9u, ((sint32)(x - tx) >> 8));
    xport_gte_write_data(10u, ((sint32)(y - ty) >> 8));
    xport_gte_write_data(11u, ((sint32)(z - tz) >> 8));
    xport_gte_mvmva(0x49E012u);
    limit = (sint32)bound >> 8;
    val = xport_gte_read_data(9u);
    if (val >= limit)
        return 0u;
    val = xport_gte_read_data(10u);
    if (val >= limit)
        return 0u;
    val = xport_gte_read_data(11u);
    return val < limit;
}
