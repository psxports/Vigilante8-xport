#ifndef OBJECT_ANIMATION_H
#define OBJECT_ANIMATION_H

#include "object.h"

uint32 object_animate(OBJECT *object, uint32 time);
uint8 *object_reset_animation(OBJECT *object);
uint8 *object_restart_animation(OBJECT *object);

uint32 object_animate_tree(OBJECT *object, uint32 time);
void object_animate_list(uint32 time);

MATRIX *object_template_matrix(MATRIX *dst, const OBJECT_TEMPLATE *desc);

#endif
