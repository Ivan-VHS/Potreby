cmake_minimum_required(VERSION 3.20)
include(GNUInstallDirs)

find_package(Python3 COMPONENTS Interpreter REQUIRED)
option(POTREBY_ENABLE_AI_ASSISTANT "Build the optional native client for the local Duck Offline AI host" OFF)
option(POTREBY_ENABLE_NVIDIA_NSIGHT_PROFILE "Enable the optional NVIDIA Nsight Systems profile target" OFF)

set(POTREBY_RUNTIME_DIR "${CMAKE_BINARY_DIR}/bin")
set(POTREBY_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/source")
set(POTREBY_TEST_DIR "${CMAKE_CURRENT_SOURCE_DIR}/tests")
set(POTREBY_ASSET_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters")

# The active v0.4.0 source can also be configured directly from the repository root.
# Keep warning policy local so every active target has one consistent baseline.
if(NOT COMMAND potreby_enable_warnings)
    function(potreby_enable_warnings target_name)
        if(MSVC)
            target_compile_options(${target_name} PRIVATE /W4 /permissive-)
        elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
            target_compile_options(${target_name} PRIVATE
                -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endif()
    endfunction()
endif()

function(potreby_add_native_test target_name test_name)
    cmake_parse_arguments(TEST "NO_WARNINGS" "" "DEPENDS;INCLUDE_DIRS;LINK_LIBRARIES;ARGS" ${ARGN})
    add_executable(${target_name} ${TEST_UNPARSED_ARGUMENTS})
    target_include_directories(${target_name} PRIVATE "${POTREBY_SOURCE_DIR}" ${TEST_INCLUDE_DIRS})
    target_compile_features(${target_name} PRIVATE cxx_std_20)
    if(TEST_LINK_LIBRARIES)
        target_link_libraries(${target_name} PRIVATE ${TEST_LINK_LIBRARIES})
    endif()
    if(TEST_DEPENDS)
        add_dependencies(${target_name} ${TEST_DEPENDS})
    endif()
    if(NOT TEST_NO_WARNINGS)
        potreby_enable_warnings(${target_name})
    endif()
    add_test(NAME ${test_name} COMMAND ${target_name} ${TEST_ARGS})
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
        "${POTREBY_SOURCE_DIR}/audio_runtime.cpp"
        "${POTREBY_SOURCE_DIR}/arcade_presentation.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat_authoring.cpp"
        "${POTREBY_SOURCE_DIR}/combat_director.cpp"
        "${POTREBY_SOURCE_DIR}/combat_systems.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_motion.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_effects.cpp"
        "${POTREBY_SOURCE_DIR}/match_series.cpp"
        "${POTREBY_GENERATED_DATA}"
    )
    add_dependencies(Potreby potreby-windows-data potreby-windows-atlas)
    set_target_properties(Potreby PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")
    target_compile_features(Potreby PRIVATE cxx_std_20)
    target_include_directories(Potreby PRIVATE "${POTREBY_SOURCE_DIR}" "${POTREBY_GENERATED_DIR}")
    target_compile_definitions(Potreby PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX POTREBY_VERSION="${PROJECT_VERSION}" POTREBY_INSTALL_AUDIO_DIR="assets/audio")
    target_link_libraries(Potreby PRIVATE gdiplus user32 gdi32 shell32)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio")
        add_custom_command(TARGET Potreby POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:Potreby>/assets/audio"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio"
                "$<TARGET_FILE_DIR:Potreby>/assets/audio"
            VERBATIM
        )
    endif()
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
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio")
        install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/" DESTINATION assets/audio)
    endif()
else()
    find_package(X11 REQUIRED)
    find_package(PNG REQUIRED)
    set(POTREBY_APP_TARGET potreby)

    add_executable(potreby
        "${POTREBY_SOURCE_DIR}/main.cpp"
        "${POTREBY_SOURCE_DIR}/audio_runtime.cpp"
        "${POTREBY_SOURCE_DIR}/arcade_presentation.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat_authoring.cpp"
        "${POTREBY_SOURCE_DIR}/combat_director.cpp"
        "${POTREBY_SOURCE_DIR}/combat_systems.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_animation.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_motion.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_effects.cpp"
        "${POTREBY_SOURCE_DIR}/fighter_sprite_atlas_x11.cpp"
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
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio")
        add_custom_command(TARGET potreby POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory "$<TARGET_FILE_DIR:potreby>/assets/audio"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio"
                "$<TARGET_FILE_DIR:potreby>/assets/audio"
            VERBATIM
        )
    endif()

    target_compile_definitions(potreby PRIVATE
        POTREBY_INSTALL_AUDIO_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/assets/audio"
        POTREBY_VERSION="${PROJECT_VERSION}"
        POTREBY_ASSET_DIR="${POTREBY_ASSET_DIR}"
        POTREBY_COMBAT_SPRITE_ATLAS_DEFAULT="${POTREBY_LINUX_COMBAT_ATLAS}"
        POTREBY_INSTALL_ASSET_DIR="${CMAKE_INSTALL_FULL_DATADIR}/potreby/assets/fighters"
    )
    potreby_enable_warnings(potreby)

    install(TARGETS potreby RUNTIME DESTINATION bin)
    install(FILES "${POTREBY_LINUX_COMBAT_ATLAS}" DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/assets/fighters")
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio")
        install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/" DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/assets/audio")
    endif()
    install(FILES "${CMAKE_SOURCE_DIR}/README.md" "${CMAKE_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/potreby")

    include("${CMAKE_CURRENT_SOURCE_DIR}/cmake/ImageForge.cmake")
endif()

# One optional ONNX worker is shared by the Linux and Windows game hosts.
# The native game remains fully playable when no model or ONNX Runtime is present.
add_library(potreby-native-policy STATIC
    "${POTREBY_SOURCE_DIR}/native_policy.cpp"
)
find_package(Threads REQUIRED)
target_compile_features(potreby-native-policy PUBLIC cxx_std_20)
target_include_directories(potreby-native-policy PUBLIC "${POTREBY_SOURCE_DIR}")
target_link_libraries(potreby-native-policy PUBLIC Threads::Threads)
potreby_enable_warnings(potreby-native-policy)

if(POTREBY_ENABLE_ONNX_POLICY)
    find_path(POTREBY_ONNXRUNTIME_INCLUDE_DIR
        NAMES onnxruntime_cxx_api.h
        HINTS "${POTREBY_ONNXRUNTIME_ROOT}/include"
              "${POTREBY_ONNXRUNTIME_ROOT}/include/onnxruntime/core/session"
        REQUIRED
    )
    find_library(POTREBY_ONNXRUNTIME_LIBRARY
        NAMES onnxruntime
        HINTS "${POTREBY_ONNXRUNTIME_ROOT}/lib"
              "${POTREBY_ONNXRUNTIME_ROOT}/lib64"
        REQUIRED
    )
    target_include_directories(potreby-native-policy PRIVATE
        "${POTREBY_ONNXRUNTIME_INCLUDE_DIR}")
    target_compile_definitions(potreby-native-policy PRIVATE
        POTREBY_HAS_ONNXRUNTIME=1)
    target_link_libraries(potreby-native-policy PUBLIC
        "${POTREBY_ONNXRUNTIME_LIBRARY}")

    # Keep the optional inference runtime discoverable after launching the
    # executable from a build tree or an installed portable package.
    if(WIN32)
        find_file(POTREBY_ONNXRUNTIME_RUNTIME_LIBRARY
            NAMES onnxruntime.dll
            HINTS "${POTREBY_ONNXRUNTIME_ROOT}/bin"
                  "${POTREBY_ONNXRUNTIME_ROOT}/lib"
            REQUIRED
        )
        add_custom_command(TARGET ${POTREBY_APP_TARGET} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${POTREBY_ONNXRUNTIME_RUNTIME_LIBRARY}"
                "$<TARGET_FILE_DIR:${POTREBY_APP_TARGET}>"
            VERBATIM
        )
        install(FILES "${POTREBY_ONNXRUNTIME_RUNTIME_LIBRARY}" DESTINATION .)
    elseif(POTREBY_ONNXRUNTIME_LIBRARY MATCHES "\\.(so|dylib)(\\..*)?$")
        get_filename_component(POTREBY_ONNXRUNTIME_LIBRARY_DIR
            "${POTREBY_ONNXRUNTIME_LIBRARY}" DIRECTORY)
        if(APPLE)
            set_property(TARGET ${POTREBY_APP_TARGET} APPEND PROPERTY
                BUILD_RPATH "${POTREBY_ONNXRUNTIME_LIBRARY_DIR}")
            set_property(TARGET ${POTREBY_APP_TARGET} APPEND PROPERTY
                INSTALL_RPATH "@loader_path")
        else()
            add_custom_command(TARGET ${POTREBY_APP_TARGET} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${POTREBY_ONNXRUNTIME_LIBRARY}"
                    "$<TARGET_FILE_DIR:${POTREBY_APP_TARGET}>"
                VERBATIM
            )
            set_property(TARGET ${POTREBY_APP_TARGET} APPEND PROPERTY
                INSTALL_RPATH "$ORIGIN")
            install(FILES "${POTREBY_ONNXRUNTIME_LIBRARY}" DESTINATION .)
        endif()
    endif()
else()
    target_compile_definitions(potreby-native-policy PRIVATE
        POTREBY_HAS_ONNXRUNTIME=0)
endif()

target_link_libraries(${POTREBY_APP_TARGET} PRIVATE potreby-native-policy)

# Cryptographic signing is optional and fail-closed when libsodium is absent.
add_library(potreby-replay-signature STATIC
    "${POTREBY_SOURCE_DIR}/replay_signature.cpp"
)
target_compile_features(potreby-replay-signature PUBLIC cxx_std_20)
target_include_directories(potreby-replay-signature PUBLIC "${POTREBY_SOURCE_DIR}")
potreby_enable_warnings(potreby-replay-signature)

if(POTREBY_ENABLE_REPLAY_SIGNATURES)
    find_path(POTREBY_LIBSODIUM_INCLUDE_DIR
        NAMES sodium.h
        HINTS "${POTREBY_LIBSODIUM_ROOT}/include"
        REQUIRED
    )
    find_library(POTREBY_LIBSODIUM_LIBRARY
        NAMES sodium libsodium
        HINTS "${POTREBY_LIBSODIUM_ROOT}/lib"
              "${POTREBY_LIBSODIUM_ROOT}/lib64"
        REQUIRED
    )
    target_include_directories(potreby-replay-signature PRIVATE
        "${POTREBY_LIBSODIUM_INCLUDE_DIR}")
    target_compile_definitions(potreby-replay-signature PRIVATE
        POTREBY_HAS_LIBSODIUM=1)
    target_link_libraries(potreby-replay-signature PUBLIC
        "${POTREBY_LIBSODIUM_LIBRARY}")
else()
    target_compile_definitions(potreby-replay-signature PRIVATE
        POTREBY_HAS_LIBSODIUM=0)
endif()

target_link_libraries(${POTREBY_APP_TARGET} PRIVATE potreby-replay-signature)

if(POTREBY_ENABLE_AUTHORED_ANIMATIONS)
    if(WIN32)
        # The native GDI+ host uses the same generated AnimationCatalog and
        # SpriteFrame contract as X11, with its own platform image adapter.
        target_sources(Potreby PRIVATE "${POTREBY_SOURCE_DIR}/fighter_animation.cpp")
    endif()

    set(POTREBY_AUTHORED_ANIMATION_SOURCE_ROOT
        "${POTREBY_ASSET_DIR}/animation-source"
        CACHE PATH "Root of licensed fighter/clip/right|left PNG sequences")
    set(POTREBY_AUTHORED_ANIMATION_ATLAS_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/authored-animation-atlases")
    set(POTREBY_AUTHORED_ANIMATION_GENERATED_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/generated")
    set(POTREBY_AUTHORED_ANIMATION_CPP
        "${POTREBY_AUTHORED_ANIMATION_GENERATED_DIR}/authored_animation_content.cpp")
    set(POTREBY_AUTHORED_ANIMATION_PAGE_LIST
        "${POTREBY_AUTHORED_ANIMATION_ATLAS_DIR}/atlas-pages.txt")
    set(POTREBY_AUTHORED_ANIMATION_MANIFEST
        "${POTREBY_AUTHORED_ANIMATION_ATLAS_DIR}/sprite-forge-build.v1.json")

    file(GLOB_RECURSE POTREBY_AUTHORED_ANIMATION_INPUTS CONFIGURE_DEPENDS
        "${POTREBY_AUTHORED_ANIMATION_SOURCE_ROOT}/*.png"
        "${POTREBY_AUTHORED_ANIMATION_SOURCE_ROOT}/clip.json")

    add_custom_command(
        OUTPUT
            "${POTREBY_AUTHORED_ANIMATION_CPP}"
            "${POTREBY_AUTHORED_ANIMATION_PAGE_LIST}"
            "${POTREBY_AUTHORED_ANIMATION_MANIFEST}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "${POTREBY_AUTHORED_ANIMATION_ATLAS_DIR}"
            "${POTREBY_AUTHORED_ANIMATION_GENERATED_DIR}"
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/sprite_forge.py"
            --source-root "${POTREBY_AUTHORED_ANIMATION_SOURCE_ROOT}"
            --roster "${POTREBY_ASSET_DIR}/fighter_roster_30.json"
            --contract "${POTREBY_ASSET_DIR}/fighter_animation_manifest.json"
            --output-dir "${POTREBY_AUTHORED_ANIMATION_ATLAS_DIR}"
            --generated-cpp "${POTREBY_AUTHORED_ANIMATION_CPP}"
            --page-list "${POTREBY_AUTHORED_ANIMATION_PAGE_LIST}"
        DEPENDS
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/sprite_forge.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/tools/build_directional_fighter_atlases.py"
            "${POTREBY_ASSET_DIR}/fighter_roster_30.json"
            "${POTREBY_ASSET_DIR}/fighter_animation_manifest.json"
            ${POTREBY_AUTHORED_ANIMATION_INPUTS}
        VERBATIM
        COMMENT "Forge authored sprite atlases and AnimationPlayer catalog bindings"
    )
    add_custom_target(potreby-authored-animation-assets DEPENDS
        "${POTREBY_AUTHORED_ANIMATION_CPP}"
        "${POTREBY_AUTHORED_ANIMATION_PAGE_LIST}"
        "${POTREBY_AUTHORED_ANIMATION_MANIFEST}")
    add_dependencies(${POTREBY_APP_TARGET} potreby-authored-animation-assets)
    target_sources(${POTREBY_APP_TARGET} PRIVATE
        "${POTREBY_AUTHORED_ANIMATION_CPP}")
    target_compile_definitions(${POTREBY_APP_TARGET} PRIVATE
        POTREBY_ENABLE_AUTHORED_ANIMATIONS=1
        POTREBY_AUTHORED_ANIMATION_PAGE_LIST="${POTREBY_AUTHORED_ANIMATION_PAGE_LIST}")
    install(DIRECTORY "${POTREBY_AUTHORED_ANIMATION_ATLAS_DIR}/"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/potreby/assets/fighters/authored-atlases")
    if(WIN32)
        add_custom_command(TARGET Potreby POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:Potreby>/assets/fighters/authored-atlases"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${POTREBY_AUTHORED_ANIMATION_ATLAS_DIR}"
                "$<TARGET_FILE_DIR:Potreby>/assets/fighters/authored-atlases"
            VERBATIM
            COMMENT "Copy authored animation atlas pages beside the Windows executable"
        )
    endif()
endif()

if(POTREBY_BUILD_SDL3_HOST_PROBE)
    find_package(SDL3 CONFIG REQUIRED)
    add_executable(potreby-sdl3-host-probe
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/sdl3_host_probe.cpp")
    target_compile_features(potreby-sdl3-host-probe PRIVATE cxx_std_20)
    target_link_libraries(potreby-sdl3-host-probe PRIVATE SDL3::SDL3)
    potreby_enable_warnings(potreby-sdl3-host-probe)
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

# Combat owner sources are shared by the application and deterministic native tests.
if(BUILD_TESTING)
    add_executable(potreby.audio-runtime-tests
        "${POTREBY_TEST_DIR}/audio_runtime_tests.cpp"
        "${POTREBY_SOURCE_DIR}/audio_runtime.cpp")
    target_include_directories(potreby.audio-runtime-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.audio-runtime-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.audio-runtime-tests)
    add_test(NAME potreby.audio-runtime COMMAND potreby.audio-runtime-tests)

    add_executable(potreby.combat-director-tests
        "${POTREBY_TEST_DIR}/combat_director_tests.cpp"
        "${POTREBY_SOURCE_DIR}/combat_director.cpp")
    target_include_directories(potreby.combat-director-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.combat-director-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.combat-director-tests)
    add_test(NAME potreby.combat-director COMMAND potreby.combat-director-tests)

    add_executable(potreby.combat-systems-tests
        "${POTREBY_TEST_DIR}/combat_systems_tests.cpp"
        "${POTREBY_SOURCE_DIR}/combat_systems.cpp")
    target_include_directories(potreby.combat-systems-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.combat-systems-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.combat-systems-tests)
    add_test(NAME potreby.combat-systems COMMAND potreby.combat-systems-tests)

    add_executable(potreby.procedural-combat-tests
        "${POTREBY_TEST_DIR}/procedural_combat_tests.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat_authoring.cpp"
        "${POTREBY_SOURCE_DIR}/combat_director.cpp"
        "${POTREBY_SOURCE_DIR}/combat_systems.cpp")
    target_include_directories(potreby.procedural-combat-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.procedural-combat-tests)
    add_test(NAME potreby.procedural-combat COMMAND potreby.procedural-combat-tests)

    add_executable(potreby.match-series-tests
        "${POTREBY_TEST_DIR}/match_series_tests.cpp"
        "${POTREBY_SOURCE_DIR}/match_series.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat.cpp"
        "${POTREBY_SOURCE_DIR}/procedural_combat_authoring.cpp"
        "${POTREBY_SOURCE_DIR}/combat_director.cpp"
        "${POTREBY_SOURCE_DIR}/combat_systems.cpp")
    target_include_directories(potreby.match-series-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.match-series-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.match-series-tests)
    add_test(NAME potreby.match-series COMMAND potreby.match-series-tests)

    add_test(NAME potreby.sprite-forge
        COMMAND "${Python3_EXECUTABLE}" "${POTREBY_TEST_DIR}/test_sprite_forge.py")

    add_executable(potreby.fighter-animation-tests "${POTREBY_TEST_DIR}/fighter_animation_tests.cpp" "${POTREBY_SOURCE_DIR}/fighter_animation.cpp")
    target_include_directories(potreby.fighter-animation-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.fighter-animation-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.fighter-animation-tests)
    add_test(NAME potreby.fighter-animation COMMAND potreby.fighter-animation-tests)

    add_executable(potreby.arcade-fx-tests "${POTREBY_TEST_DIR}/arcade_fx_tests.cpp" "${POTREBY_SOURCE_DIR}/arcade_fx.cpp")
    target_include_directories(potreby.arcade-fx-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.arcade-fx-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.arcade-fx-tests)
    add_test(NAME potreby.arcade-fx COMMAND potreby.arcade-fx-tests)

    add_executable(potreby.fighter-motion-tests "${POTREBY_TEST_DIR}/fighter_motion_tests.cpp" "${POTREBY_SOURCE_DIR}/fighter_motion.cpp")
    target_include_directories(potreby.fighter-motion-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.fighter-motion-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.fighter-motion-tests)
    add_test(NAME potreby.fighter-motion COMMAND potreby.fighter-motion-tests)

    add_executable(potreby.arcade-presentation-tests
        "${POTREBY_TEST_DIR}/arcade_presentation_tests.cpp"
        "${POTREBY_SOURCE_DIR}/arcade_presentation.cpp")
    target_include_directories(potreby.arcade-presentation-tests PRIVATE "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.arcade-presentation-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.arcade-presentation-tests)
    add_test(NAME potreby.arcade-presentation COMMAND potreby.arcade-presentation-tests)

    add_test(NAME potreby.self-test COMMAND ${POTREBY_APP_TARGET} --self-test)

    add_executable(potreby.native-game-input-tests
        "${POTREBY_TEST_DIR}/native_game_input_tests.cpp")
    target_include_directories(potreby.native-game-input-tests PRIVATE
        "${POTREBY_SOURCE_DIR}")
    target_compile_features(potreby.native-game-input-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.native-game-input-tests)
    add_test(NAME potreby.native-game-input COMMAND potreby.native-game-input-tests)

    add_executable(potreby.native-policy-tests
        "${POTREBY_TEST_DIR}/native_policy_tests.cpp")
    target_link_libraries(potreby.native-policy-tests PRIVATE potreby-native-policy)
    target_compile_features(potreby.native-policy-tests PRIVATE cxx_std_20)
    potreby_enable_warnings(potreby.native-policy-tests)
    add_test(NAME potreby.native-policy COMMAND potreby.native-policy-tests)

    add_executable(potreby.replay-signature-tests
        "${POTREBY_TEST_DIR}/replay_signature_tests.cpp")
    target_link_libraries(potreby.replay-signature-tests PRIVATE potreby-replay-signature)
    target_compile_features(potreby.replay-signature-tests PRIVATE cxx_std_20)
    if(POTREBY_ENABLE_REPLAY_SIGNATURES)
        target_compile_definitions(potreby.replay-signature-tests PRIVATE
            POTREBY_HAS_LIBSODIUM=1)
    else()
        target_compile_definitions(potreby.replay-signature-tests PRIVATE
            POTREBY_HAS_LIBSODIUM=0)
    endif()
    potreby_enable_warnings(potreby.replay-signature-tests)
    add_test(NAME potreby.replay-signature COMMAND potreby.replay-signature-tests)

    if(WIN32)
        # Keep the Windows GUI's MessageBox-based help/version paths out of headless CI.
    else()
        add_test(NAME potreby.cli-help COMMAND ${POTREBY_APP_TARGET} --help)
        add_test(NAME potreby.cli-version COMMAND ${POTREBY_APP_TARGET} --version)

        # The historical ffplay process tests were removed with the retired audio test harness.
        # Keep platform-independent combat and presentation checks as the active acceptance suite.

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
    add_test(NAME potreby.audio-preparation-unit COMMAND "${Python3_EXECUTABLE}" "${POTREBY_TEST_DIR}/test_prepare_potreby_audio.py")
    add_test(NAME potreby.audio-manifest COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_audio_manifest.py" --manifest "${CMAKE_CURRENT_SOURCE_DIR}/data/audio-runtime.v1.json")
    add_test(NAME potreby.tactical-plan-ui COMMAND "${Python3_EXECUTABLE}" "${POTREBY_TEST_DIR}/test_tactical_plan_ui.py")

    # Reaper is an optional contract/conformance runtime, not a native game dependency.
    # When installed, CTest exercises the Stage Omega source and public API facade.
    find_program(POTREBY_REAPER_EXECUTABLE NAMES reaper)
    if(POTREBY_REAPER_EXECUTABLE)
        add_test(NAME potreby.reaper-stage-omega
            COMMAND "${POTREBY_REAPER_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/reaper/tests/test_stage_omega.rpr")
        add_test(NAME potreby.reaper-public-api
            COMMAND "${POTREBY_REAPER_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/reaper/tests/test_public_api.rpr")
    endif()
endif()
