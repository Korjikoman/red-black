#include "red_black_tree.h"

#include <stdlib.h>

/*
 * Все отсутствующие дети указывают на один общий NIL-узел.
 * NIL всегда черный и живет столько же, сколько само дерево.
 * Благодаря этому балансировка работает с обычными узлами и с "пустыми"
 * листьями одинаково.
 */
typedef enum {
    RB_RED,
    RB_BLACK
} RBColor;

typedef struct RBNode {
    void *data;
    RBColor color;
    struct RBNode *left;
    struct RBNode *right;
    struct RBNode *parent;
} RBNode;

struct RBTree {
    RBNode *root;
    RBNode *nil;
    size_t size;
    RBTreeCompare compare;
    RBTreeDestroy destroy;
    RBTreePrint print;
};

static void destroy_data(const RBTree *tree, void *data)
{
    /*
     * Единая точка освобождения элемента. Если destroy не задан, дерево
     * освобождает только свои служебные узлы.
     */
    if (tree->destroy != NULL) {
        tree->destroy(data);
    }
}

static RBNode *node_create(RBTree *tree, void *data)
{
    RBNode *node = malloc(sizeof(*node));
    if (node == NULL) {
        return NULL;
    }

    /*
     * Новый узел вставляется красным: черная высота путей не меняется,
     * а возможный конфликт с красным родителем исправляется отдельно.
     */
    node->data = data;
    node->color = RB_RED;
    node->left = tree->nil;
    node->right = tree->nil;
    node->parent = tree->nil;

    return node;
}

RBTree *rb_tree_create(
    RBTreeCompare compare,
    RBTreeDestroy destroy,
    RBTreePrint print
)
{
    RBTree *tree;

    /*
     * Без compare нельзя поддерживать порядок элементов, поэтому дерево
     * не создается.
     */
    if (compare == NULL) {
        return NULL;
    }

    tree = malloc(sizeof(*tree));
    if (tree == NULL) {
        return NULL;
    }

    tree->nil = malloc(sizeof(*tree->nil));
    if (tree->nil == NULL) {
        free(tree);
        return NULL;
    }

    /* Ссылки NIL на самого себя убирают лишние проверки в балансировке. */
    tree->nil->data = NULL;
    tree->nil->color = RB_BLACK;
    tree->nil->left = tree->nil;
    tree->nil->right = tree->nil;
    tree->nil->parent = tree->nil;

    tree->root = tree->nil;
    tree->size = 0;
    tree->compare = compare;
    tree->destroy = destroy;
    tree->print = print;

    return tree;
}

static void destroy_nodes(const RBTree *tree, RBNode *node)
{
    if (node == tree->nil) {
        return;
    }

    /*
     * Post-order --> сначала дети, потом текущий узел. Иначе после free(node)
     * уже нельзя безопасно дойти до его поддеревьев.
     */
    destroy_nodes(tree, node->left);
    destroy_nodes(tree, node->right);
    destroy_data(tree, node->data);
    free(node);
}

void rb_tree_destroy(RBTree *tree)
{
    if (tree == NULL) {
        return;
    }

    destroy_nodes(tree, tree->root);
    free(tree->nil);
    free(tree);
}

static void left_rotate(RBTree *tree, RBNode *node)
{
    RBNode *pivot = node->right;

    /*
     * Левый поворот вокруг node.
     *
     *        node                 pivot
     *          \                  /
     *         pivot     ->      node
     *         /                    \
     *    pivot->left            pivot->left
     *
     * Промежуточное поддерево pivot->left переезжает вправо от node:
     * по порядку оно находится между node и pivot.
     */
    node->right = pivot->left;
    if (pivot->left != tree->nil) {
        pivot->left->parent = node;
    }

    pivot->parent = node->parent;
    if (node->parent == tree->nil) {
        tree->root = pivot;
    } else if (node == node->parent->left) {
        node->parent->left = pivot;
    } else {
        node->parent->right = pivot;
    }

    pivot->left = node;
    node->parent = pivot;
}

