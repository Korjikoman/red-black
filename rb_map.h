#ifndef RB_MAP_H
#define RB_MAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

typedef struct RBMap RBMap;

/*
 * compare(left_key, right_key) задает порядок ключей.
 * Правила те же, что у strcmp: меньше нуля, нуль или больше нуля.
 */
typedef int (*RBMapCompare)(const void *left_key, const void *right_key);

/* Используется для ключей и значений, которыми владеет словарь. */
typedef void (*RBMapDestroy)(void *data);

/* Печатает одну пару ключ-значение. */
typedef void (*RBMapPrint)(const void *key, const void *value, FILE *stream);

/*
 * Обход в порядке возрастания ключей.
 * false из visit останавливает обход.
 */
typedef bool (*RBMapVisit)(void *key, void *value, void *context);

/*
 * Создает словарь. compare обязателен.
 *
 * После успешного rb_map_put словарь отвечает и за key, и за value.
 * При обновлении существующего ключа старые key/value освобождаются через
 * destroy_key/destroy_value, если эти функции заданы.
 */
RBMap *rb_map_create(
    RBMapCompare compare,
    RBMapDestroy destroy_key,
    RBMapDestroy destroy_value,
    RBMapPrint print
);

void rb_map_destroy(RBMap *map);

bool rb_map_put(RBMap *map, void *key, void *value);
bool rb_map_get(const RBMap *map, const void *key, void **out_value);
bool rb_map_contains(const RBMap *map, const void *key);
bool rb_map_remove(RBMap *map, const void *key);

size_t rb_map_size(const RBMap *map);
bool rb_map_is_empty(const RBMap *map);

bool rb_map_foreach(const RBMap *map, RBMapVisit visit, void *context);
bool rb_map_validate(const RBMap *map);

void rb_map_print(const RBMap *map, FILE *stream);

#endif
