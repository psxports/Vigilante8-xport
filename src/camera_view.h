#ifndef CAMERA_VIEW_H
#define CAMERA_VIEW_H

#include "psx.h"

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

#endif
