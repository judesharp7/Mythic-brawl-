cmake_minimum_required(VERSION 3.16)
project(MythicBrawlHost LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(mythic_core STATIC
    src/core/input.cpp
    src/core/sim.cpp
    src/game/roster.cpp
    src/net/net_packet.cpp
    src/render/render_types.cpp
    src/platform_android/touch_controls.cpp
)

target_include_directories(mythic_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(mythic_core PRIVATE
    -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti
)

enable_testing()

add_executable(mythic_tests
    tests/test_main.cpp
    tests/test_input_parser.cpp
    tests/test_combat_fsm.cpp
    tests/test_sim_determinism.cpp
    tests/test_rollback_net.cpp
)

target_link_libraries(mythic_tests PRIVATE mythic_core)
target_compile_options(mythic_tests PRIVATE
    -Wall -Wextra -Wpedantic -fno-exceptions -fno-rtti
)

add_test(NAME MythicBrawlUnitAndDeterminismTests COMMAND mythic_tests)
