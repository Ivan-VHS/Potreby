cmake_minimum_required(VERSION 3.20)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(Potreby VERSION 0.5.0 LANGUAGES CXX)

include(CTest)

# Keep the native warning policy available to every target in the active game source.
function(potreby_enable_warnings target)
    if(NOT TARGET ${target})
        message(FATAL_ERROR "potreby_enable_warnings: unknown target '${target}'")
    endif()

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /EHsc /utf-8)
    elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wno-sign-conversion)
    endif()
endfunction()

# One product, one configured native source tree. Historical snapshots and
# integration archives remain data; they are not alternate application roots.
add_subdirectory(src/02-Current-Source/v0.4.0)
