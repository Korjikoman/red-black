#ifndef RED_BLACK_TREE_H
#define RED_BLACK_TREE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/*
 * Обобщенное красно-черное дерево.
 *
 * Порядок элементов задает compare. Освобождение элементов можно поручить
 * destroy, а формат вывода - print.
 */
typedef struct RBTree RBTree;

/*
 * compare(left, right) должен работать так же, как strcmp:
 *   < 0, если left меньше right;
 *   = 0, если объекты считаются одинаковыми ключами;
 *   > 0, если left больше right.
 */
typedef int (*RBTreeCompare)(const void *left, const void *right);

/* Вызывается для элемента, который удаляется из дерева. */
typedef void (*RBTreeDestroy)(void *data);

/* Печатает один элемент в переданный поток. */
typedef void (*RBTreePrint)(const void *data, FILE *stream);

/*
 * Функция для обхода дерева. Если visit возвращает false, обход сразу
 * останавливается, а rb_tree_foreach тоже возвращает false.
 */
typedef bool (*RBTreeVisit)(void *data, void *context);

/*
 * Создает дерево. compare обязателен, destroy и print можно оставить NULL.
 *
 * После успешной вставки дерево отвечает за data и при удалении вызовет
 * destroy(data), если destroy задан. При ошибке вставки или дубликате data
 * остается на стороне вызывающего кода.
 */
RBTree *rb_tree_create(
    RBTreeCompare compare,
    RBTreeDestroy destroy,
    RBTreePrint print
);

void rb_tree_destroy(RBTree *tree);

bool rb_tree_insert(RBTree *tree, void *data);
bool rb_tree_remove(RBTree *tree, const void *key);

/* Возвращает найденный элемент или NULL. Владение не передается. */
void *rb_tree_find(const RBTree *tree, const void *key);
bool rb_tree_contains(const RBTree *tree, const void *key);

size_t rb_tree_size(const RBTree *tree);
bool rb_tree_is_empty(const RBTree *tree);

/*
 * Минимум и максимум возвращаются без передачи владения. Указатель остается
 * валидным, пока соответствующий узел находится в дереве.
 */
bool rb_tree_min(const RBTree *tree, void **out_data);
bool rb_tree_max(const RBTree *tree, void **out_data);

/* Записывает элементы в отсортированном порядке. Владение не передается. */
size_t rb_tree_to_array(const RBTree *tree, void **buffer, size_t capacity);

/* Обходит элементы в отсортированном порядке. */
bool rb_tree_foreach(const RBTree *tree, RBTreeVisit visit, void *context);

/* Проверяет свойства бинарного дерева поиска и красно-черные инварианты. */
bool rb_tree_validate(const RBTree *tree);

void rb_tree_print(const RBTree *tree, FILE *stream);

#endif
