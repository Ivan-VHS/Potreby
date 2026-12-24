cmake_minimum_required(VERSION 3.20)

project(Potreby
    VERSION 0.3.0
    DESCRIPTION "Deterministic fighting game core for Duck"
    LANGUAGES CXX
)

option(POTREBY_BUILD_TESTS "Build Potreby tests" ON)
option(POTREBY_BUILD_DEMO "Build the command-line combat demo" ON)
option(POTREBY_BUILD_TOOLS "Build developer tools" ON)

add_library(potreby_core
    src/audio.cpp
    src/combat_simulation.cpp
    src/presentation.cpp
    src/replay.cpp
)
add_library(Potreby::Core ALIAS potreby_core)

target_include_directories(potreby_core
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(potreby_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(potreby_core PRIVATE /W4 /permissive- /EHsc)
else()
    target_compile_options(potreby_core PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(POTREBY_BUILD_DEMO)
    add_executable(potreby_demo src/main.cpp)
    target_link_libraries(potreby_demo PRIVATE Potreby::Core)
endif()

add_executable(potreby_replay_smoke src/replay_smoke.cpp)
target_link_libraries(potreby_replay_smoke PRIVATE Potreby::Core)

if(POTREBY_BUILD_TOOLS)
    add_executable(potreby_replay_diff tools/replay_diff.cpp)
    target_link_libraries(potreby_replay_diff PRIVATE Potreby::Core)
endif()

if(POTREBY_BUILD_TESTS)
    enable_testing()
    add_executable(potreby_combat_tests tests/combat_tests.cpp)
    target_link_libraries(potreby_combat_tests PRIVATE Potreby::Core)
    add_test(NAME potreby_combat_tests COMMAND potreby_combat_tests)

    add_executable(potreby_runtime_tests tests/runtime_tests.cpp)
    target_link_libraries(potreby_runtime_tests PRIVATE Potreby::Core)
    add_test(NAME potreby_runtime_tests COMMAND potreby_runtime_tests)

    set(POTREBY_SMOKE_REPLAY "${CMAKE_CURRENT_BINARY_DIR}/potreby-ci-smoke.rply")
    add_test(NAME potreby_replay_smoke
        COMMAND $<TARGET_FILE:potreby_replay_smoke> "${POTREBY_SMOKE_REPLAY}")
    if(POTREBY_BUILD_TOOLS)
        add_test(NAME potreby_replay_diff_smoke
            COMMAND $<TARGET_FILE:potreby_replay_diff> "${POTREBY_SMOKE_REPLAY}" "${POTREBY_SMOKE_REPLAY}")
        set_tests_properties(potreby_replay_diff_smoke PROPERTIES DEPENDS potreby_replay_smoke)
    endif()

    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(
            NAME potreby_asset_validation
            COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/validate_assets.py
                --sprite-manifest ${CMAKE_CURRENT_SOURCE_DIR}/Manifests/sprite-atlas-manifest.v1.json
                --audio-manifest ${CMAKE_CURRENT_SOURCE_DIR}/Manifests/audio-source-library.v1.json
                --layer-manifest ${CMAKE_CURRENT_SOURCE_DIR}/Manifests/presentation-layers.v1.json
                --moveset ${CMAKE_CURRENT_SOURCE_DIR}/Manifests/default-moveset.v1.json
                --asset-root ${CMAKE_CURRENT_SOURCE_DIR}
        )
    endif()
endif()

include(GNUInstallDirs)
install(TARGETS potreby_core
    EXPORT PotrebyTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
if(POTREBY_BUILD_DEMO)
    install(TARGETS potreby_demo RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES README.md LICENSE DESTINATION .)
install(DIRECTORY docs Manifests DESTINATION share/potreby)

set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION ${PROJECT_VERSION})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Deterministic Potreby combat runtime")
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}")
include(CPack)
