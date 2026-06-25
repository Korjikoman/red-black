# Red-black Tree

Небольшой проект на C с реализацией красно-черного дерева и словаря поверх него.

## Что есть

- `red_black_tree.h`, `red_black_tree.c` - обобщенное красно-черное дерево.
- `rb_map.h`, `rb_map.c` - ассоциативный массив на базе дерева.
- `tests.c` - простые тесты дерева и словаря.
- `main.c` - запуск тестов и короткие примеры использования.

## Красно-черное дерево

Дерево хранит произвольные данные через `void *`.
Порядок элементов задается функцией сравнения:

```c
RBTree *tree = rb_tree_create(compare, destroy, print);
```

Основные операции:

- `rb_tree_insert`
- `rb_tree_find`
- `rb_tree_remove`
- `rb_tree_min`, `rb_tree_max`
- `rb_tree_foreach`
- `rb_tree_validate`

## Словарь

Словарь хранит пары `key -> value` и использует красно-черное дерево для поиска по ключу.

```c
RBMap *map = rb_map_create(compare_keys, destroy_key, destroy_value, print_pair);
```

Основные операции:

- `rb_map_put`
- `rb_map_get`
- `rb_map_remove`
- `rb_map_contains`
- `rb_map_foreach`
- `rb_map_validate`

Повторный `rb_map_put` с тем же ключом заменяет старое значение.

## Сборка

Через CMake:

```bash
cmake -S . -B build
cmake --build build
./build/red_black_trees
```

Или напрямую через компилятор:

```bash
cc -std=c11 -Wall -Wextra -Werror \
  -o red_black_trees \
  main.c rb_map.c red_black_tree.c tests.c

./red_black_trees
```
