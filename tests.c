#include "rb_map.h"
#include "red_black_tree.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXPECT(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                     \
            fprintf(                                                           \
                stderr,                                                         \
                "Test failed: %s:%d: %s\n",                                    \
                __FILE__,                                                       \
                __LINE__,                                                       \
                #condition                                                      \
            );                                                                  \
            exit(EXIT_FAILURE);                                                 \
        }                                                                       \
    } while (0)

/* Тестовый элемент: сравниваем по key, но в дереве лежит вся структура. */
typedef struct {
    int key;
    char name[32];
} TestItem;

typedef struct {
    int values[128];
    size_t size;
} CollectContext;

typedef struct {
    char keys[16][32];
    char values[16][32];
    size_t size;
} MapCollectContext;

static TestItem *make_item(int key)
{
    TestItem *item = malloc(sizeof(*item));

    if (item == NULL) {
        return NULL;
    }

    item->key = key;
    snprintf(item->name, sizeof(item->name), "item-%d", key);

    return item;
}

static char *copy_string(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = malloc(length);

    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, text, length);
    return copy;
}

static int compare_strings(const void *left, const void *right)
{
    return strcmp(left, right);
}

static void destroy_string(void *data)
{
    free(data);
}

static void print_string_pair(const void *key, const void *value, FILE *stream)
{
    fprintf(
        stream,
        "%s=%s",
        (const char *)key,
        value == NULL ? "(null)" : (const char *)value
    );
}

static RBMap *create_test_map(void)
{
    return rb_map_create(
        compare_strings,
        destroy_string,
        destroy_string,
        print_string_pair
    );
}

static bool put_string(RBMap *map, const char *key, const char *value)
{
    char *key_copy = copy_string(key);
    char *value_copy = value == NULL ? NULL : copy_string(value);

    if (key_copy == NULL || (value != NULL && value_copy == NULL)) {
        destroy_string(key_copy);
        destroy_string(value_copy);
        return false;
    }

    if (!rb_map_put(map, key_copy, value_copy)) {
        /*
         * При неудачном put словарь не владеет переданными указателями.
         * Освобождаем их здесь, как обычные временные объекты теста.
         */
        destroy_string(key_copy);
        destroy_string(value_copy);
        return false;
    }

    return true;
}

static TestItem make_query(int key)
{
    /*
     * Для поиска достаточно временного объекта с нужным ключом.
     * Память под него отдельно выделять не нужно.
     */
    TestItem item = {key, ""};
    return item;
}

static int compare_items(const void *left, const void *right)
{
    const TestItem *left_item = left;
    const TestItem *right_item = right;

    if (left_item->key < right_item->key) {
        return -1;
    }
    if (left_item->key > right_item->key) {
        return 1;
    }
    return 0;
}

static void destroy_item(void *data)
{
    free(data);
}

static void print_item(const void *data, FILE *stream)
{
    const TestItem *item = data;
    fprintf(stream, "%d/%s", item->key, item->name);
}

static RBTree *create_test_tree(void)
{
    return rb_tree_create(compare_items, destroy_item, print_item);
}

static bool insert_key(RBTree *tree, int key)
{
    TestItem *item = make_item(key);

    if (item == NULL) {
        return false;
    }

    if (!rb_tree_insert(tree, item)) {
        /*
         * При ошибке вставки item все еще принадлежит тесту.
         * Освобождаем его сразу, чтобы не скрывать утечки.
         */
        destroy_item(item);
        return false;
    }

    return true;
}

static bool remove_key(RBTree *tree, int key)
{
    TestItem query = make_query(key);
    return rb_tree_remove(tree, &query);
}

static bool contains_key(const RBTree *tree, int key)
{
    TestItem query = make_query(key);
    return rb_tree_contains(tree, &query);
}

static TestItem *find_key(const RBTree *tree, int key)
{
    TestItem query = make_query(key);
    return rb_tree_find(tree, &query);
}

static void expect_valid(const RBTree *tree)
{
    EXPECT(rb_tree_validate(tree));
}

static void expect_array(const RBTree *tree, const int *expected, size_t expected_size)
{
    void *actual[128];
    size_t actual_size = rb_tree_to_array(tree, actual, 128);

    EXPECT(actual_size == expected_size);
    for (size_t i = 0; i < expected_size; i++) {
        const TestItem *item = actual[i];
        EXPECT(item->key == expected[i]);
    }
}

