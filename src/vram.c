#include <stdlib.h>

#include "game.h"
#include "vram.h"
#include "psx_gpu.h"

static VRAM_NODE *vram_root;

static VRAM_NODE *vram_create_node(VRAM_NODE *parent, uint32 kind, uint32 x, uint32 y, uint32 width, uint32 height)
{
    VRAM_NODE *node = (VRAM_NODE *)calloc(1, sizeof(*node));
    FUNCTION_MARKER(0x80017E3C, "SLUS_005.10");
    XASSERT(node != NULL);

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
    FUNCTION_MARKER(0x80017DB4, "SLUS_005.10");
    if (node->kind - 2 < 2)
    {
        vram_destroy_node(node->child0);
        vram_destroy_node(node->child1);
    }
    free(node);
}

void vram_destroy(void)
{
    FUNCTION_MARKER(0x80017E0C, "SLUS_005.10");
    if (vram_root != NULL)
    {
        vram_destroy_node(vram_root);
        vram_root = NULL;
    }
}

void vram_clear(void)
{
    DRAWENV environment;
    FUNCTION_MARKER(0x80017D5C, "SLUS_005.10");
    SetDefDrawEnv(&environment, 0, 0, 1024, 512);
    environment.isbg = 1;
    environment.dfe = 1;
    PutDrawEnv(&environment);
}

static VRAM_NODE *vram_split_x(VRAM_NODE *node, uint32 split)
{
    uint32 x;
    uint32 width;
    VRAM_NODE *child0;
    VRAM_NODE *child1;
    FUNCTION_MARKER(0x80017EC4, "SLUS_005.10");
    child0 = vram_create_node(node, 0, node->area.x, node->area.y, split, node->area.h);
    x = node->area.x;
    width = node->area.w;
    width -= split;
    x += split;
    child1 = vram_create_node(node, 0, x, node->area.y, width, node->area.h);
    node->kind = 2;
    node->child0 = child0;
    node->child1 = child1;
    return child1;
}

static VRAM_NODE *vram_split_y(VRAM_NODE *node, uint32 split)
{
    uint32 y;
    uint32 height;
    VRAM_NODE *child0;
    VRAM_NODE *child1;
    FUNCTION_MARKER(0x80017F4C, "SLUS_005.10");
    child0 = vram_create_node(node, 0, node->area.x, node->area.y, node->area.w, split);
    y = node->area.y;
    height = node->area.h;
    y += split;
    height -= split;
    child1 = vram_create_node(node, 0, node->area.x, y, node->area.w, height);
    node->kind = 3;
    node->child0 = child0;
    node->child1 = child1;
    return child1;
}

VRAM_NODE *vram_allocate(uint32 width, uint32 height, uint32 width_alignment, uint32 height_alignment, uint32 max_width, uint32 max_height)
{
    VRAM_NODE *node, *parent, *sibling, *boundary = NULL;
    uint32 x;
    uint32 y;
    uint32 x_mask;
    uint32 y_mask;
    sint32 x_slack;
    sint32 y_slack;
    uint32 val;
    uint32 negative;
    sint32 palette_rows = 0;
    FUNCTION_MARKER(0x80018124, "SLUS_005.10");
    node = vram_root;
#if USE_NET && GPU_VRAM_HEIGHT == 1024
    if (input_players_active() && node != NULL && node->kind == 3 && node->area.h == 1024)
    {
        // separate single palettes from contiguous seventeen-row fog tables
        if (node->child1->kind == 0)
            vram_split_y(node->child1, 256);
        if (node->child0->child1->kind == 0)
            vram_split_y(node->child0->child1, 478);
        palette_rows = width_alignment == 16 && height_alignment == 1 && max_height == 1;
        if (palette_rows)
        {
            node = node->child0->child1;
            node = height == 17 ? node->child1 : node->child0;
        }
        else
            node = node->child1;
        boundary = node->parent;
    }
#endif
    x_mask = width_alignment - 1;
    y_mask = height_alignment - 1;
    x_slack = max_width - width;
    y_slack = max_height - height;
    if (node == 0)
        goto out_of_vram;
iteration:;
    if (node->kind == 1)
        goto backtrack;
    if (node->kind == 0)
    {
        if (node->area.w < (sint32)width)
            goto backtrack;
        if (node->area.h < (sint32)height)
            goto backtrack;
        if (palette_rows && node->area.h > (sint32)height)
        {
            vram_split_y(node, height);
            node = node->child0;
        }
        x = node->area.x;
        val = x_slack < (sint32)(x & x_mask);
        negative = 0 - x;
        if (val != 0)
        {
            if (node->area.w < (sint32)(width + (negative & x_mask)))
                goto backtrack;
        }
        y = node->area.y;
        negative = 0 - y;
        if (y_slack < (sint32)(y & y_mask))
        {
            if (node->area.h < (sint32)(height + (negative & y_mask)))
                goto backtrack;
        }
        if (val != 0)
        {
            vram_split_x(node, (0 - x) & x_mask);
            node = node->child1;
        }
        if ((sint32)width < node->area.w)
        {
            vram_split_x(node, width);
            node = node->child0;
        }
        y = node->area.y;
        if (y_slack < (sint32)(y & y_mask))
        {
            vram_split_y(node, (0 - y) & y_mask);
            node = node->child1;
        }
        if ((sint32)height < node->area.h)
        {
            vram_split_y(node, height);
            node = node->child0;
        }
        node->kind = 1;
        return node;
    }
    if (node->kind == 2)
    {
        sibling = node->child0;
        if (sibling->kind != 1)
        {
            if (sibling->area.w >= (sint32)width)
                goto descend;
        }
        sibling = node->child1;
        if (sibling->kind == 1)
            goto backtrack;
        if (sibling->area.w < (sint32)width)
            goto backtrack;
        goto descend;
    }
    if (node->kind == 3)
    {
        sibling = node->child0;
        if (sibling->kind != 1)
        {
            if (sibling->area.h >= (sint32)height)
                goto descend;
        }
        sibling = node->child1;
        if (sibling->kind == 1)
            goto backtrack;
        if (sibling->area.h < (sint32)height)
            goto backtrack;
        goto descend;
    }
    goto iteration;
descend:
    node = sibling;
    if (node != 0)
        goto iteration;
    goto out_of_vram;
backtrack:
    parent = node->parent;
    while (parent != boundary)
    {
        parent = node->parent;
        sibling = parent->child1;
        if (node != sibling)
            break;
        node = parent;
        parent = node->parent;
    }
    node = node->parent;
    if (node == boundary)
        goto out_of_vram;
    node = node->child1;
    if (node != 0)
        goto iteration;
out_of_vram:

    XASSERT(0);
    return NULL;
}

