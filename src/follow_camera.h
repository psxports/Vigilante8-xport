#ifndef FOLLOW_CAMERA_H
#define FOLLOW_CAMERA_H
#include "object_callback.h"
#include "timed_path.h"

typedef struct FOLLOW_CAMERA
{
    OBJECT object;
    OBJECT *owner;
    VECTOR3_SHORT velocity;
    uint16 mode;
    sint16 pitch, yaw, pitch_offset, max_step;
    sint32 range, prev_range;
    TIMED_PATH path;
} FOLLOW_CAMERA;

extern const OBJECT_HANDLER follow_camera_handler;
FOLLOW_CAMERA *follow_camera_create(OBJECT *owner, uint32 mode);

uint32 follow_camera_set_viewport(FOLLOW_CAMERA *camera);
uint32 follow_camera_reset(FOLLOW_CAMERA *camera);
MATRIX *follow_camera_place(FOLLOW_CAMERA *camera);
uint32 follow_camera_start_path(FOLLOW_CAMERA *camera, TIMED_PATH_POINT *points);
#endif
