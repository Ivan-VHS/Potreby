cmake_minimum_required(VERSION 3.20)
project(PotrebyWindows VERSION 0.4.0 LANGUAGES CXX)

include(CTest)

# Standalone Win32 host over the canonical C++20 combat and motion modules.
# This deliberately avoids pulling the Linux/X11 presentation dependencies.
get_filename_component(POTREBY_V040_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)

add_executable(potreby-windows WIN32
    main_win32.cpp
    "${POTREBY_V040_ROOT}/source/procedural_combat.cpp"
    "${POTREBY_V040_ROOT}/source/fighter_motion.cpp"
)
target_include_directories(potreby-windows PRIVATE "${POTREBY_V040_ROOT}/source")
target_compile_features(potreby-windows PRIVATE cxx_std_20)
target_compile_definitions(potreby-windows PRIVATE UNICODE _UNICODE)
target_link_libraries(potreby-windows PRIVATE user32 gdi32)
set_target_properties(potreby-windows PROPERTIES
    OUTPUT_NAME "Potreby"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(MSVC)
    target_compile_options(potreby-windows PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(potreby-windows PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

if(BUILD_TESTING)
    add_executable(potreby-procedural-tests
        "${POTREBY_V040_ROOT}/tests/procedural_combat_tests.cpp"
        "${POTREBY_V040_ROOT}/source/procedural_combat.cpp"
    )
    target_include_directories(potreby-procedural-tests PRIVATE "${POTREBY_V040_ROOT}/source")
    target_compile_features(potreby-procedural-tests PRIVATE cxx_std_20)

    add_executable(potreby-motion-tests
        "${POTREBY_V040_ROOT}/tests/fighter_motion_tests.cpp"
        "${POTREBY_V040_ROOT}/source/fighter_motion.cpp"
    )
    target_include_directories(potreby-motion-tests PRIVATE "${POTREBY_V040_ROOT}/source")
    target_compile_features(potreby-motion-tests PRIVATE cxx_std_20)

    add_executable(potreby-match-series-tests tests/match_series_tests.cpp)
    target_include_directories(potreby-match-series-tests PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
    target_compile_features(potreby-match-series-tests PRIVATE cxx_std_20)

    add_executable(potreby-round-plan-tests tests/round_plan_tests.cpp)
    target_include_directories(potreby-round-plan-tests PRIVATE
        "${CMAKE_CURRENT_LIST_DIR}"
        "${POTREBY_V040_ROOT}/source"
    )
    target_compile_features(potreby-round-plan-tests PRIVATE cxx_std_20)

    if(MSVC)
        foreach(target potreby-procedural-tests potreby-motion-tests potreby-match-series-tests potreby-round-plan-tests)
            target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
        endforeach()
    else()
        foreach(target potreby-procedural-tests potreby-motion-tests potreby-match-series-tests potreby-round-plan-tests)
            target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
        endforeach()
    endif()

    add_test(NAME potreby.procedural-combat COMMAND potreby-procedural-tests)
    add_test(NAME potreby.fighter-motion COMMAND potreby-motion-tests)
    add_test(NAME potreby.match-series COMMAND potreby-match-series-tests)
    add_test(NAME potreby.round-plan COMMAND potreby-round-plan-tests)
endif()

install(TARGETS potreby-windows RUNTIME DESTINATION .)
install(FILES README.md DESTINATION docs)
