cmake_minimum_required(VERSION 3.20)
include(GNUInstallDirs)

include(CTest)
include(GNUInstallDirs)
option(POTREBY_INSTALL_USER_MUSIC "Install the selected user-supplied Potreby soundtrack for local installs" ON)

# The Windows host is a native Win32/GDI executable. It shares the exact
# deterministic combat and fighter-motion modules with the Linux/X11 host,
# without introducing X11, libpng, SDL or a browser runtime on Windows.
if(WIN32)
    if(MSVC)
        # Ship a self-contained executable without a separately installed
        # Visual C++ runtime redistributable.
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()

    add_executable(potreby WIN32
        source/win32_host.cpp
        source/procedural_combat.cpp
        source/fighter_motion.cpp
        source/match_series.cpp
    )
    target_compile_features(potreby PRIVATE cxx_std_20)
    target_include_directories(potreby PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source")
    target_link_libraries(potreby PRIVATE user32 gdi32)
    if(MSVC)
        target_compile_options(potreby PRIVATE /W4 /permissive- /EHsc)
    endif()

    set(POTREBY_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin")
    set_target_properties(potreby PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")

    if(BUILD_TESTING)
        add_executable(potreby.procedural-combat-tests
            tests/procedural_combat_tests.cpp
            source/procedural_combat.cpp)
        target_include_directories(potreby.procedural-combat-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.procedural-combat
            COMMAND potreby.procedural-combat-tests)

        add_executable(potreby.fighter-motion-tests
            tests/fighter_motion_tests.cpp
            source/fighter_motion.cpp)
        target_include_directories(potreby.fighter-motion-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.fighter-motion-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.fighter-motion
            COMMAND potreby.fighter-motion-tests)

        add_executable(potreby.match-series-tests
            tests/match_series_tests.cpp
            source/match_series.cpp)
        target_include_directories(potreby.match-series-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.match-series-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.match-series
            COMMAND potreby.match-series-tests)
    endif()

    install(TARGETS potreby RUNTIME DESTINATION bin)
    install(FILES "${CMAKE_SOURCE_DIR}/README.md"
                  "${CMAKE_SOURCE_DIR}/LICENSE"
                  "${CMAKE_CURRENT_SOURCE_DIR}/docs/windows.md"
            DESTINATION "share/doc/potreby")
    return()
endif()

find_package(X11 REQUIRED)
find_package(PNG REQUIRED)
find_package(Python3 COMPONENTS Interpreter REQUIRED)
find_program(POTREBY_FFPLAY_EXECUTABLE NAMES ffplay)

add_executable(potreby source/main.cpp source/procedural_combat.cpp
    source/combat_systems.cpp source/fighter_animation.cpp source/fighter_sprite_atlas_x11.cpp
    source/combat_engine_v1.cpp source/procedural_animation.cpp)
target_compile_features(potreby PRIVATE cxx_std_20)
target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(potreby PRIVATE ${X11_LIBRARIES} PNG::PNG)

set(POTREBY_SPRITE_ATLAS_OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/assets/fighters/combat_pose_atlas.png")
file(GLOB POTREBY_SPRITE_ATLAS_PARTS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/combat_pose_atlas.b64/part-*.txt")
add_custom_command(
    OUTPUT "${POTREBY_SPRITE_ATLAS_OUTPUT}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/assets/fighters"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_fighter_sprite_atlas.py"
            --parts-dir "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/combat_pose_atlas.b64"
            --output "${POTREBY_SPRITE_ATLAS_OUTPUT}"
    DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_fighter_sprite_atlas.py"
            ${POTREBY_SPRITE_ATLAS_PARTS}
    VERBATIM)
add_custom_target(potreby-sprite-atlas DEPENDS "${POTREBY_SPRITE_ATLAS_OUTPUT}")
add_dependencies(potreby potreby-sprite-atlas)
target_compile_definitions(potreby PRIVATE
    POTREBY_VERSION="${PROJECT_VERSION}"
    POTREBY_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters"
    POTREBY_COMBAT_SPRITE_ATLAS_DEFAULT="${POTREBY_SPRITE_ATLAS_OUTPUT}"
    POTREBY_INSTALL_ASSET_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/assets/fighters")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    target_compile_options(potreby_combat PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    target_compile_options(potreby_live_audio PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

# Build output belongs in the build tree, never in tracked source folders.
set(POTREBY_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin")
set_target_properties(potreby PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "\${POTREBY_RUNTIME_DIR}")

if(BUILD_TESTING)
    add_executable(potreby_procedural_combat_tests ${CMAKE_CURRENT_SOURCE_DIR}/../../tests/test_procedural_combat.cpp)
    target_link_libraries(potreby_procedural_combat_tests PRIVATE potreby_combat)
    add_test(NAME potreby.procedural-combat COMMAND potreby_procedural_combat_tests)

    add_executable(potreby.presentation-theme-tests tests/test_presentation_theme.cpp)
    target_include_directories(potreby.presentation-theme-tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.presentation-theme-tests PRIVATE cxx_std_20)
    set_target_properties(potreby.presentation-theme-tests PROPERTIES CXX_EXTENSIONS OFF)
    add_test(NAME potreby.presentation-theme COMMAND potreby.presentation-theme-tests)

    add_test(NAME potreby.self-test COMMAND potreby --self-test)
    add_test(NAME potreby.cli-help COMMAND potreby --help)
    add_test(NAME potreby.cli-version COMMAND potreby --version)

    add_executable(potreby.procedural-combat-tests
        tests/procedural_combat_tests.cpp
        source/procedural_combat.cpp
        source/combat_systems.cpp)
    target_include_directories(potreby.procedural-combat-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby.procedural-combat-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
    add_test(NAME potreby.procedural-combat
        COMMAND potreby.procedural-combat-tests)

    add_executable(potreby.combat-engine-v1-tests
        tests/combat_engine_v1_tests.cpp source/combat_engine_v1.cpp)
    target_include_directories(potreby.combat-engine-v1-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.combat-engine-v1-tests PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby.combat-engine-v1-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
    add_test(NAME potreby.combat-engine-v1
        COMMAND potreby.combat-engine-v1-tests)

    add_executable(potreby.procedural-animation-tests
        tests/procedural_animation_tests.cpp source/procedural_animation.cpp)
    target_include_directories(potreby.procedural-animation-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.procedural-animation-tests PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby.procedural-animation-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
    add_test(NAME potreby.procedural-animation
        COMMAND potreby.procedural-animation-tests)

    add_executable(potreby.combat-systems-tests
        tests/combat_systems_tests.cpp
        source/combat_systems.cpp)
    target_include_directories(potreby.combat-systems-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.combat-systems-tests PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby.combat-systems-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
    add_test(NAME potreby.combat-systems
        COMMAND potreby.combat-systems-tests)

    add_executable(potreby.combat-runtime-integration-tests
        tests/combat_runtime_integration_tests.cpp
        source/procedural_combat.cpp
        source/combat_systems.cpp)
    target_include_directories(potreby.combat-runtime-integration-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.combat-runtime-integration-tests PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby.combat-runtime-integration-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
    add_test(NAME potreby.combat-runtime-integration
        COMMAND potreby.combat-runtime-integration-tests)

    add_executable(potreby.fighter-animation-tests
        tests/fighter_animation_tests.cpp
        source/fighter_animation.cpp)
    target_include_directories(potreby.fighter-animation-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.fighter-animation-tests PRIVATE cxx_std_20)
    add_test(NAME potreby.fighter-animation
        COMMAND potreby.fighter-animation-tests)

    add_executable(potreby.sprite-atlas-x11-tests
        tests/sprite_atlas_x11_smoke.cpp
        source/fighter_animation.cpp
        source/fighter_sprite_atlas_x11.cpp)
    target_include_directories(potreby.sprite-atlas-x11-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source ${X11_INCLUDE_DIR})
    target_compile_features(potreby.sprite-atlas-x11-tests PRIVATE cxx_std_20)
    target_link_libraries(potreby.sprite-atlas-x11-tests PRIVATE
        ${X11_LIBRARIES} PNG::PNG)
    find_program(POTREBY_XVFB_RUN_EXECUTABLE xvfb-run)
    if(POTREBY_XVFB_RUN_EXECUTABLE)
        add_test(NAME potreby.sprite-atlas-x11
            COMMAND "${POTREBY_XVFB_RUN_EXECUTABLE}" -a
                    $<TARGET_FILE:potreby.sprite-atlas-x11-tests>
                    "${POTREBY_SPRITE_ATLAS_OUTPUT}")
    endif()
endif()

install(TARGETS potreby RUNTIME DESTINATION bin)
install(FILES "${POTREBY_SPRITE_ATLAS_OUTPUT}"
    DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/assets/fighters")
# Historical image/media assets are deliberately not redistributed in the
# runtime archive until their individual rights have been audited.
install(FILES "${CMAKE_SOURCE_DIR}/README.md"
              "${CMAKE_SOURCE_DIR}/LICENSE"
        DESTINATION share/doc/potreby)
