#ifndef OBJECT_CLASSES_H
#define OBJECT_CLASSES_H

#include "object.h"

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

#endif