static void expect_present_contents(const RBTree *tree, const bool *present, int min, int max)
{
    void *actual[128];
    size_t actual_size = rb_tree_to_array(tree, actual, 128);
    size_t index = 0;

    for (int value = min; value <= max; value++) {
        const TestItem *item;

        if (!present[value]) {
            continue;
        }

        EXPECT(index < actual_size);
        item = actual[index];
        EXPECT(item->key == value);
        index++;
    }

    EXPECT(index == actual_size);
    EXPECT(actual_size == rb_tree_size(tree));
}

static bool collect_key(void *data, void *context)
{
    TestItem *item = data;
    CollectContext *collect = context;

    collect->values[collect->size] = item->key;
    collect->size++;

    return true;
}

static bool collect_map_pair(void *key, void *value, void *context)
{
    MapCollectContext *collect = context;

    if (collect->size >= sizeof(collect->keys) / sizeof(collect->keys[0])) {
        return false;
    }

    snprintf(collect->keys[collect->size], sizeof(collect->keys[0]), "%s", (char *)key);
    snprintf(
        collect->values[collect->size],
        sizeof(collect->values[0]),
        "%s",
        value == NULL ? "(null)" : (char *)value
    );
    collect->size++;

    return true;
}

static void test_empty_tree(void)
{
    RBTree *tree = create_test_tree();
    void *value = NULL;

    EXPECT(rb_tree_create(NULL, destroy_item, print_item) == NULL);
    EXPECT(tree != NULL);
    EXPECT(rb_tree_size(tree) == 0);
    EXPECT(rb_tree_is_empty(tree));
    EXPECT(!contains_key(tree, 42));
    EXPECT(!rb_tree_min(tree, &value));
    EXPECT(!rb_tree_max(tree, &value));
    EXPECT(!rb_tree_foreach(tree, NULL, NULL));
    expect_valid(tree);

    rb_tree_destroy(tree);
}

static void test_insert_search_and_order(void)
{
    RBTree *tree = create_test_tree();
    const int values[] = {10, 5, 20, 1, 7, 15, 30};
    const int expected[] = {1, 5, 7, 10, 15, 20, 30};
    void *min_data = NULL;
    void *max_data = NULL;
    CollectContext collect = {{0}, 0};

    EXPECT(tree != NULL);
    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        EXPECT(insert_key(tree, values[i]));
        expect_valid(tree);
    }

    EXPECT(rb_tree_size(tree) == sizeof(values) / sizeof(values[0]));
    EXPECT(!rb_tree_is_empty(tree));
    EXPECT(!insert_key(tree, 10));
    EXPECT(rb_tree_size(tree) == sizeof(values) / sizeof(values[0]));

    for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
        EXPECT(contains_key(tree, values[i]));
        EXPECT(find_key(tree, values[i])->key == values[i]);
    }
    EXPECT(!contains_key(tree, 99));
    EXPECT(find_key(tree, 99) == NULL);

    EXPECT(rb_tree_min(tree, &min_data));
    EXPECT(rb_tree_max(tree, &max_data));
    EXPECT(((TestItem *)min_data)->key == 1);
    EXPECT(((TestItem *)max_data)->key == 30);

    expect_array(tree, expected, sizeof(expected) / sizeof(expected[0]));

    EXPECT(rb_tree_foreach(tree, collect_key, &collect));
    EXPECT(collect.size == sizeof(expected) / sizeof(expected[0]));
    for (size_t i = 0; i < collect.size; i++) {
        EXPECT(collect.values[i] == expected[i]);
    }

    expect_valid(tree);
    rb_tree_destroy(tree);
}

static void test_remove_cases(void)
{
    RBTree *tree = create_test_tree();
    bool present[21] = {false};
    const int removals[] = {1, 20, 10, 7, 14, 5, 3, 17, 11, 2, 4, 6, 8, 9, 12, 13, 15, 16, 18, 19};

    EXPECT(tree != NULL);

    for (int value = 1; value <= 20; value++) {
        EXPECT(insert_key(tree, value));
        present[value] = true;
        expect_valid(tree);
    }

    EXPECT(!remove_key(tree, 100));
    EXPECT(rb_tree_size(tree) == 20);
    expect_valid(tree);

    for (size_t i = 0; i < sizeof(removals) / sizeof(removals[0]); i++) {
        const int value = removals[i];

        EXPECT(remove_key(tree, value));
        present[value] = false;
        EXPECT(!contains_key(tree, value));
        expect_present_contents(tree, present, 1, 20);
        expect_valid(tree);
    }

    EXPECT(rb_tree_is_empty(tree));
    EXPECT(!remove_key(tree, 1));
    expect_valid(tree);

    rb_tree_destroy(tree);
}

