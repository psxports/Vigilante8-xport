#ifndef HD_H
#define HD_H

#include "xport.h"
#include "model.h"
#include "vid.h"

typedef struct HD_POSE
{
    MATRIXF source;
    QUATF rotation;
    float stretch[3][3];
} HD_POSE;

typedef struct HD_TRANSFORM
{
    HD_POSE previous, current;
    sint32 valid;
} HD_TRANSFORM;

void hd_transform_reset(HD_TRANSFORM *transform);
void hd_ground_detach(GROUND_MODEL *ground);
void hd_transform_capture(HD_TRANSFORM *transform, const MATRIX *matrix, sint32 reset);
sint32 hd_transform_read(const HD_TRANSFORM *transform, float fraction, MATRIXF *matrix);

typedef struct HD_MODEL_PRIMITIVE
{
    const MODEL_SOURCE_PRIM *source;
    uint32 format, bytes;
} HD_MODEL_PRIMITIVE;

typedef struct HD_MODEL_TRIANGLE
{
    VID_VERTEX16 vertices[3];
    uint16 material;
    uint8 textured, gouraud, lit, format;
} HD_MODEL_TRIANGLE;

sint32 hd_model_primitive(const MODEL *model, uint32 offset, HD_MODEL_PRIMITIVE *primitive);
sint32 hd_model_triangle(const MODEL *model, const HD_MODEL_PRIMITIVE *primitive, HD_MODEL_TRIANGLE *triangle);

typedef struct HD_MODEL_ELEMENT
{
    HD_MODEL_PRIMITIVE primitive;
    uint32 first, count;
    uint16 material;
    uint16 page;
    uint8 textured, gouraud, lit, overlay, ordered;
} HD_MODEL_ELEMENT;

/* source views remain borrowed until the owning model and resource are released */
typedef struct HD_MODEL_MESH
{
    VID_GEOMETRY *geometry;
    HD_MODEL_ELEMENT *elements;
    uint32 count, overlays, ordered;
} HD_MODEL_MESH;

HD_MODEL_MESH *hd_model_mesh_create(const MODEL *model, const RESOURCE *resource);
void hd_model_mesh_free(HD_MODEL_MESH *mesh);
VID_SHADER *hd_model_color_shader_create(void);
VID_SHADER *hd_model_texture_shader_create(void);

enum
{
    HD_TEXTURED = 1,
    HD_FILTERED = 2,
    HD_RAW_TEXTURE = 4,
    HD_REPEAT_X = 8,
    HD_REPEAT_Y = 16,
    HD_DYNAMIC_TEXTURE = 32
};

typedef struct HD_VRAM
{
    VID_TEXTURE *image;
    uint32 version;
    sint32 valid;
} HD_VRAM;

sint32 hd_vram_update(HD_VRAM *vram);
void hd_vram_free(HD_VRAM *vram);

typedef struct HD_MODEL_MOTION
{
    VID_TEXTURE *image;
    SVECTOR *samples;
    uint32 count, current;
    sint32 dirty;
} HD_MODEL_MOTION;

HD_MODEL_MOTION *hd_model_motion_create(const MODEL *model);
/* capture once after a completed logic step, never during redraw */
sint32 hd_model_motion_capture(HD_MODEL_MOTION *motion, const MODEL *model, sint32 reset);
void hd_model_motion_upload(HD_MODEL_MOTION *motion);
void hd_model_motion_free(HD_MODEL_MOTION *motion);

typedef struct HD_MODEL_MATERIALS
{
    VID_TEXTURE *image;
    uint16 *samples;
    uint32 count;
    sint32 dirty;
} HD_MODEL_MATERIALS;

HD_MODEL_MATERIALS *hd_model_materials_create(const MODEL *model);
/* freeze descriptor changes before any views are queued for the frame */
sint32 hd_model_materials_capture(HD_MODEL_MATERIALS *materials, const MODEL *model);
void hd_model_materials_upload(HD_MODEL_MATERIALS *materials);
void hd_model_materials_free(HD_MODEL_MATERIALS *materials);

