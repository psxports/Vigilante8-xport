#ifndef OBJECT_LIFECYCLE_H
#define OBJECT_LIFECYCLE_H

#include "psx.h"
#include "object.h"
#include "object_callback.h"
#include "object_registry.h"
#include "campaign.h"
#include "ground_model.h"

#define OBJECT_REMOVE_CONSUMED 0x80000000u

void object_ref_set(OBJECT_REF *reference, OBJECT *owner, OBJECT *target);
void object_ref_clear(OBJECT_REF *reference);

void object_borrow_begin(void);
void object_borrow_end(void);

void object_dispose(OBJECT *object);
void object_destroy(OBJECT *object);
void object_destroy_tree(OBJECT *node);
void object_free_active_tree(OBJECT *object);
void object_free_active(OBJECT *object);
void object_free_node(OBJECT_NODE *node);
uint32 object_remove_registered(OBJECT *object);
uint32 object_remove_with_level_event(OBJECT *object, uint32 val);

/* extended factories and registered lists migrate with their typed owners */
OBJECT *object_create_hierarchy(RESOURCE *resource, uint32 idx, const OBJECT_TYPE *type, uint32 flags);
OBJECT *object_create_template(RESOURCE *resource, const OBJECT_TEMPLATE *desc, const OBJECT_TYPE *type);
uint32 object_append_child(OBJECT *parent, OBJECT *child);
uint32 object_attach_template(OBJECT *parent, const OBJECT_TEMPLATE *desc, OBJECT *node);
OBJECT *object_allocate(const OBJECT_TYPE *type);
OBJECT *object_create_factory(const OBJECT_FACTORY *factory, RESOURCE *resource, uint32 idx, uint32 flags);
OBJECT *object_detach(OBJECT *object);
OBJECT *object_parent(const OBJECT *object);
OBJECT_NODE *object_register(OBJECT *object);
OBJECT_NODE *object_activate(OBJECT *object);
OBJECT *object_deactivate(OBJECT *object);
OBJECT_NODE *object_enable_updates(OBJECT *object);
OBJECT_NODE *object_enable_animation(OBJECT *object);
uint32 object_disable_animation(OBJECT *object);
uint32 object_cancel_schedule(OBJECT *object);

extern const OBJECT_HANDLER object_animation_release_handler;

extern const OBJECT_HANDLER object_animation_destroy_handler;

extern const OBJECT_HANDLER object_parent_animation_end_handler;
OBJECT *object_retarget_hierarchy(OBJECT *object, RESOURCE *resource, uint32 idx, uint32 flags);
uint32 object_replace_geometry(OBJECT *object, RESOURCE *resource, uint32 idx, OBJECT *effects);
const MATRIX *object_world_matrix(const OBJECT *object);
MATRIX *object_update_matrix(OBJECT *node);
uint32 object_update_extent(OBJECT *node);

void object_create_ground_model(OBJECT *object, MODEL *model);
void object_create_unit_ground_model(OBJECT *object, MODEL *model);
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

#endif
