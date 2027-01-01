cmake_minimum_required(VERSION 3.20)

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(Potreby VERSION 0.5.0 LANGUAGES CXX)

include(CTest)

# Keep warning policy in one place for every native target.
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

# The canonical native game source lives outside scripts/.
get_filename_component(POTREBY_REPOSITORY_ROOT "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(POTREBY_REPOSITORY_ROOT "${POTREBY_REPOSITORY_ROOT}" CACHE PATH "Potreby repository root")
add_subdirectory("${POTREBY_REPOSITORY_ROOT}/src/02-Current-Source/v0.4.0" "${CMAKE_BINARY_DIR}/current-source")

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    # The generic repository gates are shared. ELF/TGZ release and installer
    # checks are Linux package contracts; Windows has its own PE/ZIP verification
    # step in the Windows workflow.
    set(POTREBY_PYTHON_TESTS
        "ecosystem-calibration|tools|test_ecosystem_calibration.py"
        "repository-audit|tools|test_repository_audit.py"
    )
    if(NOT WIN32)
        list(APPEND POTREBY_PYTHON_TESTS
            "release-quality|tests|test_release_quality.py"
            "release-artifact-verifier|tools|test_verify_release.py"
            "installer|tests|test_install_potreby.py"
        )
    endif()
    foreach(test_spec IN LISTS POTREBY_PYTHON_TESTS)
        string(REPLACE "|" ";" test_parts "${test_spec}")
        list(GET test_parts 0 test_name)
        list(GET test_parts 1 test_directory)
        list(GET test_parts 2 test_pattern)
        add_test(NAME "potreby.${test_name}"
            COMMAND "${Python3_EXECUTABLE}" -m unittest discover
                -s "${test_directory}" -p "${test_pattern}" -v)
        set_tests_properties("potreby.${test_name}" PROPERTIES
            WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
            TIMEOUT 120)
    endforeach()
endif()
set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Potreby native 2D arcade fighting game")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)

if(WIN32)
    set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-Windows-x86_64")
    set(CPACK_GENERATOR "ZIP")
    set(CPACK_PACKAGING_INSTALL_PREFIX ".")
else()
    if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
        set(POTREBY_PACKAGE_ARCH "x86_64")
    else()
        set(POTREBY_PACKAGE_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${POTREBY_PACKAGE_ARCH}")
    set(CPACK_GENERATOR "TGZ")
    set(CPACK_PACKAGING_INSTALL_PREFIX "/")
endif()

include(CPack)
