#ifndef OBJECT_RENDER_H
#define OBJECT_RENDER_H

#include "road_graph.h"
#include "object_registry.h"

void render_object(OBJECT *object);
void render_node_tree(OBJECT *object, const MATRIX *parent_matrix);
void object_list_draw(const OBJECT_LIST *list);
void scene_draw_directional_model(const OBJECT *object, const SVECTOR *light, uint32 *ordering);

void scene_draw_point_model(ROAD_JUNCTION *object);

#endif
