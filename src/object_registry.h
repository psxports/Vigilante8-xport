#ifndef OBJECT_REGISTRY_H
#define OBJECT_REGISTRY_H

#include "object.h"
#include "object_callback.h"

typedef struct OBJECT_NODE
{
    struct OBJECT_NODE *next, *prev;
    OBJECT *object;
    uint32 deadline;
} OBJECT_NODE;

typedef uint32 (*OBJECT_NODE_VISITOR)(OBJECT_NODE *node, void *context);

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

intptr object_list_send_event(const OBJECT_LIST *list, uint32 mode, const OBJECT_EVENT *event, intptr initial_result);
uint32 object_list_visit(const OBJECT_LIST *list, OBJECT_NODE_VISITOR callback, void *context, uint32 initial_result);

void object_run_updates(uint32 ticks);
void object_run_scheduled(uint32 time);
OBJECT_NODE *object_find_registered_node(const OBJECT *object);

#endif
