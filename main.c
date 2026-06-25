#include "rb_map.h"
#include "red_black_tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void run_red_black_tree_tests(void);

/* Пример элемента: сортируем людей по id, имя хранится вместе с ним. */
typedef struct {
    int id;
    char name[32];
} Person;

static Person *person_create(int id, const char *name)
{
    Person *person = malloc(sizeof(*person));

    if (person == NULL) {
        return NULL;
    }

    person->id = id;
    snprintf(person->name, sizeof(person->name), "%s", name);

    return person;
}

static int person_compare(const void *left, const void *right)
{
    const Person *left_person = left;
    const Person *right_person = right;

    if (left_person->id < right_person->id) {
        return -1;
    }
    if (left_person->id > right_person->id) {
        return 1;
    }
    return 0;
}

static void person_destroy(void *data)
{
    free(data);
}

static void person_print(const void *data, FILE *stream)
{
    const Person *person = data;
    fprintf(stream, "%d:%s", person->id, person->name);
}

static bool insert_person(RBTree *tree, int id, const char *name)
{
    Person *person = person_create(id, name);

    if (person == NULL) {
        return false;
    }

    if (!rb_tree_insert(tree, person)) {
        /*
         * Неудачная вставка не передает владение дереву, поэтому освобождаем
         * объект здесь.
         */
        person_destroy(person);
        return false;
    }

    return true;
}

static char *copy_text(const char *text)
{
    size_t length = strlen(text) + 1;
    char *copy = malloc(length);

    if (copy == NULL) {
        return NULL;
    }

    memcpy(copy, text, length);
    return copy;
}

static int text_compare(const void *left, const void *right)
{
    return strcmp(left, right);
}

static void text_destroy(void *data)
{
    free(data);
}

static void config_print(const void *key, const void *value, FILE *stream)
{
    fprintf(stream, "%s=%s", (const char *)key, (const char *)value);
}

static bool put_config(RBMap *map, const char *key, const char *value)
{
    char *key_copy = copy_text(key);
    char *value_copy = copy_text(value);

    if (key_copy == NULL || value_copy == NULL) {
        text_destroy(key_copy);
        text_destroy(value_copy);
        return false;
    }

    if (!rb_map_put(map, key_copy, value_copy)) {
        text_destroy(key_copy);
        text_destroy(value_copy);
        return false;
    }

    return true;
}

static void demonstrate_red_black_tree(void)
{
    RBTree *tree = rb_tree_create(person_compare, person_destroy, person_print);
    const struct {
        int id;
        const char *name;
    } people[] = {
        {10, "Anna"},
        {5, "Boris"},
        {20, "Dina"},
        {3, "Egor"},
        {7, "Fedor"},
        {15, "Irina"},
        {30, "Nina"},
        {25, "Oleg"},
        {1, "Pavel"}
    };
    void *sorted[16];
    void *min_data = NULL;
    void *max_data = NULL;

    if (tree == NULL) {
        fprintf(stderr, "Failed to create red-black tree.\n");
        return;
    }

    printf("\nRed-black tree demo with custom data\n");
    printf("Insert ids:");
    for (size_t i = 0; i < sizeof(people) / sizeof(people[0]); i++) {
        if (insert_person(tree, people[i].id, people[i].name)) {
            printf(" %d", people[i].id);
        }
    }
    printf("\n");

    printf("Tree in sorted order as data:color: ");
    rb_tree_print(tree, stdout);

    {
        Person query = {15, ""};
        Person missing = {99, ""};

        printf("Contains id 15: %s\n", rb_tree_contains(tree, &query) ? "yes" : "no");
        printf("Contains id 99: %s\n", rb_tree_contains(tree, &missing) ? "yes" : "no");
    }

    if (rb_tree_min(tree, &min_data) && rb_tree_max(tree, &max_data)) {
        const Person *min_person = min_data;
        const Person *max_person = max_data;
        printf("Min id: %d, max id: %d\n", min_person->id, max_person->id);
    }

    printf("Remove ids 10 and 3\n");
    {
        Person first = {10, ""};
        Person second = {3, ""};
        rb_tree_remove(tree, &first);
        rb_tree_remove(tree, &second);
    }

    {
        size_t sorted_size = rb_tree_to_array(
            tree,
            sorted,
            sizeof(sorted) / sizeof(sorted[0])
        );

        printf("Sorted people:");
        for (size_t i = 0; i < sorted_size; i++) {
            const Person *person = sorted[i];
            printf(" %d:%s", person->id, person->name);
        }
        printf("\n");
    }

    printf("Tree is valid: %s\n", rb_tree_validate(tree) ? "yes" : "no");

    rb_tree_destroy(tree);
}

static void demonstrate_map(void)
{
    RBMap *map = rb_map_create(text_compare, text_destroy, text_destroy, config_print);
    void *value = NULL;

    if (map == NULL) {
        fprintf(stderr, "Failed to create dictionary.\n");
        return;
    }

    printf("\nDictionary demo\n");
    put_config(map, "host", "localhost");
    put_config(map, "port", "5432");
    put_config(map, "user", "postgres");
    put_config(map, "port", "5433");

    printf("Settings: ");
    rb_map_print(map, stdout);

    if (rb_map_get(map, "port", &value)) {
        printf("Port: %s\n", (char *)value);
    }

    rb_map_remove(map, "user");
    printf("After removing user: ");
    rb_map_print(map, stdout);
    printf("Dictionary is valid: %s\n", rb_map_validate(map) ? "yes" : "no");

    rb_map_destroy(map);
}

int main(void)
{
    run_red_black_tree_tests();
    demonstrate_red_black_tree();
    demonstrate_map();

    return 0;
}
