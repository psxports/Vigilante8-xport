#ifndef OBJECT_H
#define OBJECT_H

#include <stddef.h>

#include "resource.h"
#include "model.h"
#include "psx.h"
#include "dll/shell.h"
#include "road.h"
#include "hd.h"

typedef struct OBJECT_HANDLER OBJECT_HANDLER;
typedef struct PARTICLE_POOL PARTICLE_POOL;

typedef struct OBJECT_TYPE
{
    size_t size;
    void (*release)(OBJECT *object);
} OBJECT_TYPE;

typedef struct OBJECT_FACTORY
{
    const OBJECT_TYPE *type;
    OBJECT *(*create)(RESOURCE *res, uint32 idx);
} OBJECT_FACTORY;

typedef struct OBJECT_REF
{
    OBJECT *object, *owner;
    struct OBJECT_REF *target_next, **target_back;
    struct OBJECT_REF *owner_next, **owner_back;
} OBJECT_REF;

typedef struct DEBRIS_MOTION
{
    SVECTOR3 spin;
    uint8 bounces, active;
    VECTOR3 vel;
    OBJECT_REF target;
} DEBRIS_MOTION;

struct OBJECT
{
    uint32 flags;
    uint8 kind;
    sint8 voice;
    sint16 id;
    sint8 state;
    uint8 phase;
    uint16 tpl;

    uint16 counter;

    uint16 attrib;
    MATRIX matrix;
    MODEL *model;
    OBJECT *next, *child;
    /* previous sibling or parent in the hierarchy back chain */
    OBJECT *back;
    SVECTOR3 rot;
    uint16 anim_tick;
    VECTOR3 pos;
    uint32 extent;
    RESOURCE *res;
    COLLISION_VIEW shape;
    RESOURCE_DATA anim;
    const OBJECT_HANDLER *handler;
    MODEL *lod_model;
    uint32 lod_distance;

    union
    {
        GROUND_MODEL *ground;
        OBJECT_TEMPLATE *definition;
    } slot;

    OBJECT_REF support;

    union
    {
        OBJECT_REF link;
        OBJECT_TEMPLATE *definition;
        PARTICLE_POOL *pool;
    } target;

    TEXTURE *hud_tex;
    const OBJECT_TYPE *type;
    const OBJECT_FACTORY *factory;
    DEBRIS_MOTION debris;
    OBJECT_REF *references, *owned_references;
    OBJECT *release_next;
    uint32 release_queued;
#if USE_NET
    uint32 net_id;
    // immutable damage author marker and optional human token, independent of body/slot reuse
    uint32 net_owner, net_token;
#endif
    HD_TRANSFORM hd_transform;
    float hd_previous_extent, hd_current_extent;
    uint64 hd_capture_tick;
};

extern const OBJECT_TYPE object_base_type;

typedef struct DAMAGE_STAGE_TIMER
{
    OBJECT object;
    OBJECT_REF owner;
} DAMAGE_STAGE_TIMER;

extern const OBJECT_TYPE damage_stage_timer_type;

typedef struct TERRAIN_SURFACE TERRAIN_SURFACE;
typedef struct COLLISION_CONTACT COLLISION_CONTACT;

typedef enum OBJECT_EVENT_VALUE_KIND
{
    OBJECT_EVENT_SCALAR,
    OBJECT_EVENT_OBJECT
} OBJECT_EVENT_VALUE_KIND;

typedef union OBJECT_EVENT_VALUE
{
    uint32 scalar;
    OBJECT *object;
} OBJECT_EVENT_VALUE;

/* event arguments are borrowed only for this call */
typedef struct OBJECT_EVENT
{
    OBJECT_EVENT_VALUE_KIND val_kind;
    OBJECT_EVENT_VALUE val;
    COLLISION_CONTACT *contact;
    const TERRAIN_SURFACE *surface;
    const sint32 *point;
    RESOURCE_DATA anim;
} OBJECT_EVENT;

