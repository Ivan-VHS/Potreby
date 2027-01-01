cmake_minimum_required(VERSION 3.21)
project(PotrebyDakSessionConsumer LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

include(CTest)

add_library(potreby_dak_session STATIC
    src/dak_session.c
    include/potreby/dak_session.h
)
target_include_directories(potreby_dak_session PUBLIC include)

if(MSVC)
    target_compile_options(potreby_dak_session PRIVATE /W4 /sdl)
else()
    target_compile_options(potreby_dak_session PRIVATE
        -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
    )
endif()

if(BUILD_TESTING)
    add_executable(potreby_dak_session_tests tests/test_dak_session.c)
    target_link_libraries(potreby_dak_session_tests PRIVATE potreby_dak_session)
    if(MSVC)
        target_compile_options(potreby_dak_session_tests PRIVATE /W4 /sdl /UNDEBUG)
    else()
        target_compile_options(potreby_dak_session_tests PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -UNDEBUG
        )
    endif()
    add_test(NAME potreby-dak-session-contract COMMAND potreby_dak_session_tests)
endif()
