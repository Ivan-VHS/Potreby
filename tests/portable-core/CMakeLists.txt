cmake_minimum_required(VERSION 3.20)
project(PotrebyPortableCoreTests LANGUAGES CXX)

include(CTest)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

get_filename_component(POTREBY_V040_ROOT
    "${CMAKE_CURRENT_LIST_DIR}/../../02-Current-Source/v0.4.0"
    ABSOLUTE
)
set(POTREBY_SOURCE_DIR "${POTREBY_V040_ROOT}/source")
set(POTREBY_TEST_DIR "${POTREBY_V040_ROOT}/tests")

function(add_portable_core_test target test_source)
    add_executable(${target} "${POTREBY_TEST_DIR}/${test_source}" ${ARGN})
    target_include_directories(${target} PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(${target} PRIVATE cxx_std_20)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion
        )
    endif()
    add_test(NAME ${target} COMMAND ${target})
endfunction()

# Keep the simulation and game-state contract independent from Win32/X11 hosts.
add_portable_core_test(
    potreby-procedural-combat
    procedural_combat_tests.cpp
    "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
)
add_portable_core_test(
    potreby-fighter-motion
    fighter_motion_tests.cpp
    "${POTREBY_SOURCE_DIR}/fighter_motion.cpp"
)
add_portable_core_test(
    potreby-fighter-animation
    fighter_animation_tests.cpp
    "${POTREBY_SOURCE_DIR}/fighter_animation.cpp"
)
add_portable_core_test(
    potreby-match-series
    match_series_tests.cpp
    "${POTREBY_SOURCE_DIR}/match_series.cpp"
    "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
)
