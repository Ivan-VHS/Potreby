cmake_minimum_required(VERSION 3.20)
project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)
find_package(X11 REQUIRED)
find_package(PNG REQUIRED)

add_executable(potreby source/main.cpp)
target_compile_features(potreby PRIVATE cxx_std_20)
target_include_directories(potreby PRIVATE ${X11_INCLUDE_DIR})
target_link_libraries(potreby PRIVATE ${X11_LIBRARIES} PNG::PNG)
target_compile_definitions(potreby PRIVATE
    POTREBY_VERSION="${PROJECT_VERSION}"
    POTREBY_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/fighters")

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
endif()

set(POTREBY_RUNTIME_DIR "${CMAKE_CURRENT_SOURCE_DIR}/release/bin")
set_target_properties(potreby PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${POTREBY_RUNTIME_DIR}")

# Offline WAV synthesis remains a separate developer executable.
add_executable(potreby_wav_synth tools/potreby_wav_synth.cpp)
target_compile_features(potreby_wav_synth PRIVATE cxx_std_20)
if(MSVC)
    target_compile_options(potreby_wav_synth PRIVATE /W4 /permissive-)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(potreby_wav_synth PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_test(NAME potreby.self-test COMMAND potreby --self-test)
    add_test(NAME potreby.cli-help COMMAND potreby --help)
    add_test(NAME potreby.cli-version COMMAND potreby --version)
    add_test(NAME potreby.wav-synth-self-test COMMAND potreby_wav_synth --self-test)
endif()

install(TARGETS potreby RUNTIME DESTINATION bin)
install(TARGETS potreby_wav_synth RUNTIME DESTINATION libexec/potreby/tools)
install(FILES assets/fighters/fighters_atlas.png DESTINATION share/potreby/fighters)
install(FILES data/fighters.v1.json data/arenas.v1.json DESTINATION share/potreby/data)
