cmake_minimum_required(VERSION 3.22.1)
project(mythic_unity LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

get_filename_component(SRC_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../../src" ABSOLUTE)

add_library(mythic_unity SHARED
    "${SRC_ROOT}/core/input.cpp"
    "${SRC_ROOT}/core/sim.cpp"
    "${SRC_ROOT}/game/roster.cpp"
    mythic_unity_api.cpp
)

target_include_directories(mythic_unity PRIVATE
    "${SRC_ROOT}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_compile_options(mythic_unity PRIVATE
    -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti
)
