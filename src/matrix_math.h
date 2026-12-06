#ifndef MATRIX_MATH_H
#define MATRIX_MATH_H

#include "psx.h"

sint32 *matrix_rotate_loaded_long(const sint32 *src, sint32 *dst);

void matrix_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output);
void matrix_transform_long(const MATRIX *matrix, const sint32 *input, sint32 *output);

uint32 matrix_load_transpose(const MATRIX *matrix);
uint32 matrix_inverse_rotate_n(const MATRIX *matrix, const SVECTOR *n, sint32 *output);
uint32 matrix_inverse_rotate_short(const MATRIX *matrix, sint16 *vector);
void matrix_inverse_rotate_long(const MATRIX *matrix, const sint32 *input, sint32 *output);
void matrix_inverse_transform_long(const MATRIX *matrix, const sint32 *input, sint32 *output);

void matrix_rotate_axes(MATRIX *matrix, uint32 x, uint32 y, uint32 z);

void matrix_scale(MATRIX *matrix, const SVECTOR *scale);

void matrix_set_identity(MATRIX *matrix);

MATRIX *matrix_inverse(const MATRIX *src, MATRIX *dst);

void matrix_remove_yaw(MATRIX *matrix);

sint32 matrix_get_pitch(const MATRIX *matrix);
sint32 matrix_get_yaw(const MATRIX *matrix);
sint32 matrix_get_roll(const MATRIX *matrix);
void matrix_load(const MATRIX *matrix);

MATRIX *matrix_apply_small_rotation(MATRIX *output, MATRIX *src, const SVECTOR *rotation);

MATRIX *matrix_from_n(MATRIX *output, const sint16 *n);

#endif