static void test_mixed_operations(void)
{
    RBTree *tree = create_test_tree();
    bool present[101] = {false};

    EXPECT(tree != NULL);

    for (int i = 0; i < 100; i++) {
        int value = (i * 37) % 101;

        EXPECT(insert_key(tree, value));
        present[value] = true;
        expect_present_contents(tree, present, 0, 100);
        expect_valid(tree);
    }

    for (int value = 0; value <= 100; value += 2) {
        if (!present[value]) {
            continue;
        }
        EXPECT(remove_key(tree, value));
        present[value] = false;
        expect_present_contents(tree, present, 0, 100);
        expect_valid(tree);
    }

    for (int value = 1; value <= 100; value += 2) {
        if (!present[value]) {
            continue;
        }
        EXPECT(remove_key(tree, value));
        present[value] = false;
        expect_present_contents(tree, present, 0, 100);
        expect_valid(tree);
    }

    EXPECT(rb_tree_is_empty(tree));
    expect_valid(tree);

    rb_tree_destroy(tree);
}

static void test_map_empty(void)
{
    RBMap *map = create_test_map();
    void *value = NULL;

    EXPECT(rb_map_create(NULL, destroy_string, destroy_string, print_string_pair) == NULL);
    EXPECT(map != NULL);
    EXPECT(rb_map_size(map) == 0);
    EXPECT(rb_map_is_empty(map));
    EXPECT(!rb_map_contains(map, "missing"));
    EXPECT(!rb_map_get(map, "missing", &value));
    EXPECT(!rb_map_remove(map, "missing"));
    EXPECT(!rb_map_foreach(map, NULL, NULL));
    EXPECT(rb_map_validate(map));

    rb_map_destroy(map);
}

static void test_map_put_get_and_replace(void)
{
    RBMap *map = create_test_map();
    void *value = NULL;

    EXPECT(map != NULL);
    EXPECT(put_string(map, "red", "#ff0000"));
    EXPECT(put_string(map, "green", "#00ff00"));
    EXPECT(put_string(map, "blue", "#0000ff"));
    EXPECT(rb_map_size(map) == 3);
    EXPECT(!rb_map_is_empty(map));
    EXPECT(rb_map_validate(map));

    EXPECT(rb_map_get(map, "green", &value));
    EXPECT(strcmp(value, "#00ff00") == 0);
    EXPECT(rb_map_contains(map, "blue"));
    EXPECT(!rb_map_contains(map, "yellow"));

    EXPECT(put_string(map, "green", "rgb(0, 255, 0)"));
    EXPECT(rb_map_size(map) == 3);
    EXPECT(rb_map_get(map, "green", &value));
    EXPECT(strcmp(value, "rgb(0, 255, 0)") == 0);
    EXPECT(rb_map_validate(map));

    EXPECT(put_string(map, "empty", NULL));
    EXPECT(rb_map_get(map, "empty", &value));
    EXPECT(value == NULL);
    EXPECT(rb_map_size(map) == 4);
    EXPECT(rb_map_validate(map));

    rb_map_destroy(map);
}

static void test_map_remove_and_order(void)
{
    RBMap *map = create_test_map();
    MapCollectContext collect = {{{0}}, {{0}}, 0};
    const char *expected_keys[] = {"alpha", "bravo", "charlie", "delta"};
    const char *expected_values[] = {"1", "2", "3", "4"};

    EXPECT(map != NULL);
    EXPECT(put_string(map, "delta", "4"));
    EXPECT(put_string(map, "alpha", "1"));
    EXPECT(put_string(map, "charlie", "3"));
    EXPECT(put_string(map, "bravo", "2"));
    EXPECT(rb_map_validate(map));

    EXPECT(rb_map_foreach(map, collect_map_pair, &collect));
    EXPECT(collect.size == sizeof(expected_keys) / sizeof(expected_keys[0]));
    for (size_t i = 0; i < collect.size; i++) {
        EXPECT(strcmp(collect.keys[i], expected_keys[i]) == 0);
        EXPECT(strcmp(collect.values[i], expected_values[i]) == 0);
    }

    EXPECT(rb_map_remove(map, "charlie"));
    EXPECT(!rb_map_contains(map, "charlie"));
    EXPECT(!rb_map_remove(map, "charlie"));
    EXPECT(rb_map_size(map) == 3);
    EXPECT(rb_map_validate(map));

    rb_map_destroy(map);
}

void run_red_black_tree_tests(void)
{
    test_empty_tree();
    test_insert_search_and_order();
    test_remove_cases();
    test_mixed_operations();

    test_map_empty();
    test_map_put_get_and_replace();
    test_map_remove_and_order();

    printf("All red-black tree and map tests passed.\n");
}
