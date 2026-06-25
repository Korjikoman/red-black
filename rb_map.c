#include "rb_map.h"

#include "red_black_tree.h"

#include <stdlib.h>

typedef struct RBMapEntry {
    const RBMap *map;
    void *key;
    void *value;
} RBMapEntry;

struct RBMap {
    RBTree *tree;
    RBMapCompare compare;
    RBMapDestroy destroy_key;
    RBMapDestroy destroy_value;
    RBMapPrint print;
};

static int entry_compare(const void *left, const void *right)
{
    const RBMapEntry *left_entry = left;
    const RBMapEntry *right_entry = right;
    const RBMap *map = left_entry->map != NULL ? left_entry->map : right_entry->map;

    return map->compare(left_entry->key, right_entry->key);
}

static void destroy_entry(void *data)
{
    RBMapEntry *entry = data;
    const RBMap *map = entry->map;

    if (map->destroy_key != NULL) {
        map->destroy_key(entry->key);
    }
    if (map->destroy_value != NULL && entry->value != NULL) {
        map->destroy_value(entry->value);
    }

    free(entry);
}

static void print_entry(const void *data, FILE *stream)
{
    const RBMapEntry *entry = data;
    const RBMap *map = entry->map;

    if (map->print != NULL) {
        map->print(entry->key, entry->value, stream);
    } else {
        fprintf(stream, "%p => %p", entry->key, entry->value);
    }
}

RBMap *rb_map_create(
    RBMapCompare compare,
    RBMapDestroy destroy_key,
    RBMapDestroy destroy_value,
    RBMapPrint print
)
{
    RBMap *map;

    if (compare == NULL) {
        return NULL;
    }

    map = malloc(sizeof(*map));
    if (map == NULL) {
        return NULL;
    }

    map->compare = compare;
    map->destroy_key = destroy_key;
    map->destroy_value = destroy_value;
    map->print = print;
    map->tree = rb_tree_create(entry_compare, destroy_entry, print_entry);
    if (map->tree == NULL) {
        free(map);
        return NULL;
    }

    return map;
}

void rb_map_destroy(RBMap *map)
{
    if (map == NULL) {
        return;
    }

    /*
     * Сначала уничтожается дерево: destroy_entry еще использует функции
     * из map. Сам RBMap освобождается последним.
     */
    rb_tree_destroy(map->tree);
    free(map);
}

static RBMapEntry *entry_create(const RBMap *map, void *key, void *value)
{
    RBMapEntry *entry = malloc(sizeof(*entry));

    if (entry == NULL) {
        return NULL;
    }

    entry->map = map;
    entry->key = key;
    entry->value = value;

    return entry;
}

static RBMapEntry *find_entry(const RBMap *map, const void *key)
{
    RBMapEntry query = {map, (void *)key, NULL};

    return rb_tree_find(map->tree, &query);
}

bool rb_map_put(RBMap *map, void *key, void *value)
{
    RBMapEntry *entry;
    RBMapEntry *existing;

    if (map == NULL || key == NULL) {
        return false;
    }

    existing = find_entry(map, key);
    if (existing != NULL) {
        /*
         * Повторный put работает как присваивание: ключ остается на том же
         * месте в дереве, а содержимое пары заменяется.
         */
        if (map->destroy_key != NULL && existing->key != key) {
            map->destroy_key(existing->key);
        }
        if (
            map->destroy_value != NULL
            && existing->value != NULL
            && existing->value != value
        ) {
            map->destroy_value(existing->value);
        }

        existing->key = key;
        existing->value = value;
        return true;
    }

    entry = entry_create(map, key, value);
    if (entry == NULL) {
        return false;
    }

    if (!rb_tree_insert(map->tree, entry)) {
        /*
         * При ошибке вставки дерево не забирает entry. Ключ и значение тоже
         * остаются у вызывающего кода, поэтому освобождаем только оболочку.
         */
        free(entry);
        return false;
    }

    return true;
}

bool rb_map_get(const RBMap *map, const void *key, void **out_value)
{
    RBMapEntry *entry;

    if (map == NULL || key == NULL || out_value == NULL) {
        return false;
    }

    entry = find_entry(map, key);
    if (entry == NULL) {
        return false;
    }

    *out_value = entry->value;
    return true;
}

bool rb_map_contains(const RBMap *map, const void *key)
{
    if (map == NULL || key == NULL) {
        return false;
    }

    return find_entry(map, key) != NULL;
}

bool rb_map_remove(RBMap *map, const void *key)
{
    RBMapEntry query;

    if (map == NULL || key == NULL) {
        return false;
    }

    query.map = map;
    query.key = (void *)key;
    query.value = NULL;

    return rb_tree_remove(map->tree, &query);
}

size_t rb_map_size(const RBMap *map)
{
    return map == NULL ? 0 : rb_tree_size(map->tree);
}

bool rb_map_is_empty(const RBMap *map)
{
    return map == NULL || rb_tree_is_empty(map->tree);
}

typedef struct {
    RBMapVisit visit;
    void *context;
} ForeachContext;

static bool visit_entry(void *data, void *context)
{
    RBMapEntry *entry = data;
    ForeachContext *foreach = context;

    return foreach->visit(entry->key, entry->value, foreach->context);
}

bool rb_map_foreach(const RBMap *map, RBMapVisit visit, void *context)
{
    ForeachContext foreach;

    if (map == NULL || visit == NULL) {
        return false;
    }

    foreach.visit = visit;
    foreach.context = context;

    return rb_tree_foreach(map->tree, visit_entry, &foreach);
}

bool rb_map_validate(const RBMap *map)
{
    return map != NULL && rb_tree_validate(map->tree);
}

typedef struct {
    const RBMap *map;
    FILE *stream;
    bool first;
} PrintContext;

static bool print_pair(void *key, void *value, void *context)
{
    PrintContext *print = context;

    if (!print->first) {
        fprintf(print->stream, ", ");
    }

    if (print->map->print != NULL) {
        print->map->print(key, value, print->stream);
    } else {
        fprintf(print->stream, "%p => %p", key, value);
    }

    print->first = false;
    return true;
}

void rb_map_print(const RBMap *map, FILE *stream)
{
    PrintContext print;

    if (stream == NULL) {
        stream = stdout;
    }

    if (map == NULL) {
        fprintf(stream, "{}\n");
        return;
    }

    print.map = map;
    print.stream = stream;
    print.first = true;

    fprintf(stream, "{");
    rb_map_foreach(map, print_pair, &print);
    fprintf(stream, "}\n");
}