/* this method returns scalar event results; pointer queries remain outside it */
struct OBJECT_HANDLER
{
    sint32 (*event)(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
};

sint32 object_event(const OBJECT_HANDLER *handler, OBJECT *object, uint32 mode, const OBJECT_EVENT *event);
sint32 object_default_callback(OBJECT *object, uint32 mode, const OBJECT_EVENT *event);

uint32 object_apply_damage(OBJECT *object, uint32 damage);
uint32 object_count_damage_stages(const OBJECT *object);

extern const OBJECT_HANDLER object_default_handler, level_default_handler;
extern const OBJECT_HANDLER main_sun_lens_flare_handler;
extern const OBJECT_FACTORY main_sun_lens_flare_factory;

typedef struct OBJECT_CLASS
{
    const OBJECT_FACTORY *factory;
    const OBJECT_HANDLER *handler;
} OBJECT_CLASS;

typedef struct OBJECT_CLASS_NAME
{
    const char *name;
    const OBJECT_CLASS *object_class;
} OBJECT_CLASS_NAME;

typedef struct OBJECT_CLASS_TABLE
{
    const OBJECT_CLASS_NAME *entries;
    uint32 count;
} OBJECT_CLASS_TABLE;

extern const OBJECT_CLASS_TABLE object_main_classes;
extern const OBJECT_CLASS object_default_class, level_default_class;

const OBJECT_CLASS *object_class_find(const OBJECT_CLASS_TABLE *table, const char *name);
const OBJECT_CLASS_TABLE *object_class_table_for_level(const char *path);

typedef struct OBJECT_NODE
{
    struct OBJECT_NODE *next, *prev;
    OBJECT *object;
    uint32 deadline;
} OBJECT_NODE;

typedef sint32 (*OBJECT_NODE_VISITOR)(OBJECT_NODE *node, void *context);

typedef struct OBJECT_LIST
{
    OBJECT_NODE head, tail;
} OBJECT_LIST;

extern OBJECT_LIST object_active, object_srcs, object_updating;
extern OBJECT_LIST object_animated, object_scheduled, object_persistent_effects;

void object_list_init(OBJECT_LIST *list);
void object_lists_reset(void);
OBJECT_NODE *object_node_take(OBJECT *object);
void object_node_recycle(OBJECT_NODE *node);
OBJECT_NODE *object_list_add(OBJECT_LIST *list, OBJECT *object);
uint32 object_list_remove(OBJECT_LIST *list, OBJECT *object);
OBJECT_NODE *object_list_clear(OBJECT_LIST *list);
OBJECT_NODE *object_list_release(OBJECT_LIST *list);
OBJECT_NODE *object_list_find(const OBJECT_LIST *list, const OBJECT *object);
OBJECT_NODE *object_list_find_id(const OBJECT_LIST *list, uint32 kind, const OBJECT *excluded);
OBJECT *object_list_get_id(const OBJECT_LIST *list, sint32 kind, const OBJECT *excluded);
OBJECT *object_list_get_id_first(const OBJECT_LIST *list, uint32 kind);
uint32 object_list_count_eligible(const OBJECT_LIST *list, uint32 mask);
OBJECT *object_list_nth_eligible(const OBJECT_LIST *list, uint32 mask, uint32 idx);

uint32 object_list_count(const OBJECT_LIST *list);
OBJECT_NODE *object_schedule(OBJECT *object, uint32 delay);

sint32 object_list_send_event(const OBJECT_LIST *list, uint32 mode, const OBJECT_EVENT *event, sint32 initial_result);
sint32 object_list_visit(const OBJECT_LIST *list, OBJECT_NODE_VISITOR callback, void *context, sint32 initial_result);

void object_run_updates(uint32 ticks);
void object_run_scheduled(uint32 time);
OBJECT_NODE *object_find_registered_node(const OBJECT *object);

typedef struct OBJECT_TREE
{
    uint32 kind;

    union
    {
        OBJECT_LIST objects;

        struct
        {
            uint32 split;
            struct OBJECT_TREE *child[2];
        } branch;
    };
} OBJECT_TREE;

extern OBJECT_TREE *object_tree;
OBJECT *object_find_id(sint32 kind);
OBJECT *object_find_static_id(sint32 kind);

sint32 object_tree_visit(const OBJECT_TREE *tree, OBJECT_NODE_VISITOR callback, void *context);
sint32 object_send_event_everywhere(uint32 mode, const OBJECT_EVENT *event, sint32 initial_result);
sint32 object_tree_broadcast_event(uint32 mode, const OBJECT_EVENT *event);
void object_tree_release(OBJECT_TREE *tree);
OBJECT_NODE *object_tree_find_node(OBJECT_TREE *tree, const OBJECT *object);
OBJECT *object_tree_find_id(OBJECT_TREE *tree, sint32 kind, const OBJECT *excluded);
void object_tree_insert(OBJECT_TREE *tree, OBJECT_NODE *node);

void object_tree_draw_bounds(OBJECT_TREE *node, sint32 min_x, sint32 max_x, sint32 min_z, sint32 max_z);

OBJECT_NODE *object_find_static_node(const OBJECT *object);

OBJECT *object_find_static_id_except(sint32 kind, const OBJECT *excluded);
OBJECT *object_tree_find_in_area(OBJECT_TREE *tree, sint32 minimum, sint32 maximum, const sint32 *bounds);

sint32 object_animate(OBJECT *object, uint32 time);
uint8 *object_reset_anim(OBJECT *object);
uint8 *object_restart_anim(OBJECT *object);

sint32 object_animate_tree(OBJECT *object, uint32 time);
void object_animate_list(uint32 time);

MATRIX *object_template_matrix(MATRIX *dst, const OBJECT_TEMPLATE *desc);

#define OBJECT_REMOVE_CONSUMED 0x80000000u

#if USE_NET
void object_inherit_credit(OBJECT *object, const OBJECT *source);
#endif
void object_ref_set(OBJECT_REF *reference, OBJECT *owner, OBJECT *target);
void object_ref_clear(OBJECT_REF *reference);

void object_borrow_begin(void);
void object_borrow_end(void);
#if USE_NET
sint32 object_checkpoint_ready(void);
uint32 object_nodes_available(void);
#endif

void object_dispose(OBJECT *object);
void object_destroy(OBJECT *object);
void object_destroy_tree(OBJECT *node);
void object_free_active_tree(OBJECT *object);
void object_free_active(OBJECT *object);
void object_free_node(OBJECT_NODE *node);
uint32 object_remove_registered(OBJECT *object);
uint32 object_remove_with_level_event(OBJECT *object, uint32 val);

/* extended factories and registered lists migrate with their typed owners */
OBJECT *object_create_hierarchy(RESOURCE *res, uint32 idx, const OBJECT_TYPE *type, uint32 flags);
OBJECT *object_create_template(RESOURCE *res, const OBJECT_TEMPLATE *desc, const OBJECT_TYPE *type);
uint32 object_append_child(OBJECT *parent, OBJECT *child);
uint32 object_attach_template(OBJECT *parent, const OBJECT_TEMPLATE *desc, OBJECT *node);
OBJECT *object_allocate(const OBJECT_TYPE *type);
OBJECT *object_create_factory(const OBJECT_FACTORY *factory, RESOURCE *res, uint32 idx, uint32 flags);
OBJECT *object_detach(OBJECT *object);
OBJECT *object_parent(const OBJECT *object);
OBJECT_NODE *object_register(OBJECT *object);
OBJECT_NODE *object_activate(OBJECT *object);
OBJECT *object_deactivate(OBJECT *object);
OBJECT_NODE *object_enable_updates(OBJECT *object);
OBJECT_NODE *object_enable_anim(OBJECT *object);
uint32 object_disable_anim(OBJECT *object);
uint32 object_cancel_schedule(OBJECT *object);

extern const OBJECT_HANDLER object_anim_release_handler;

extern const OBJECT_HANDLER object_anim_destroy_handler;

extern const OBJECT_HANDLER object_parent_anim_end_handler;
OBJECT *object_retarget_hierarchy(OBJECT *object, RESOURCE *res, uint32 idx, uint32 flags);
uint32 object_replace_geometry(OBJECT *object, RESOURCE *res, uint32 idx, OBJECT *effects);
const MATRIX *object_world_matrix(const OBJECT *object);
MATRIX *object_update_matrix(OBJECT *node);
uint32 object_update_extent(OBJECT *node);

void object_create_ground_model(OBJECT *object, MODEL *model);
void object_create_unit_ground_model(OBJECT *object, MODEL *model);
sint32 object_ground_snapshot(const OBJECT *object, MATRIX *output);
void object_attach_standard_effect(OBJECT *object);
void object_attach_vehicle_effect(OBJECT *object);

MATRIX *object_compose_template_matrix(MATRIX *dst, const OBJECT *object, const OBJECT_TEMPLATE *desc, uint32 *template_word);

uint32 object_look_at(OBJECT *object, uint32 x, uint32 y, uint32 z);

OBJECT *object_src_find_nearest(const sint32 *pos);

OBJECT *object_clone(const OBJECT *src);

OBJECT *object_clone_src(uint32 kind);

uint32 object_prepare_lod(OBJECT *object);

uint32 object_disable_updates(OBJECT *object);

uint32 object_advance_damage_stage(OBJECT *object);
uint32 object_update_col_flags(OBJECT *object);

OBJECT *object_prepend_child(OBJECT *owner, OBJECT *inserted);
OBJECT *object_hierarchy_root(OBJECT *object);

extern const OBJECT_HANDLER object_forward_parent_handler;

MATRIX *object_align_ground(const OBJECT *object, const sint32 *point, MATRIX *output);

void render_object(OBJECT *object);
void render_node_tree(OBJECT *object, const MATRIX *parent_matrix);
void object_list_draw(const OBJECT_LIST *list);
void scene_draw_directional_model(const OBJECT *object, const SVECTOR *light, uint32 *ordering);

void scene_draw_point_model(ROAD_JUNCTION *object);

typedef struct RIGID_OBJECT RIGID_OBJECT;
uint32 object_apply_force(RIGID_OBJECT *object, const sint32 *vel, const sint32 *point);

#endif
