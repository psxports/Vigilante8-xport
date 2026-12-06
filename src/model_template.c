#include "object_lifecycle.h"
#include "psx.h"
#include "game.h"
#include "xport_trace.h"

MODEL *model_create_from_table(RESOURCE *resource, uint32 idx)
{
    const OBJECT_TEMPLATE *desc;
    uint32 kind;
    FUNCTION_MARKER(0x8001BDA0u, "SLUS_005.10");
    idx &= 0xFFFFu;
    if (idx >= resource->template_count)
        game_fatal("Invalid model template index");
    desc = &resource->templates[idx];
    kind = desc->model & 0x7FFu;
    return model_create(resource, kind);
}
