cmake_minimum_required(VERSION 3.16)
project(red_black_trees C)

set(CMAKE_C_STANDARD 11)

add_executable(red_black_trees
        main.c
        rb_map.c
        red_black_tree.c
        tests.c
)
