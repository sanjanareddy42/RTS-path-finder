cmake_minimum_required(VERSION 3.16)
project(rts_pathfinder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()

add_library(rts_core
    src/grid_map.cpp
    src/json_tilemap_io.cpp
    src/multi_unit_planner.cpp
    src/pathfinder.cpp
)

target_include_directories(rts_core PUBLIC include)

add_executable(rts_pathfinder src/main.cpp)
target_link_libraries(rts_pathfinder PRIVATE rts_core)

add_executable(rts_tests tests/test_main.cpp)
target_link_libraries(rts_tests PRIVATE rts_core)

add_test(NAME rts_tests COMMAND rts_tests)