static VRAM_NODE *vram_find(uint32 x, uint32 y)
{
    VRAM_NODE *node, *parent, *sibling;
    FUNCTION_MARKER(0x80018470, "SLUS_005.10");
    node = vram_root;
    while (node != 0)
    {
        if (node->kind == 1)
        {
            if (node->area.x == x)
            {
                if (node->area.y == y)
                    return node;
            }
        }
        else if (node->kind != 0)
        {
            if (node->kind >= 4)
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
        if (node == 0)
            break;
        node = node->child1;
        continue;
    }
    return node;
}

void vram_initialize_playfield(uint32 clear)
{
    FUNCTION_MARKER(0x80017FD4, "SLUS_005.10");
    if (clear != 0)
        vram_clear();
    vram_destroy();
#if USE_NET && GPU_VRAM_HEIGHT == 1024
    if (input_players_active())
    {
        VRAM_NODE *playfield;
        vram_root = vram_create_node(NULL, 0, 0, 0, 1024, 1024);
        vram_split_y(vram_root, 512);
        playfield = vram_root->child0;
        vram_split_x(playfield, 320);
        vram_split_y(playfield->child0, 480);
        playfield->child0->child0->kind = 1;
        vram_split_y(playfield->child1, 478);
        vram_split_y(vram_root->child1, 256);
        return;
    }
#endif
    vram_root = vram_create_node(NULL, 0, 0, 0, 1024, 512);
    vram_split_x(vram_root, 320);
    vram_split_y(vram_root->child0, 480);
    vram_root->child0->child0->kind = 1;
    vram_split_y(vram_root->child1, 256);
}

void vram_initialize_menu(uint32 optional_split)
{
    FUNCTION_MARKER(0x80018080, "SLUS_005.10");
    vram_destroy();
    vram_root = vram_create_node(NULL, 0, 0, 0, 1024, 512);
    vram_split_x(vram_root, 640);
    vram_split_y(vram_root->child0, 480);
    vram_root->child0->child0->kind = 1;
    if (optional_split != 0)
        vram_split_y(vram_root->child1, 256);
}

uint32 vram_release(VRAM_NODE *node, uint32 result)
{
    VRAM_NODE *parent, *sibling;
    FUNCTION_MARKER(0x800183EC, "SLUS_005.10");
    parent = node->parent;
    while (parent != NULL)
    {
        sibling = node == parent->child0 ? parent->child1 : parent->child0;
        result = sibling->kind;
        if (result != 0)
            break;
        free(node);
        free(sibling);
        node = parent;
        node->child0 = NULL;
        node->child1 = NULL;
        parent = node->parent;
    }
    node->kind = 0;
    return result;
}

uint32 vram_release_at(uint32 x, uint32 y)
{
    VRAM_NODE *node;
    FUNCTION_MARKER(0x80018530, "SLUS_005.10");
    node = vram_find(x, y);
    if (node == NULL)
        return 0;
    vram_release(node, 0);
    return 1;
}

uint32 vram_release_clut(uint32 clut)
{
    FUNCTION_MARKER(0x8001859C, "SLUS_005.10");
    return vram_release_at((clut & 63) << 4, (clut & 65535) >> 6);
}

VRAM_NODE *vram_save_rect(const PSX_RECT *rect)
{
    VRAM_NODE *node;
    FUNCTION_MARKER(0x8001A24C, "SLUS_005.10");
    node = vram_allocate(rect->w, rect->h, 1, 1, 1, 1);
    MoveImage((PSX_RECT *)rect, node->area.x, node->area.y);
    return node;
}

VRAM_NODE *vram_save_region(uint32 x, uint32 y, uint32 width, uint32 height)
{
    PSX_RECT rect;
    VRAM_NODE *node;
    FUNCTION_MARKER(0x8001A1E8, "SLUS_005.10");
    rect.x = (sint16)x;
    rect.y = (sint16)y;
    rect.w = (sint16)width;
    rect.h = (sint16)height;
    node = vram_allocate(width, height, 1, 1, 1, 1);
    MoveImage(&rect, node->area.x, node->area.y);
    return node;
}

uint32 vram_blit(VRAM_NODE *node, uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8001A2AC, "SLUS_005.10");
    return MoveImage(&node->area, x, y);
}
