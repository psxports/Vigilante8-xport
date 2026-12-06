#include <stdlib.h>

#include "game.h"
#include "game_diagnostics.h"
#include "vram.h"

static VRAM_NODE *vram_root;

static VRAM_NODE *vram_create_node(VRAM_NODE *parent, uint32 kind, uint32 x, uint32 y, uint32 width, uint32 height)
{
    VRAM_NODE *node = (VRAM_NODE *)calloc(1, sizeof(*node));
    FUNCTION_MARKER(0x80017E3Cu, "SLUS_005.10");
    XASSERT(node != NULL);
    if (node == NULL)
        abort();
    node->parent = parent;
    node->kind = kind;
    node->area.x = (sint16)x;
    node->area.y = (sint16)y;
    node->area.w = (sint16)width;
    node->area.h = (sint16)height;
    return node;
}

static void vram_destroy_node(VRAM_NODE *node)
{
    FUNCTION_MARKER(0x80017DB4u, "SLUS_005.10");
    if ((node->kind - 2u) < 2u)
    {
        vram_destroy_node(node->child0);
        vram_destroy_node(node->child1);
    }
    free(node);
}

void vram_destroy(void)
{
    FUNCTION_MARKER(0x80017E0Cu, "SLUS_005.10");
    if (vram_root != NULL)
    {
        vram_destroy_node(vram_root);
        vram_root = NULL;
    }
}

void vram_clear(void)
{
    DRAWENV environment;
    FUNCTION_MARKER(0x80017D5Cu, "SLUS_005.10");
    SetDefDrawEnv(&environment, 0, 0, 1024, 512);
    environment.isbg = 1u;
    environment.dfe = 1u;
    PutDrawEnv(&environment);
}

static VRAM_NODE *vram_split_x(VRAM_NODE *node, uint32 split)
{
    uint32 x;
    uint32 y;
    uint32 width;
    uint32 height;
    VRAM_NODE *child0;
    VRAM_NODE *child1;
    FUNCTION_MARKER(0x80017EC4u, "SLUS_005.10");
    x = (node->area.x);
    y = (node->area.y);
    height = (node->area.h);
    child0 = vram_create_node(node, 0u, x, y, split, height);
    x = (node->area.x);
    width = (node->area.w);
    y = (node->area.y);
    width -= split;
    height = (node->area.h);
    x += split;
    child1 = vram_create_node(node, 0u, x, y, width, height);
    node->kind = 2u;
    node->child0 = child0;
    node->child1 = child1;
    return child1;
}

static VRAM_NODE *vram_split_y(VRAM_NODE *node, uint32 split)
{
    uint32 x;
    uint32 y;
    uint32 width;
    uint32 height;
    VRAM_NODE *child0;
    VRAM_NODE *child1;
    FUNCTION_MARKER(0x80017F4Cu, "SLUS_005.10");
    x = (node->area.x);
    y = (node->area.y);
    width = (node->area.w);
    child0 = vram_create_node(node, 0u, x, y, width, split);
    x = (node->area.x);
    width = (node->area.w);
    y = (node->area.y);
    height = (node->area.h);
    y += split;
    height -= split;
    child1 = vram_create_node(node, 0u, x, y, width, height);
    node->kind = 3u;
    node->child0 = child0;
    node->child1 = child1;
    return child1;
}

VRAM_NODE *vram_allocate(uint32 width, uint32 height, uint32 width_alignment, uint32 height_alignment, uint32 max_width, uint32 max_height)
{
    VRAM_NODE *node, *parent, *sibling;
    uint32 kind;
    sint32 region_width;
    sint32 region_height;
    uint32 x;
    uint32 y;
    uint32 x_mask;
    uint32 y_mask;
    sint32 x_slack;
    sint32 y_slack;
    uint32 val;
    uint32 negative;
    FUNCTION_MARKER(0x80018124u, "SLUS_005.10");
    node = vram_root;
    x_mask = width_alignment - 1u;
    y_mask = height_alignment - 1u;
    x_slack = max_width - width;
    y_slack = max_height - height;
    if (node == 0u)
        goto out_of_vram;
iteration:
    kind = node->kind;
    if (kind == 1u)
        goto backtrack;
    if (kind == 0u)
    {
        region_width = (node->area.w);
        if (region_width < (sint32)width)
            goto backtrack;
        region_height = (node->area.h);
        if (region_height < (sint32)height)
            goto backtrack;
        x = (node->area.x);
        val = (x_slack < (sint32)(x & x_mask));
        negative = -x;
        if (val != 0u)
        {
            if (region_width < (sint32)(width + (negative & x_mask)))
                goto backtrack;
        }
        y = (node->area.y);
        negative = -y;
        if (y_slack < (sint32)(y & y_mask))
        {
            if (region_height < (sint32)(height + (negative & y_mask)))
                goto backtrack;
        }
        if (val != 0u)
        {
            (void)vram_split_x(node, (-x) & x_mask);
            node = node->child1;
        }
        region_width = (node->area.w);
        if ((sint32)width < region_width)
        {
            (void)vram_split_x(node, width);
            node = node->child0;
        }
        y = (node->area.y);
        if (y_slack < (sint32)(y & y_mask))
        {
            (void)vram_split_y(node, (-y) & y_mask);
            node = node->child1;
        }
        region_height = (node->area.h);
        if ((sint32)height < region_height)
        {
            (void)vram_split_y(node, height);
            node = node->child0;
        }
        node->kind = 1u;
        return node;
    }
    if (kind == 2u)
    {
        sibling = node->child0;
        val = sibling->kind;
        if (val != 1u)
        {
            region_width = (sibling->area.w);
            if (region_width >= (sint32)width)
                goto descend;
        }
        sibling = node->child1;
        val = sibling->kind;
        if (val == 1u)
            goto backtrack;
        region_width = (sibling->area.w);
        if (region_width < (sint32)width)
            goto backtrack;
        goto descend;
    }
    if (kind == 3u)
    {
        sibling = node->child0;
        val = sibling->kind;
        if (val != 1u)
        {
            region_height = (sibling->area.h);
            if (region_height >= (sint32)height)
                goto descend;
        }
        sibling = node->child1;
        val = sibling->kind;
        if (val == 1u)
            goto backtrack;
        region_height = (sibling->area.h);
        if (region_height < (sint32)height)
            goto backtrack;
        goto descend;
    }
    goto iteration;
descend:
    node = sibling;
    if (node != 0u)
        goto iteration;
    goto out_of_vram;
backtrack:
    parent = node->parent;
    while (parent != NULL)
    {
        parent = node->parent;
        sibling = parent->child1;
        if (node != sibling)
            break;
        node = parent;
        parent = node->parent;
    }
    node = node->parent;
    if (node == 0u)
        goto out_of_vram;
    node = node->child1;
    if (node != 0u)
        goto iteration;
out_of_vram:
    GAME_DEBUG_FPRINTF(stderr, "VRAM allocation failed: %u x %u\n", width, height);
    abort();
}