static void right_rotate(RBTree *tree, RBNode *node)
{
    RBNode *pivot = node->left;

    /*
     * Правый поворот - зеркальный вариант left_rotate. Поддерево pivot->right
     * остается между pivot и node, поэтому порядок поиска не нарушается.
     */
    node->left = pivot->right;
    if (pivot->right != tree->nil) {
        pivot->right->parent = node;
    }

    pivot->parent = node->parent;
    if (node->parent == tree->nil) {
        tree->root = pivot;
    } else if (node == node->parent->right) {
        node->parent->right = pivot;
    } else {
        node->parent->left = pivot;
    }

    pivot->right = node;
    node->parent = pivot;
}

static void insert_fixup(RBTree *tree, RBNode *node)
{
    /*
     * После обычной вставки в бинарное дерево поиска возможна одна проблема:
     * у красного узла появился красный родитель. Цикл либо поднимает
     * этот конфликт выше, либо закрывает его поворотом.
     */
    while (node->parent->color == RB_RED) {
        RBNode *grandparent = node->parent->parent;

        if (node->parent == grandparent->left) {
            RBNode *uncle = grandparent->right;

            if (uncle->color == RB_RED) {
                /*
                 * Родитель и дядя красные. Красим их в черный, дедушку -
                 * в красный, и проверяем дерево выше.
                 */
                node->parent->color = RB_BLACK;
                uncle->color = RB_BLACK;
                grandparent->color = RB_RED;
                node = grandparent;
            } else {
                /*
                 * Дядя черный. Для "ломаной" формы сначала делаем малый
                 * поворот у родителя, затем поворачиваем дедушку.
                 */
                if (node == node->parent->right) {
                    node = node->parent;
                    left_rotate(tree, node);
                }

                node->parent->color = RB_BLACK;
                grandparent->color = RB_RED;
                right_rotate(tree, grandparent);
            }
        } else {
            RBNode *uncle = grandparent->left;

            if (uncle->color == RB_RED) {
                node->parent->color = RB_BLACK;
                uncle->color = RB_BLACK;
                grandparent->color = RB_RED;
                node = grandparent;
            } else {
                if (node == node->parent->left) {
                    node = node->parent;
                    right_rotate(tree, node);
                }

                node->parent->color = RB_BLACK;
                grandparent->color = RB_RED;
                left_rotate(tree, grandparent);
            }
        }
    }

    /* Корень по определению всегда черный. */
    tree->root->color = RB_BLACK;
    tree->root->parent = tree->nil;
}

bool rb_tree_insert(RBTree *tree, void *data)
{
    RBNode *parent;
    RBNode *current;
    RBNode *node;

    if (tree == NULL || data == NULL) {
        return false;
    }

    /* Обычный поиск места вставки в бинарном дереве. */
    parent = tree->nil;
    current = tree->root;

    while (current != tree->nil) {
        int cmp = tree->compare(data, current->data);

        if (cmp == 0) {
            return false; /* Равный ключ уже есть в дереве. */
        }

        parent = current;
        current = cmp < 0 ? current->left : current->right;
    }

    node = node_create(tree, data);
    if (node == NULL) {
        return false;
    }

    node->parent = parent;
    if (parent == tree->nil) {
        tree->root = node;
    } else if (tree->compare(data, parent->data) < 0) {
        parent->left = node;
    } else {
        parent->right = node;
    }

    tree->size++;
    insert_fixup(tree, node);

    return true;
}

static RBNode *find_node(const RBTree *tree, const void *key)
{
    RBNode *current = tree->root;

    /*
     * Ключом может быть временный объект. Главное, чтобы compare умел
     * сравнить его с элементами дерева.
     */
    while (current != tree->nil) {
        int cmp = tree->compare(key, current->data);

        if (cmp == 0) {
            return current;
        }

        current = cmp < 0 ? current->left : current->right;
    }

    return tree->nil;
}

