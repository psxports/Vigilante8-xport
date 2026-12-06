#include <stdlib.h>

#include "game.h"
#include "ground_model.h"

GROUND_MODEL *ground_model_create(MODEL *model, sint32 x, sint32 z)
{
    GROUND_MODEL *ground;
    FUNCTION_MARKER(0x8003E254u, "SLUS_005.10");
    ground = malloc(sizeof(*ground));
    XASSERT(ground != NULL);
    if (ground == NULL)
        abort();
    ground->model = model;
    ground->scale_x = x / 16;
    ground->scale_z = z / 16;
    return ground;
}

void ground_model_destroy(GROUND_MODEL *ground)
{
    FUNCTION_MARKER(0x8003E2C4u, "SLUS_005.10");
    if (ground != NULL)
    {
        model_destroy(ground->model);
        free(ground);
    }
}

void ground_model_draw(GROUND_MODEL *ground)
{
    uint32 *ordering;
    MATRIX matrix;
    MODEL *model;
    FUNCTION_MARKER(0x8003E520u, "SLUS_005.10");
    (void)CompMatrixLV(&camera_view.view, &ground->transform, &matrix);
    model = ground->model;
    ordering = video_state.ordering;
    model_draw(model, &matrix, ordering);
}