static VRAM_NODE *vram_find(uint32 x, uint32 y)
{
    VRAM_NODE *node, *parent, *sibling;
    uint32 kind, val;
    FUNCTION_MARKER(0x80018470u, "SLUS_005.10");
    node = vram_root;
    while (node != 0u)
    {
        kind = node->kind;
        if (kind == 1u)
        {
            val = (node->area.x);
            if (val == x)
            {
                val = (node->area.y);
                if (val == y)
                    return node;
            }
        }
        else if (kind != 0u)
        {
            if (kind >= 4u)
                continue;
            node = node->child0;
            continue;
        }
        parent = node->parent;
        while (parent != NULL)
        {
            parent = node->parent;
            sibling = parent->child1;
            if (node != sibling)
                break;
            node = parent;
            parent = node->parent;
        }
        node = node->parent;
        if (node == 0u)
            break;
        node = node->child1;
        continue;
    }
    return node;
}

void vram_initialize_playfield(uint32 clear)
{
    FUNCTION_MARKER(0x80017FD4u, "SLUS_005.10");
    if (clear != 0u)
        vram_clear();
    vram_destroy();
    vram_root = vram_create_node(NULL, 0u, 0u, 0u, 1024u, 512u);
    vram_split_x(vram_root, 320u);
    vram_split_y(vram_root->child0, 480u);
    vram_root->child0->child0->kind = 1u;
    vram_split_y(vram_root->child1, 256u);
}

void vram_initialize_menu(uint32 optional_split)
{
    FUNCTION_MARKER(0x80018080u, "SLUS_005.10");
    vram_destroy();
    vram_root = vram_create_node(NULL, 0u, 0u, 0u, 1024u, 512u);
    vram_split_x(vram_root, 640u);
    vram_split_y(vram_root->child0, 480u);
    vram_root->child0->child0->kind = 1u;
    if (optional_split != 0u)
        vram_split_y(vram_root->child1, 256u);
}

uint32 vram_release(VRAM_NODE *node, uint32 result)
{
    VRAM_NODE *parent, *sibling;
    FUNCTION_MARKER(0x800183ECu, "SLUS_005.10");
    parent = node->parent;
    while (parent != NULL)
    {
        sibling = node == parent->child0 ? parent->child1 : parent->child0;
        result = sibling->kind;
        if (result != 0u)
            break;
        free(node);
        free(sibling);
        node = parent;
        node->child0 = NULL;
        node->child1 = NULL;
        parent = node->parent;
    }
    node->kind = 0u;
    return result;
}

uint32 vram_release_at(uint32 x, uint32 y)
{
    VRAM_NODE *node;
    FUNCTION_MARKER(0x80018530u, "SLUS_005.10");
    node = vram_find(x, y);
    if (node == NULL)
        return 0u;
    vram_release(node, 0u);
    return 1u;
}

uint32 vram_release_clut(uint32 clut)
{
    FUNCTION_MARKER(0x8001859Cu, "SLUS_005.10");
    return vram_release_at((clut & 63u) << 4, (clut & 65535u) >> 6);
}

VRAM_NODE *vram_save_rect(const PSX_RECT *rect)
{
    VRAM_NODE *node;
    FUNCTION_MARKER(0x8001A24Cu, "SLUS_005.10");
    node = vram_allocate(((sint32)rect->w), ((sint32)rect->h), 1u, 1u, 1u, 1u);
    MoveImage((PSX_RECT *)rect, node->area.x, node->area.y);
    return node;
}

VRAM_NODE *vram_save_region(uint32 x, uint32 y, uint32 width, uint32 height)
{
    PSX_RECT rect;
    VRAM_NODE *node;
    FUNCTION_MARKER(0x8001A1E8u, "SLUS_005.10");
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = (sint16)width;
    rect.h = (sint16)height;
    node = vram_allocate(width, height, 1u, 1u, 1u, 1u);
    MoveImage(&rect, node->area.x, node->area.y);
    return node;
}

uint32 vram_blit(VRAM_NODE *node, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8001A2ACu, "SLUS_005.10");
    return MoveImage(&node->area, x, y);
}
