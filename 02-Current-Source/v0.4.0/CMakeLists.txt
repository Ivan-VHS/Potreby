cmake_minimum_required(VERSION 3.20)
include(GNUInstallDirs)

include(CTest)

option(POTREBY_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer for native targets"
    OFF)

if(POTREBY_ENABLE_SANITIZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        message(FATAL_ERROR
            "POTREBY_ENABLE_SANITIZERS requires a GCC- or Clang-compatible compiler")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

find_package(X11 REQUIRED)
find_package(PNG REQUIRED)
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)

add_executable(potreby source/main.cpp source/procedural_combat.cpp)
target_compile_features(potreby PRIVATE cxx_std_20)
target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/../../source/combat)
target_link_libraries(potreby PRIVATE ${X11_LIBRARIES} PNG::PNG potreby_combat potreby_live_audio)
target_compile_definitions(potreby PRIVATE
    POTREBY_VERSION="${PROJECT_VERSION}"
    POTREBY_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters")
set_target_properties(potreby PROPERTIES
    CXX_EXTENSIONS OFF)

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
        source/procedural_combat.cpp)
    target_include_directories(potreby.procedural-combat-tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/source)
    target_compile_features(potreby.procedural-combat-tests PRIVATE cxx_std_20)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(potreby.procedural-combat-tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
    add_test(NAME potreby.procedural-combat
        COMMAND potreby.procedural-combat-tests)
endif()

install(TARGETS potreby RUNTIME DESTINATION bin)
# Historical image/media assets are deliberately not redistributed in the
# runtime archive until their individual rights have been audited.
install(FILES "${CMAKE_SOURCE_DIR}/README.md"
              "${CMAKE_SOURCE_DIR}/LICENSE"
        DESTINATION share/doc/potreby)