void *rb_tree_find(const RBTree *tree, const void *key)
{
    RBNode *node;

    if (tree == NULL || key == NULL) {
        return NULL;
    }

    node = find_node(tree, key);
    return node == tree->nil ? NULL : node->data;
}

bool rb_tree_contains(const RBTree *tree, const void *key)
{
    return rb_tree_find(tree, key) != NULL;
}

static RBNode *subtree_minimum(const RBTree *tree, RBNode *node)
{
    while (node->left != tree->nil) {
        node = node->left;
    }

    return node;
}

bool rb_tree_min(const RBTree *tree, void **out_data)
{
    RBNode *current;

    if (tree == NULL || out_data == NULL || tree->root == tree->nil) {
        return false;
    }

    current = tree->root;
    while (current->left != tree->nil) {
        current = current->left;
    }

    *out_data = current->data;
    return true;
}

bool rb_tree_max(const RBTree *tree, void **out_data)
{
    RBNode *current;

    if (tree == NULL || out_data == NULL || tree->root == tree->nil) {
        return false;
    }

    current = tree->root;
    while (current->right != tree->nil) {
        current = current->right;
    }

    *out_data = current->data;
    return true;
}

static void transplant(RBTree *tree, RBNode *old_node, RBNode *new_node)
{
    /*
     * Переподключает родителя old_node на new_node. Дети new_node здесь
     * не меняются: функция только ставит поддерево на новое место.
     */
    if (old_node->parent == tree->nil) {
        tree->root = new_node;
    } else if (old_node == old_node->parent->left) {
        old_node->parent->left = new_node;
    } else {
        old_node->parent->right = new_node;
    }

    /*
     * parent нужен даже для NIL: delete_fixup поднимается от этой точки
     * к родителю после удаления черного узла.
     */
    new_node->parent = old_node->parent;
}

static void delete_fixup(RBTree *tree, RBNode *node)
{
    /*
     * После удаления черного узла один путь может стать на один черный узел
     * короче. Цикл восстанавливает одинаковую черную высоту у всех путей.
     */
    while (node != tree->root && node->color == RB_BLACK) {
        if (node == node->parent->left) {
            RBNode *sibling = node->parent->right;

            if (sibling->color == RB_RED) {
                /*
                 * Красный брат сначала переводится в черную конфигурацию.
                 * После поворота остальные случаи обрабатываются одинаково.
                 */
                sibling->color = RB_BLACK;
                node->parent->color = RB_RED;
                left_rotate(tree, node->parent);
                sibling = node->parent->right;
            }

            if (sibling->left->color == RB_BLACK && sibling->right->color == RB_BLACK) {
                /*
                 * У брата оба ребенка черные. Перекраска переносит недостающий
                 * черный уровень к родителю.
                 */
                sibling->color = RB_RED;
                node = node->parent;
            } else {
                if (sibling->right->color == RB_BLACK) {
                    /*
                     * Для финального поворота нужен красный дальний ребенок.
                     * Если красный только ближний, сначала разворачиваем брата.
                     */
                    sibling->left->color = RB_BLACK;
                    sibling->color = RB_RED;
                    right_rotate(tree, sibling);
                    sibling = node->parent->right;
                }

                sibling->color = node->parent->color;
                node->parent->color = RB_BLACK;
                sibling->right->color = RB_BLACK;
                left_rotate(tree, node->parent);
                node = tree->root;
            }
        } else {
            RBNode *sibling = node->parent->left;

            if (sibling->color == RB_RED) {
                sibling->color = RB_BLACK;
                node->parent->color = RB_RED;
                right_rotate(tree, node->parent);
                sibling = node->parent->left;
            }

            if (sibling->right->color == RB_BLACK && sibling->left->color == RB_BLACK) {
                sibling->color = RB_RED;
                node = node->parent;
            } else {
                if (sibling->left->color == RB_BLACK) {
                    sibling->right->color = RB_BLACK;
                    sibling->color = RB_RED;
                    left_rotate(tree, sibling);
                    sibling = node->parent->left;
                }

                sibling->color = node->parent->color;
                node->parent->color = RB_BLACK;
                sibling->left->color = RB_BLACK;
                right_rotate(tree, node->parent);
                node = tree->root;
            }
        }
    }

    node->color = RB_BLACK;
    tree->nil->color = RB_BLACK;
}

