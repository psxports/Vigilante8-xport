#ifndef GROUND_MODEL_H
#define GROUND_MODEL_H

#include "model.h"

typedef struct GROUND_MODEL
{
    MODEL *model;
    MATRIX transform;
    sint32 scale_x;
    sint32 scale_z;
} GROUND_MODEL;

GROUND_MODEL *ground_model_create(MODEL *model, sint32 x, sint32 z);
void ground_model_destroy(GROUND_MODEL *ground);
void ground_model_draw(GROUND_MODEL *ground);

#endif