void hd_model_attach(MODEL *model, const RESOURCE *resource);
void hd_model_detach(MODEL *model);
void hd_model_baked_color(MODEL *model, uint32 primitive, uint32 corner, const RGBC *color);
sint32 hd_model_prepare(MODEL *model);
sint32 hd_model_capture(MODEL *model, sint32 reset);

typedef struct OBJECT OBJECT;
typedef struct OBJECT_LIST OBJECT_LIST;
typedef struct OBJECT_TREE OBJECT_TREE;
sint32 hd_object_capture(OBJECT *object, uint64 tick, sint32 reset);
sint32 hd_list_capture(const OBJECT_LIST *list, uint64 tick, sint32 reset);
sint32 hd_tree_capture(const OBJECT_TREE *tree, uint64 tick, sint32 reset);
sint32 hd_object_world_matrix(const OBJECT *object, float fraction, MATRIXF *matrix);
sint32 hd_camera_view_matrix(const OBJECT *object, float fraction, MATRIXF *matrix);

typedef struct HD_ATMOSPHERE
{
    VEC3F color, horizon;
    float near_a, near_b, far_a, far_b;
    sint32 enabled, near_squared;
} HD_ATMOSPHERE;

typedef struct HD_MODEL_DRAW
{
    MATRIXF view, light, color;
    VEC3F ambient;
    float focal_x, focal_y, near_z, far_z, fraction;
    float viewport_width, viewport_height;
    float logical_height;
    uint32 flare_mode;
    float flare_sample_x, flare_sample_y;
    VID_TEXTURE *flare_visibility;
    uint32 flare_slot, flare_ready;
    float line_near_z;
    float center_x, center_y;
    float depth_bias;
    HD_ATMOSPHERE atmosphere;
    MATRIXF shadow_world;
    uint32 shadows, shadow_depth;
} HD_MODEL_DRAW;

typedef struct HD_MODEL_PASS
{
    VID_SHADER *shader;
    VID_TEXTURE *vram;
    uint32 blend, stp_class, depth_test, depth_write, cull, mask, surface_write;
    float opacity, intensity;
} HD_MODEL_PASS;

sint32 hd_model_submit(MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_PASS *pass, uint32 first, uint32 count);

typedef struct HD_BLEND_QUEUE HD_BLEND_QUEUE;

typedef struct HD_MODEL_RENDER
{
    VID_SHADER *color, *textured;
    VID_TEXTURE *vram;
    uint16 page;
    uint32 depth_test, depth_write, cull, output_mask;
    HD_BLEND_QUEUE *blended;
} HD_MODEL_RENDER;

/* the caller supplies an already ordered triangle range, not a global material sort */
sint32 hd_model_render(MODEL *model, const HD_MODEL_DRAW *draw, const HD_MODEL_RENDER *render, uint32 first, uint32 count);

typedef struct HD_BITMAP HD_BITMAP;
/* decoded original asset pixels, never a captured software framebuffer */
HD_BITMAP *hd_bitmap_decode(const void *asset, uint32 bytes, uint32 width, uint32 height, uint32 flags);
sint32 hd_bitmap_draw(HD_BITMAP *image, const PSX_RECT *destination, float offset_x, float offset_y, float width, float height);
sint32 hd_bitmap_upload(HD_BITMAP *image, const PSX_RECT *destination);
void hd_bitmap_free(HD_BITMAP *image);

typedef struct HD_UI HD_UI;
struct GpuDrawPrimitive;
HD_UI *hd_ui_create(void);
void hd_ui_free(HD_UI *ui);
void hd_ui_clear(HD_UI *ui);
/* append decoded UI only before submission, preserving SDK command order */
sint32 hd_ui_append(HD_UI *ui, const struct GpuDrawPrimitive *primitive);
/* source offset and logical extent select centering or explicit HUD edge anchors */
sint32 hd_ui_draw(HD_UI *ui, VID_TEXTURE *vram, float offset_x, float offset_y, float width, float height);