bool rb_tree_remove(RBTree *tree, const void *key)
{
    RBNode *node;
    RBNode *removed_or_moved;
    RBNode *fixup_start;
    RBColor original_color;
    void *removed_data;

    if (tree == NULL || key == NULL) {
        return false;
    }

    node = find_node(tree, key);
    if (node == tree->nil) {
        return false;
    }

    /*
     * Запоминаем элемент исходного узла. При удалении узла с двумя детьми
     * физически вынимается successor, но освобождать нужно именно то, что
     * запросили удалить.
     */
    removed_data = node->data;
    removed_or_moved = node;
    original_color = removed_or_moved->color;
    fixup_start = tree->nil;

    if (node->left == tree->nil) {
        fixup_start = node->right;
        transplant(tree, node, node->right);
    } else if (node->right == tree->nil) {
        fixup_start = node->left;
        transplant(tree, node, node->left);
    } else {
        /*
         * Два ребенка: берем следующий элемент по порядку. У successor нет
         * левого ребенка, поэтому его можно вынуть без сложной перестройки.
         */
        removed_or_moved = subtree_minimum(tree, node->right);
        original_color = removed_or_moved->color;
        fixup_start = removed_or_moved->right;

        if (removed_or_moved->parent == node) {
            fixup_start->parent = removed_or_moved;
        } else {
            transplant(tree, removed_or_moved, removed_or_moved->right);
            removed_or_moved->right = node->right;
            removed_or_moved->right->parent = removed_or_moved;
        }

        transplant(tree, node, removed_or_moved);
        removed_or_moved->left = node->left;
        removed_or_moved->left->parent = removed_or_moved;
        removed_or_moved->color = node->color;
    }

    free(node);
    tree->size--;
    destroy_data(tree, removed_data);

    if (original_color == RB_BLACK) {
        delete_fixup(tree, fixup_start);
    }

    if (tree->root != tree->nil) {
        tree->root->parent = tree->nil;
    }

    return true;
}

size_t rb_tree_size(const RBTree *tree)
{
    return tree == NULL ? 0 : tree->size;
}

bool rb_tree_is_empty(const RBTree *tree)
{
    return tree == NULL || tree->size == 0;
}

static void to_array_recursive(
    const RBTree *tree,
    const RBNode *node,
    void **buffer,
    size_t capacity,
    size_t *written
)
{
    if (node == tree->nil || *written >= capacity) {
        return;
    }

    /*
     * In-order обход для дерева поиска дает элементы по возрастанию.
     * Если буфер заполнен, рекурсия дальше не идет.
     */
    to_array_recursive(tree, node->left, buffer, capacity, written);
    if (*written < capacity) {
        buffer[*written] = node->data;
        (*written)++;
    }
    to_array_recursive(tree, node->right, buffer, capacity, written);
}

size_t rb_tree_to_array(const RBTree *tree, void **buffer, size_t capacity)
{
    size_t written = 0;

    if (tree == NULL || buffer == NULL || capacity == 0) {
        return 0;
    }

    to_array_recursive(tree, tree->root, buffer, capacity, &written);
    return written;
}

static bool foreach_recursive(
    const RBTree *tree,
    const RBNode *node,
    RBTreeVisit visit,
    void *context
)
{
    if (node == tree->nil) {
        return true;
    }

    if (!foreach_recursive(tree, node->left, visit, context)) {
        return false;
    }
    if (!visit(node->data, context)) {
        return false;
    }
    return foreach_recursive(tree, node->right, visit, context);
}

