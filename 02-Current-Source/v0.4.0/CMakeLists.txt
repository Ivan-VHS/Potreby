cmake_minimum_required(VERSION 3.20)
include(GNUInstallDirs)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
option(POTREBY_ENABLE_AI_ASSISTANT "Build the optional native client for the local DAK Offline AI host" OFF)
option(POTREBY_ENABLE_NVIDIA_NSIGHT_PROFILE "Enable the optional NVIDIA Nsight Systems profile target" OFF)
option(POTREBY_INSTALL_USER_MUSIC "Install the selected user-supplied Potreby soundtrack for local installs" ON)
option(POTREBY_ENABLE_VISUAL_MODULES
    "Enable explicitly pinned presentation-profile DLLs in the native Windows host" OFF)
set(POTREBY_REAPER_SOURCE_DIR "" CACHE PATH
    "Optional Reaper source checkout providing the shared SHA-256-pinned DLL loader")

if(POTREBY_ENABLE_VISUAL_MODULES)
    if(NOT WIN32)
        message(FATAL_ERROR "POTREBY_ENABLE_VISUAL_MODULES is a Windows DLL feature")
    endif()
    if(POTREBY_REAPER_SOURCE_DIR)
        get_filename_component(_potreby_reaper_source "${POTREBY_REAPER_SOURCE_DIR}" REALPATH)
        if(NOT EXISTS "${_potreby_reaper_source}/src/native_module.c"
            OR NOT EXISTS "${_potreby_reaper_source}/src/sha256.c"
            OR NOT EXISTS "${_potreby_reaper_source}/include/reaper/native_module.h")
            message(FATAL_ERROR
                "POTREBY_REAPER_SOURCE_DIR must contain Reaper's native_module.c, sha256.c and public headers")
        endif()
        if(NOT TARGET reaper_native_module)
            enable_language(C)
            if(NOT TARGET reaper_sha256)
                add_library(reaper_sha256 STATIC "${_potreby_reaper_source}/src/sha256.c")
                target_include_directories(reaper_sha256 PUBLIC "${_potreby_reaper_source}/include")
                set_target_properties(reaper_sha256 PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
            endif()
            add_library(reaper_native_module STATIC "${_potreby_reaper_source}/src/native_module.c")
            target_include_directories(reaper_native_module PUBLIC "${_potreby_reaper_source}/include")
            target_link_libraries(reaper_native_module PUBLIC reaper_sha256 ${CMAKE_DL_LIBS})
            set_target_properties(reaper_native_module PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
        endif()
    endif()
    if(NOT TARGET reaper_native_module)
        message(FATAL_ERROR
            "POTREBY_ENABLE_VISUAL_MODULES requires a Reaper checkout exporting "
            "reaper_native_module; set POTREBY_REAPER_SOURCE_DIR")
    endif()

    add_library(potreby_presentation_module STATIC
        source/presentation_module.cpp
        source/presentation_module.hpp
        source/presentation_module_api.h
    )
    target_include_directories(potreby_presentation_module PUBLIC source)
    target_link_libraries(potreby_presentation_module PUBLIC reaper_native_module)
    target_compile_features(potreby_presentation_module PUBLIC cxx_std_20)
    potreby_enable_warnings(potreby_presentation_module)
    install(TARGETS potreby_presentation_module ARCHIVE DESTINATION lib)
    install(FILES
        source/presentation_module.hpp
        source/presentation_module_api.h
        DESTINATION include/potreby
    )
endif()

set(POTREBY_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin")
set(POTREBY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/source")
set(POTREBY_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests")
set(POTREBY_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters")

function(potreby_enable_warnings target_name)
    if(MSVC)
        target_compile_options(${target_name} PRIVATE /W4 /permissive- /EHsc /utf-8)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
endfunction()

if(WIN32)
    set(POTREBY_APP_TARGET Potreby)
    set(POTREBY_GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(POTREBY_GENERATED_DATA "${POTREBY_GENERATED_DIR}/windows_data.hpp")
    set(POTREBY_WINDOWS_COMBAT_ATLAS "${CMAKE_CURRENT_BINARY_DIR}/assets/fighters/combat_pose_atlas.png")

    add_custom_command(
        OUTPUT "${POTREBY_GENERATED_DATA}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${POTREBY_GENERATED_DIR}"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_windows_data.py"
            --fighters "${CMAKE_CURRENT_SOURCE_DIR}/data/fighters.v1.json"
            --roster "${POTREBY_ASSET_DIR}/fighter_roster_30.json"
            --arenas "${CMAKE_CURRENT_SOURCE_DIR}/data/arenas.v1.json"
            --output "${POTREBY_GENERATED_DATA}"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/generate_windows_data.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/data/fighters.v1.json"
            "${POTREBY_ASSET_DIR}/fighter_roster_30.json"
            "${CMAKE_CURRENT_SOURCE_DIR}/data/arenas.v1.json"
        VERBATIM
    )
    add_custom_target(potreby-windows-data DEPENDS "${POTREBY_GENERATED_DATA}")

    file(GLOB POTREBY_WINDOWS_ATLAS_PARTS CONFIGURE_DEPENDS
        "${POTREBY_ASSET_DIR}/combat_pose_atlas.b64/part-*.txt")
    add_custom_command(
        OUTPUT "${POTREBY_WINDOWS_COMBAT_ATLAS}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/assets/fighters"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_fighter_sprite_atlas.py"
            --parts-dir "${POTREBY_ASSET_DIR}/combat_pose_atlas.b64"
            --output "${POTREBY_WINDOWS_COMBAT_ATLAS}"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_fighter_sprite_atlas.py"
            ${POTREBY_WINDOWS_ATLAS_PARTS}
        VERBATIM
    )
    add_custom_target(potreby-windows-atlas DEPENDS "${POTREBY_WINDOWS_COMBAT_ATLAS}")

    add_executable(Potreby WIN32
        "${POTREBY_SOURCE_DIR}/windows_main.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_motion.cpp"
        "${POTREBY_SOURCE_DIR}/match_series.cpp"
        "${POTREBY_GENERATED_DATA}"
    )
    add_dependencies(Potreby potreby-windows-data potreby-windows-atlas)
    set_target_properties(Potreby PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")
    target_compile_features(Potreby PRIVATE cxx_std_20)
    target_include_directories(Potreby PRIVATE "${POTREBY_SOURCE_DIR}" "${POTREBY_GENERATED_DIR}")
    target_compile_definitions(Potreby PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX POTREBY_VERSION="${PROJECT_VERSION}")
    target_link_libraries(Potreby PRIVATE gdiplus user32 gdi32 shell32)
    if(POTREBY_ENABLE_VISUAL_MODULES)
        target_link_libraries(Potreby PRIVATE potreby_presentation_module)
        target_compile_definitions(Potreby PRIVATE POTREBY_ENABLE_VISUAL_MODULES=1)
    endif()
    potreby_enable_warnings(Potreby)

    add_custom_command(TARGET Potreby POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:Potreby>/assets/fighters"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${POTREBY_ASSET_DIR}/fighters_atlas.png" "$<TARGET_FILE_DIR:Potreby>/assets/fighters/fighters_atlas.png"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${POTREBY_WINDOWS_COMBAT_ATLAS}" "$<TARGET_FILE_DIR:Potreby>/assets/fighters/combat_pose_atlas.png"
        VERBATIM
    )

    install(TARGETS Potreby RUNTIME DESTINATION .)
    install(FILES "${POTREBY_ASSET_DIR}/fighters_atlas.png" "${POTREBY_WINDOWS_COMBAT_ATLAS}" DESTINATION assets/fighters)
    install(FILES "${CMAKE_SOURCE_DIR}/README.md" "${CMAKE_SOURCE_DIR}/README.ru.md" "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION .)
else()
    find_package(X11 REQUIRED)
    find_package(PNG REQUIRED)
    find_program(POTREBY_FFPLAY_EXECUTABLE NAMES ffplay)
    set(POTREBY_APP_TARGET potreby)

    add_executable(potreby
        "${POTREBY_SOURCE_DIR}/main.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_animation.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_motion.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_sprite_atlas_x11.cpp"
        "${POTREBY_SOURCE_DIR}/music_player.cpp"
    )
    set_target_properties(potreby PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")
    target_compile_features(potreby PRIVATE cxx_std_20)
    target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR})
    target_link_libraries(potreby PRIVATE ${X11_LIBRARIES} PNG::PNG)

    set(POTREBY_LINUX_COMBAT_ATLAS "${CMAKE_CURRENT_BINARY_DIR}/assets/fighters/combat_pose_atlas.png")
    file(GLOB POTREBY_LINUX_ATLAS_PARTS CONFIGURE_DEPENDS
        "${POTREBY_ASSET_DIR}/combat_pose_atlas.b64/part-*.txt")
    add_custom_command(
        OUTPUT "${POTREBY_LINUX_COMBAT_ATLAS}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_CURRENT_BINARY_DIR}/assets/fighters"
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_fighter_sprite_atlas.py"
            --parts-dir "${POTREBY_ASSET_DIR}/combat_pose_atlas.b64"
            --output "${POTREBY_LINUX_COMBAT_ATLAS}"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tools/assemble_fighter_sprite_atlas.py" ${POTREBY_LINUX_ATLAS_PARTS}
        VERBATIM
    )
    add_custom_target(potreby-sprite-atlas DEPENDS "${POTREBY_LINUX_COMBAT_ATLAS}")
    add_dependencies(potreby potreby-sprite-atlas)

    target_compile_definitions(potreby PRIVATE
        POTREBY_VERSION="${PROJECT_VERSION}"
        POTREBY_ASSET_DIR="${POTREBY_ASSET_DIR}"
        POTREBY_COMBAT_SPRITE_ATLAS_DEFAULT="${POTREBY_LINUX_COMBAT_ATLAS}"
        POTREBY_INSTALL_ASSET_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/assets/fighters"
        POTREBY_AUDIO_ASSET_DIR="${CMAKE_SOURCE_DIR}/Audio/MP3"
        POTREBY_INSTALL_AUDIO_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/audio"
    )
    if(POTREBY_FFPLAY_EXECUTABLE)
        target_compile_definitions(potreby PRIVATE POTREBY_FFPLAY_DEFAULT="${POTREBY_FFPLAY_EXECUTABLE}")
    endif()
    potreby_enable_warnings(potreby)

    install(TARGETS potreby RUNTIME DESTINATION bin)
    install(FILES "${POTREBY_LINUX_COMBAT_ATLAS}" DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/assets/fighters")
    install(FILES "${CMAKE_SOURCE_DIR}/README.md" "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/potreby")

    if(POTREBY_INSTALL_USER_MUSIC AND EXISTS "${CMAKE_SOURCE_DIR}/Audio/MP3")
        install(DIRECTORY "${CMAKE_SOURCE_DIR}/Audio/MP3/" DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/audio" FILES_MATCHING PATTERN "*.mp3")
    endif()
    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ImageForge.cmake")
endif()


if(POTREBY_ENABLE_AI_ASSISTANT)
    find_package(CURL REQUIRED)
    find_package(nlohmann_json 3.11 CONFIG REQUIRED)

    add_library(potreby-ai-assistant STATIC
        "${POTREBY_SOURCE_DIR}/ai_assistant.cpp"
    )
    target_compile_features(potreby-ai-assistant PUBLIC cxx_std_20)
    target_include_directories(potreby-ai-assistant PUBLIC "${POTREBY_SOURCE_DIR}")
    target_link_libraries(potreby-ai-assistant
        PUBLIC CURL::libcurl nlohmann_json::nlohmann_json)
    potreby_enable_warnings(potreby-ai-assistant)
    target_link_libraries(${POTREBY_APP_TARGET} PRIVATE potreby-ai-assistant)
endif()

if(POTREBY_ENABLE_NVIDIA_NSIGHT_PROFILE)
    find_program(POTREBY_NSYS_EXECUTABLE NAMES nsys REQUIRED)
    add_custom_target(potreby-nvidia-nsight-profile
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/profiles"
        COMMAND "${POTREBY_NSYS_EXECUTABLE}" profile
            --force-overwrite=true
            --trace=osrt
            --output "${CMAKE_BINARY_DIR}/profiles/potreby-self-test"
            "$<TARGET_FILE:${POTREBY_APP_TARGET}>" --self-test
        USES_TERMINAL
        COMMENT "Profiling the native Potreby self-test with NVIDIA Nsight Systems"
        VERBATIM
    )
endif()

if(BUILD_TESTING AND POTREBY_ENABLE_VISUAL_MODULES)
    add_library(potreby-test-presentation-dll SHARED
        tests/presentation_module_fixture.cpp
    )
    target_include_directories(potreby-test-presentation-dll PRIVATE source)
    target_compile_features(potreby-test-presentation-dll PRIVATE cxx_std_20)

    add_executable(potreby.presentation-module-tests
        tests/presentation_module_tests.cpp
    )
    target_link_libraries(potreby.presentation-module-tests PRIVATE
        potreby_presentation_module reaper_sha256)
    add_dependencies(potreby.presentation-module-tests potreby-test-presentation-dll)
    potreby_enable_warnings(potreby-test-presentation-dll)
    potreby_enable_warnings(potreby.presentation-module-tests)
    add_test(
        NAME potreby.presentation-module-dll
        COMMAND potreby.presentation-module-tests "$<TARGET_FILE:potreby-test-presentation-dll>"
    )
endif()

if(BUILD_TESTING)
    add_executable(potreby.procedural-combat-tests "${POTREBY_TEST_DIR}/procedural_combat_tests.cpp" "${POTREBY_SOURCE_DIR}/procedural_combat.cpp")
    target_include_directories(potreby.procedural-combat-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.procedural-combat-tests)
    add_test(NAME potreby.procedural-combat COMMAND potreby.procedural-combat-tests)

    add_executable(potreby.match-series-tests "${POTREBY_TEST_DIR}/match_series_tests.cpp" "${POTREBY_SOURCE_DIR}/match_series.cpp" "${POTREBY_SOURCE_DIR}/procedural_combat.cpp")
    target_include_directories(potreby.match-series-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.match-series-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.match-series-tests)
    add_test(NAME potreby.match-series COMMAND potreby.match-series-tests)

    add_executable(potreby.fighter-animation-tests "${POTREBY_TEST_DIR}/fighter_animation_tests.cpp" "${POTREBY_SOURCE_DIR}/fighter_animation.cpp")
    target_include_directories(potreby.fighter-animation-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.fighter-animation-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.fighter-animation-tests)
    add_test(NAME potreby.fighter-animation COMMAND potreby.fighter-animation-tests)

    add_executable(potreby.fighter-motion-tests "${POTREBY_TEST_DIR}/fighter_motion_tests.cpp" "${POTREBY_SOURCE_DIR}/fighter_motion.cpp")
    target_include_directories(potreby.fighter-motion-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.fighter-motion-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.fighter-motion-tests)
    add_test(NAME potreby.fighter-motion COMMAND potreby.fighter-motion-tests)

    add_test(NAME potreby.self-test COMMAND ${POTREBY_APP_TARGET} --self-test)

    if(WIN32)
        # Keep the Windows GUI's MessageBox-based help/version paths out of headless CI.
    else()
        add_test(NAME potreby.cli-help COMMAND ${POTREBY_APP_TARGET} --help)
        add_test(NAME potreby.cli-version COMMAND ${POTREBY_APP_TARGET} --version)

        add_executable(potreby.fake-ffplay "${POTREBY_TEST_DIR}/fake_ffplay.cpp")
        add_executable(potreby.music-director-tests "${POTREBY_TEST_DIR}/music_director_tests.cpp" "${POTREBY_SOURCE_DIR}/music_player.cpp")
        target_include_directories(potreby.music-director-tests PRIVATE "${POTREBY_SOURCE_DIR}")
        target_compile_features(potreby.music-director-tests PRIVATE cxx_std_20)
        add_test(NAME potreby.music-director COMMAND potreby.music-director-tests)

        add_executable(potreby.music-player-tests "${POTREBY_TEST_DIR}/music_player_process_tests.cpp" "${POTREBY_SOURCE_DIR}/music_player.cpp")
        target_include_directories(potreby.music-player-tests PRIVATE "${POTREBY_SOURCE_DIR}")
        target_compile_features(potreby.music-player-tests PRIVATE cxx_std_20)
        add_dependencies(potreby.music-player-tests potreby.fake-ffplay)
        add_test(NAME potreby.music-player COMMAND potreby.music-player-tests $<TARGET_FILE:potreby.fake-ffplay>)
        set_tests_properties(potreby.music-player PROPERTIES TIMEOUT 10)

        add_executable(potreby.presentation-theme-tests "${POTREBY_TEST_DIR}/test_presentation_theme.cpp")
        target_include_directories(potreby.presentation-theme-tests PRIVATE "${POTREBY_SOURCE_DIR}")
        add_test(NAME potreby.presentation-theme COMMAND potreby.presentation-theme-tests)

        add_executable(potreby.sprite-atlas-x11-tests "${POTREBY_TEST_DIR}/sprite_atlas_x11_smoke.cpp" "${POTREBY_SOURCE_DIR}/fighter_animation.cpp" "${POTREBY_SOURCE_DIR}/fighter_sprite_atlas_x11.cpp")
        target_include_directories(potreby.sprite-atlas-x11-tests PRIVATE "${POTREBY_SOURCE_DIR}" ${X11_INCLUDE_DIR})
        target_compile_features(potreby.sprite-atlas-x11-tests PRIVATE cxx_std_20)
        target_link_libraries(potreby.sprite-atlas-x11-tests PRIVATE ${X11_LIBRARIES} PNG::PNG)
        find_program(POTREBY_XVFB_RUN_EXECUTABLE xvfb-run)
        if(POTREBY_XVFB_RUN_EXECUTABLE)
            add_test(NAME potreby.sprite-atlas-x11 COMMAND "${POTREBY_XVFB_RUN_EXECUTABLE}" -a $<TARGET_FILE:potreby.sprite-atlas-x11-tests> "${POTREBY_LINUX_COMBAT_ATLAS}")
        endif()
    endif()


    if(POTREBY_ENABLE_AI_ASSISTANT)
        add_executable(potreby.ai-assistant-tests
            "${POTREBY_TEST_DIR}/ai_assistant_tests.cpp"
            "${POTREBY_SOURCE_DIR}/ai_assistant.cpp")
        target_include_directories(potreby.ai-assistant-tests PRIVATE "${POTREBY_SOURCE_DIR}")
        target_compile_features(potreby.ai-assistant-tests PRIVATE cxx_std_20)
        target_link_libraries(potreby.ai-assistant-tests PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
        potreby_enable_warnings(potreby.ai-assistant-tests)
        add_test(NAME potreby.ai-assistant COMMAND potreby.ai-assistant-tests)
        set_tests_properties(potreby.ai-assistant PROPERTIES TIMEOUT 10)
    endif()

    add_test(NAME potreby.fighter-motion-manifest COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_motion_library.py" --manifest "${POTREBY_ASSET_DIR}/production-motion-library.v1.json" --roster "${POTREBY_ASSET_DIR}/fighter_roster_30.json")
    add_test(NAME potreby.tactical-plan-ui COMMAND "${Python3_EXECUTABLE}" "${POTREBY_TEST_DIR}/test_tactical_plan_ui.py")
endif()
