#ifndef CAMERA_H
#define CAMERA_H

#include "psx.h"
#include "object.h"
#include "fixed_math.h"
#include "xport.h"

typedef struct OBJECT OBJECT;

typedef struct CAMERA_VIEW
{
    uint32 proj;
    uint32 width;
    uint32 height;
    MATRIX pose;
    MATRIX view;
    MATRIX flat_view;
    MATRIX saved_view[2];
    MATRIX clip_planes;
    MATRIX background_pose;
} CAMERA_VIEW;

extern CAMERA_VIEW camera_view;

void camera_set_viewport(uint32 width, uint32 height, uint32 x, uint32 y);

void camera_set(const MATRIX *src, uint32 proj);
void camera_set_object(const OBJECT *object, sint32 height);

typedef struct FOLLOW_CAMERA
{
    OBJECT object;
    OBJECT_REF owner;
    SVECTOR3 vel;
    uint16 mode;
    sint16 pitch, yaw, pitch_offset, max_step;
    sint32 range, prev_range;
    TIMED_PATH path;
} FOLLOW_CAMERA;

extern const OBJECT_TYPE follow_camera_type;
extern const OBJECT_HANDLER follow_camera_handler;
FOLLOW_CAMERA *follow_camera_create(OBJECT *owner, uint32 mode);

uint32 follow_camera_set_viewport(FOLLOW_CAMERA *camera);
uint32 follow_camera_reset(FOLLOW_CAMERA *camera);
MATRIX *follow_camera_place(FOLLOW_CAMERA *camera);
uint32 follow_camera_start_path(FOLLOW_CAMERA *camera, TIMED_PATH_POINT *points);

uint32 visibility_test(const sint32 *pos, uint32 bound);

#endif
