cmake_minimum_required(VERSION 3.20)

project(Potreby
    VERSION 0.1.0
    DESCRIPTION "Fighting game prototype for DAK"
    LANGUAGES CXX
)

option(POTREBY_BUILD_TESTS "Build Potreby tests" ON)
option(POTREBY_BUILD_DEMO "Build the command-line combat demo" ON)

add_library(potreby_core
    src/combat_simulation.cpp
)

add_library(Potreby::Core ALIAS potreby_core)

target_include_directories(potreby_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_features(potreby_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(potreby_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(potreby_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(POTREBY_BUILD_DEMO)
    add_executable(potreby_demo src/main.cpp)
    target_link_libraries(potreby_demo PRIVATE Potreby::Core)
endif()

if(POTREBY_BUILD_TESTS)
    enable_testing()
    add_executable(potreby_tests tests/combat_tests.cpp)
    target_link_libraries(potreby_tests PRIVATE Potreby::Core)
    add_test(NAME potreby_combat_tests COMMAND potreby_tests)
endif()

# Optional Zig saturating arithmetic in the native combat damage path.
option(POTREBY_ENABLE_ZIG_NATIVE_ABI "Use the Zig saturating integer adapter in the combat simulation core" OFF)
set(POTREBY_ZIG_TARGET "" CACHE STRING "Zig target triple matching the active CMake toolchain (optional)")
if(POTREBY_ENABLE_ZIG_NATIVE_ABI)
    find_program(POTREBY_ZIG_EXECUTABLE NAMES zig)
    if(NOT POTREBY_ZIG_EXECUTABLE)
        message(FATAL_ERROR "POTREBY_ENABLE_ZIG_NATIVE_ABI requires Zig 0.17.1 or newer on PATH")
    endif()
    if(CMAKE_CROSSCOMPILING AND POTREBY_ZIG_TARGET STREQUAL "")
        message(FATAL_ERROR "Set POTREBY_ZIG_TARGET when enabling Zig for a cross-compiled build")
    endif()
    set(POTREBY_ZIG_PREFIX "${CMAKE_CURRENT_BINARY_DIR}/zig-native")
    if(WIN32)
        set(POTREBY_ZIG_ARCHIVE "${POTREBY_ZIG_PREFIX}/lib/ivhs_potreby_zig.lib")
    else()
        set(POTREBY_ZIG_ARCHIVE "${POTREBY_ZIG_PREFIX}/lib/libivhs_potreby_zig.a")
    endif()
    set(POTREBY_ZIG_BUILD_ARGUMENTS --prefix "${POTREBY_ZIG_PREFIX}")
    if(NOT POTREBY_ZIG_TARGET STREQUAL "")
        list(APPEND POTREBY_ZIG_BUILD_ARGUMENTS "-Dtarget=${POTREBY_ZIG_TARGET}")
    endif()
    add_custom_command(
        OUTPUT "${POTREBY_ZIG_ARCHIVE}"
        COMMAND "${POTREBY_ZIG_EXECUTABLE}" fmt --check build.zig src/root.zig
        COMMAND "${POTREBY_ZIG_EXECUTABLE}" build test --summary all
        COMMAND "${POTREBY_ZIG_EXECUTABLE}" build ${POTREBY_ZIG_BUILD_ARGUMENTS} --summary all
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../zig"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/../zig/build.zig"
            "${CMAKE_CURRENT_SOURCE_DIR}/../zig/src/root.zig"
        VERBATIM
    )
    add_custom_target(potreby_zig_native_abi_build DEPENDS "${POTREBY_ZIG_ARCHIVE}")
    add_library(potreby_zig_native_abi STATIC IMPORTED GLOBAL)
    set_target_properties(potreby_zig_native_abi PROPERTIES
        IMPORTED_LOCATION "${POTREBY_ZIG_ARCHIVE}"
        INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/../zig/include"
    )
    add_dependencies(potreby_core potreby_zig_native_abi_build)
    target_include_directories(potreby_core PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/../zig/include")
    target_compile_definitions(potreby_core PRIVATE POTREBY_USE_ZIG_SATURATING_ABI=1)
    target_link_libraries(potreby_core PUBLIC potreby_zig_native_abi)
    if(POTREBY_BUILD_TESTS)
        add_executable(potreby_zig_abi_tests tests/zig_abi_smoke.cpp)
        target_link_libraries(potreby_zig_abi_tests PRIVATE Potreby::Core)
        add_dependencies(potreby_zig_abi_tests potreby_zig_native_abi_build)
        add_test(NAME potreby_zig_combat_abi COMMAND potreby_zig_abi_tests)
    endif()
endif()