sint32 hd_shaders_initialize(void);
sint32 hd_game_begin(uint32 split, const DISPENV *display, sint32 active);
sint32 hd_game_mode(sint32 active);
MATRIXF hd_matrix_float(const MATRIX *source);
#if USE_NET
sint32 hd_object_screen(const OBJECT *object, const MATRIXF *camera, float fraction, float projection, float width, float height, float *x, float *y);
#endif
void hd_game_view(uint32 index, const OBJECT *camera, uint32 projection, uint32 logical_height);
void hd_game_indicator(MODEL *model, const MATRIX *matrix);
sint32 hd_game_target(const OBJECT *target, MODEL *model, uint32 scale);
void hd_game_reset_camera(const OBJECT *camera);
void hd_game_ui(const uint32 *first, const uint32 *end);
void hd_game_ui_end(void);
struct SCENE_FLARES;
void hd_game_flares(struct SCENE_FLARES *snapshot);
void hd_game_world(const uint32 *ordering);
sint32 hd_game_active(void);
sint32 hd_world_snapshot(uint64 tick, sint32 reset);
sint32 hd_game_present(float fraction);
sint32 hd_game_finish_og(const PSX_RECT *source);
sint32 hd_game_transition_source(void);
void hd_game_end(void);
sint32 hd_pause_begin(void);
sint32 hd_pause_mode(void);
sint32 hd_pause_ui_begin(DRAWENV *environment);
sint32 hd_pause_ui_end(void);
sint32 hd_pause_present(void);
sint32 hd_pause_transition_source(void);
void hd_pause_end(void);

sint32 hd_menu_begin(const void *asset, uint32 bytes);
sint32 hd_menu_mode(void);
sint32 hd_menu_active(void);
sint32 hd_menu_ui_begin(void);
sint32 hd_menu_ui_end(void);
void hd_menu_cursor(OBJECT *cursor, const PSX_RECT *rectangle);
sint32 hd_menu_preview(uint32 index, OBJECT *object, const PSX_RECT *rectangle, sint32 center_x, sint32 center_y);
sint32 hd_menu_preview_nodes(uint32 index, uint32 ambient);
sint32 hd_menu_preview_surface(uint32 index, const PSX_RECT *surface);
void hd_menu_preview_background(uint32 index, sint32 clear, uint32 color);
sint32 hd_menu_preview_layer(uint32 index, uint32 after);
sint32 hd_menu_preview_underlay(uint32 index, uint32 before);
sint32 hd_menu_overlay_begin(uint32 index);
sint32 hd_menu_overlay_end(uint32 index);
sint32 hd_menu_layer(uint32 index, const void *asset, uint32 bytes, const PSX_RECT *rectangle);
sint32 hd_menu_video(uint32 index, const uint8 *rgb, uint32 bytes, const PSX_RECT *rectangle);
sint32 hd_menu_og_frame(void);
sint32 hd_menu_prepare_native(void);
sint32 hd_menu_present(float fraction);
sint32 hd_menu_transition_source(void);
void hd_menu_end(void);

sint32 hd_loading_begin(const TIM_IMAGE *badge);
sint32 hd_loading_image(const void *asset, uint32 bytes);
sint32 hd_loading_ui_begin(uint32 layer);
sint32 hd_loading_ui_end(const TEXTURE *texture);
sint32 hd_loading_present(void);
void hd_loading_end(void);

/* image feedback belongs to the transition, not paused scene redraw */
sint32 hd_transition_capture(void);
sint32 hd_transition_present(float ticks);
sint32 hd_fade_present(float fields);
void hd_transition_clear(void);

typedef struct HD_CLOCK
{
    uint64 processed;
    uint32 fields_per_step;
} HD_CLOCK;

void hd_clock_reset(HD_CLOCK *clock, uint64 field, uint32 fields_per_step);
uint32 hd_clock_due(HD_CLOCK *clock, uint64 field, sint32 *discontinuity);
void hd_clock_step(HD_CLOCK *clock);
float hd_clock_phase(const HD_CLOCK *clock, uint64 field, float fraction);

#endif