bool rb_tree_foreach(const RBTree *tree, RBTreeVisit visit, void *context)
{
    if (tree == NULL || visit == NULL) {
        return false;
    }

    return foreach_recursive(tree, tree->root, visit, context);
}

static bool validate_node(
    const RBTree *tree,
    const RBNode *node,
    const RBNode *expected_parent,
    const void *min_data,
    const void *max_data,
    int black_count,
    int *expected_black_count,
    size_t *count
)
{
    if (node == tree->nil) {
        /*
         * NIL-лист тоже считается черным. На всех путях до NIL должно быть
         * одно и то же количество черных узлов.
         */
        black_count++;
        if (*expected_black_count == -1) {
            *expected_black_count = black_count;
            return true;
        }
        return black_count == *expected_black_count;
    }

    if (node->parent != expected_parent) {
        return false;
    }
    if (node->data == NULL) {
        return false;
    }
    if (min_data != NULL && tree->compare(node->data, min_data) <= 0) {
        return false;
    }
    if (max_data != NULL && tree->compare(node->data, max_data) >= 0) {
        return false;
    }
    if (node->color != RB_RED && node->color != RB_BLACK) {
        return false;
    }

    if (node->color == RB_RED) {
        /*
         * У красного узла оба ребенка должны быть черными.
         * Родитель проверяется при спуске в текущий узел.
         */
        if (node->left->color != RB_BLACK || node->right->color != RB_BLACK) {
            return false;
        }
    } else {
        black_count++;
    }

    (*count)++;

    return validate_node(
               tree,
               node->left,
               node,
               min_data,
               node->data,
               black_count,
               expected_black_count,
               count
           )
           && validate_node(
               tree,
               node->right,
               node,
               node->data,
               max_data,
               black_count,
               expected_black_count,
               count
           );
}

bool rb_tree_validate(const RBTree *tree)
{
    int expected_black_count = -1;
    size_t actual_count = 0;

    if (tree == NULL || tree->nil == NULL || tree->compare == NULL) {
        return false;
    }
    if (tree->nil->color != RB_BLACK) {
        return false;
    }
    if (tree->nil->left != tree->nil || tree->nil->right != tree->nil) {
        return false;
    }
    if (tree->root == tree->nil) {
        return tree->size == 0;
    }
    if (tree->root->parent != tree->nil || tree->root->color != RB_BLACK) {
        return false;
    }

    if (!validate_node(
            tree,
            tree->root,
            tree->nil,
            NULL,
            NULL,
            0,
            &expected_black_count,
            &actual_count
        )) {
        return false;
    }

    return actual_count == tree->size;
}

static void print_one_data(const RBTree *tree, const RBNode *node, FILE *stream)
{
    if (tree->print != NULL) {
        tree->print(node->data, stream);
    } else {
        /*
         * Без пользовательской печати выводим адрес элемента: этого достаточно,
         * чтобы увидеть форму дерева при отладке.
         */
        fprintf(stream, "%p", node->data);
    }
}

static void print_node(const RBTree *tree, const RBNode *node, FILE *stream, bool *first)
{
    if (node == tree->nil) {
        return;
    }

    print_node(tree, node->left, stream, first);

    if (!*first) {
        fprintf(stream, ", ");
    }
    print_one_data(tree, node, stream);
    fprintf(stream, ":%c", node->color == RB_RED ? 'R' : 'B');
    *first = false;

    print_node(tree, node->right, stream, first);
}

void rb_tree_print(const RBTree *tree, FILE *stream)
{
    bool first = true;

    if (stream == NULL) {
        stream = stdout;
    }

    if (tree == NULL) {
        fprintf(stream, "[]\n");
        return;
    }

    fprintf(stream, "[");
    print_node(tree, tree->root, stream, &first);
    fprintf(stream, "]\n");
}
