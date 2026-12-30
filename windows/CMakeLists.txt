cmake_minimum_required(VERSION 3.20)
project(PotrebyWindows VERSION 0.5.0 LANGUAGES CXX)

if(MSVC)
    # Keep the portable ZIP independent of a separately installed VC++ runtime.
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(CTest)
find_package(Python3 COMPONENTS Interpreter REQUIRED)

set(POTREBY_SOURCE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../02-Current-Source/v0.4.0")
set(POTREBY_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(POTREBY_GENERATED_DATA "${POTREBY_GENERATED_DIR}/windows_data.hpp")

add_custom_command(
    OUTPUT "${POTREBY_GENERATED_DATA}"
    COMMAND "${Python3_EXECUTABLE}"
        "${POTREBY_SOURCE_ROOT}/tools/generate_windows_data.py"
        --fighters "${POTREBY_SOURCE_ROOT}/data/fighters.v1.json"
        --roster "${POTREBY_SOURCE_ROOT}/assets/fighters/fighter_roster_30.json"
        --arenas "${POTREBY_SOURCE_ROOT}/data/arenas.v1.json"
        --output "${POTREBY_GENERATED_DATA}"
    DEPENDS
        "${POTREBY_SOURCE_ROOT}/tools/generate_windows_data.py"
        "${POTREBY_SOURCE_ROOT}/data/fighters.v1.json"
        "${POTREBY_SOURCE_ROOT}/assets/fighters/fighter_roster_30.json"
        "${POTREBY_SOURCE_ROOT}/data/arenas.v1.json"
    VERBATIM
)
add_custom_target(potreby-windows-data DEPENDS "${POTREBY_GENERATED_DATA}")

add_executable(Potreby WIN32
    "${POTREBY_SOURCE_ROOT}/source/windows_main.cpp"
    "${POTREBY_SOURCE_ROOT}/source/procedural_combat.cpp"
    "${POTREBY_SOURCE_ROOT}/source/fighter_motion.cpp"
    "${POTREBY_SOURCE_ROOT}/source/match_series.cpp"
    "${POTREBY_GENERATED_DATA}"
)
add_dependencies(Potreby potreby-windows-data)
target_compile_features(Potreby PRIVATE cxx_std_20)
target_include_directories(Potreby PRIVATE
    "${POTREBY_SOURCE_ROOT}/source"
    "${POTREBY_GENERATED_DIR}"
)
target_compile_definitions(Potreby PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    POTREBY_VERSION="0.5.0"
)
target_link_libraries(Potreby PRIVATE gdiplus user32 gdi32 shell32)

if(MSVC)
    target_compile_options(Potreby PRIVATE /W4 /permissive- /EHsc /utf-8)
else()
    target_compile_options(Potreby PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(potreby-windows-match-tests
        "${POTREBY_SOURCE_ROOT}/tests/match_series_tests.cpp"
        "${POTREBY_SOURCE_ROOT}/source/match_series.cpp"
        "${POTREBY_SOURCE_ROOT}/source/procedural_combat.cpp"
    )
    target_include_directories(potreby-windows-match-tests PRIVATE
        "${POTREBY_SOURCE_ROOT}/source"
    )
    target_compile_features(potreby-windows-match-tests PRIVATE cxx_std_20)
    add_test(NAME potreby.windows-match-series
        COMMAND potreby-windows-match-tests)

    add_executable(potreby-windows-combat-tests
        "${POTREBY_SOURCE_ROOT}/tests/procedural_combat_tests.cpp"
        "${POTREBY_SOURCE_ROOT}/source/procedural_combat.cpp"
    )
    target_include_directories(potreby-windows-combat-tests PRIVATE
        "${POTREBY_SOURCE_ROOT}/source"
    )
    target_compile_features(potreby-windows-combat-tests PRIVATE cxx_std_20)
    add_test(NAME potreby.windows-procedural-combat
        COMMAND potreby-windows-combat-tests)
endif()

install(TARGETS Potreby RUNTIME DESTINATION .)
install(FILES
    "${CMAKE_CURRENT_LIST_DIR}/../LICENSE"
    "${CMAKE_CURRENT_LIST_DIR}/README.md"
    DESTINATION .
)

set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "Potreby — procedural 2D arcade fighting game for Windows")
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-Windows-x86_64")
set(CPACK_GENERATOR "ZIP")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)
include(CPack)
