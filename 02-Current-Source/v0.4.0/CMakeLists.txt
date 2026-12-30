cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)
include(GNUInstallDirs)
find_package(Python3 COMPONENTS Interpreter REQUIRED)

if(WIN32)
    # Native Windows host: Win32 windowing + GDI+ rendering, shared C++20 combat rules.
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

    add_executable(potreby WIN32
        source/windows/main_win32.cpp
        source/windows/potreby.rc
        source/procedural_combat.cpp
        source/fighter_motion.cpp)
    add_dependencies(potreby potreby-sprite-atlas)
    target_compile_features(potreby PRIVATE cxx_std_20)
    target_include_directories(potreby PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/source")
    target_compile_definitions(potreby PRIVATE
        POTREBY_VERSION="${PROJECT_VERSION}"
        POTREBY_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters"
        WINVER=0x0A00
        _WIN32_WINNT=0x0A00)
    target_link_libraries(potreby PRIVATE gdiplus user32 gdi32)

    if(MSVC)
        target_compile_options(potreby PRIVATE /W4 /permissive- /EHsc /utf-8)
        # The custom RT_MANIFEST is embedded by the .rc file; suppress the
        # duplicate linker-generated manifest resource.
        target_link_options(potreby PRIVATE /MANIFEST:NO)
        set_property(TARGET potreby PROPERTY MSVC_RUNTIME_LIBRARY
            "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()

    set(POTREBY_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin")
    set_target_properties(potreby PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${POTREBY_RUNTIME_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${POTREBY_RUNTIME_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${POTREBY_RUNTIME_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${POTREBY_RUNTIME_DIR}")
    add_custom_command(TARGET potreby POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:potreby>/assets/fighters"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/fighters_atlas.png"
                "$<TARGET_FILE_DIR:potreby>/assets/fighters/fighters_atlas.png"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${POTREBY_SPRITE_ATLAS_OUTPUT}"
                "$<TARGET_FILE_DIR:potreby>/assets/fighters/combat_pose_atlas.png"
        VERBATIM)

    if(BUILD_TESTING)
        add_executable(potreby.procedural-combat-tests
            tests/procedural_combat_tests.cpp source/procedural_combat.cpp)
        target_include_directories(potreby.procedural-combat-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.procedural-combat COMMAND potreby.procedural-combat-tests)

        add_executable(potreby.fighter-motion-tests
            tests/fighter_motion_tests.cpp source/fighter_motion.cpp)
        target_include_directories(potreby.fighter-motion-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.fighter-motion-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.fighter-motion COMMAND potreby.fighter-motion-tests)

        add_executable(potreby.fighter-animation-tests
            tests/fighter_animation_tests.cpp source/fighter_animation.cpp)
        target_include_directories(potreby.fighter-animation-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.fighter-animation-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.fighter-animation COMMAND potreby.fighter-animation-tests)

        add_executable(potreby.presentation-theme-tests tests/test_presentation_theme.cpp)
        target_include_directories(potreby.presentation-theme-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.presentation-theme-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.presentation-theme COMMAND potreby.presentation-theme-tests)

        add_test(NAME potreby.windows-self-test COMMAND $<TARGET_FILE:potreby> --self-test)
    endif()

    install(TARGETS potreby RUNTIME DESTINATION .)
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/fighters_atlas.png"
        "${POTREBY_SPRITE_ATLAS_OUTPUT}"
        DESTINATION assets/fighters)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/"
        DESTINATION assets/fighters
        FILES_MATCHING PATTERN "*.json")
    install(FILES
        "${CMAKE_SOURCE_DIR}/README.md"
        "${CMAKE_SOURCE_DIR}/README.ru.md"
        "${CMAKE_SOURCE_DIR}/LICENSE"
        DESTINATION .)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/docs/WINDOWS_BUILD.md"
        DESTINATION docs)
else()
    find_package(X11 REQUIRED)
    find_package(PNG REQUIRED)
    find_program(POTREBY_FFPLAY_EXECUTABLE NAMES ffplay)
    option(POTREBY_INSTALL_USER_MUSIC
        "Install the selected user-supplied Potreby soundtrack for local installs" ON)

    add_executable(potreby source/main.cpp source/procedural_combat.cpp
        source/fighter_animation.cpp source/fighter_motion.cpp
        source/fighter_sprite_atlas_x11.cpp source/music_player.cpp)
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
        POTREBY_INSTALL_ASSET_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/assets/fighters"
        POTREBY_AUDIO_ASSET_DIR="${CMAKE_SOURCE_DIR}/Audio/MP3"
        POTREBY_INSTALL_AUDIO_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/audio")
    if(POTREBY_FFPLAY_EXECUTABLE)
        target_compile_definitions(potreby PRIVATE
            POTREBY_FFPLAY_DEFAULT="${POTREBY_FFPLAY_EXECUTABLE}")
    endif()

    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()

    set(POTREBY_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin")
    set_target_properties(potreby PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")

    if(BUILD_TESTING)
        add_executable(potreby.music-director-tests
            tests/music_director_tests.cpp source/music_player.cpp)
        target_include_directories(potreby.music-director-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.music-director-tests PRIVATE cxx_std_20)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(potreby.music-director-tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
        endif()
        add_test(NAME potreby.music-director COMMAND potreby.music-director-tests)

        add_executable(potreby.fake-ffplay tests/fake_ffplay.cpp)
        add_executable(potreby.music-player-tests
            tests/music_player_process_tests.cpp source/music_player.cpp)
        target_include_directories(potreby.music-player-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.music-player-tests PRIVATE cxx_std_20)
        add_dependencies(potreby.music-player-tests potreby.fake-ffplay)
        add_test(NAME potreby.music-player
            COMMAND potreby.music-player-tests $<TARGET_FILE:potreby.fake-ffplay>)
        set_tests_properties(potreby.music-player PROPERTIES TIMEOUT 10)

        add_executable(potreby.presentation-theme-tests tests/test_presentation_theme.cpp)
        target_include_directories(potreby.presentation-theme-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        add_test(NAME potreby.presentation-theme COMMAND potreby.presentation-theme-tests)

        add_test(NAME potreby.self-test COMMAND potreby --self-test)
        add_test(NAME potreby.cli-help COMMAND potreby --help)
        add_test(NAME potreby.cli-version COMMAND potreby --version)

        add_executable(potreby.procedural-combat-tests
            tests/procedural_combat_tests.cpp source/procedural_combat.cpp)
        target_include_directories(potreby.procedural-combat-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(potreby.procedural-combat-tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
        endif()
        add_test(NAME potreby.procedural-combat COMMAND potreby.procedural-combat-tests)

        add_executable(potreby.fighter-animation-tests
            tests/fighter_animation_tests.cpp source/fighter_animation.cpp)
        target_include_directories(potreby.fighter-animation-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.fighter-animation-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.fighter-animation COMMAND potreby.fighter-animation-tests)

        add_executable(potreby.fighter-motion-tests
            tests/fighter_motion_tests.cpp source/fighter_motion.cpp)
        target_include_directories(potreby.fighter-motion-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source")
        target_compile_features(potreby.fighter-motion-tests PRIVATE cxx_std_20)
        if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(potreby.fighter-motion-tests PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
        endif()
        add_test(NAME potreby.fighter-motion COMMAND potreby.fighter-motion-tests)

        add_test(NAME potreby.fighter-motion-manifest
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_motion_library.py"
                --manifest "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/production-motion-library.v1.json"
                --roster "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters/fighter_roster_30.json")

        add_executable(potreby.sprite-atlas-x11-tests
            tests/sprite_atlas_x11_smoke.cpp
            source/fighter_animation.cpp
            source/fighter_sprite_atlas_x11.cpp)
        target_include_directories(potreby.sprite-atlas-x11-tests PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/source" ${X11_INCLUDE_DIR})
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
    if(POTREBY_INSTALL_USER_MUSIC AND EXISTS "${CMAKE_SOURCE_DIR}/Audio/MP3")
        install(DIRECTORY "${CMAKE_SOURCE_DIR}/Audio/MP3/"
            DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/audio"
            FILES_MATCHING PATTERN "*.mp3")
    endif()
    install(FILES "${CMAKE_SOURCE_DIR}/README.md"
                  "${CMAKE_SOURCE_DIR}/LICENSE"
            DESTINATION share/doc/potreby)

    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ImageForge.cmake")
endif()
