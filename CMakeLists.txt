cmake_minimum_required(VERSION 3.20)

project(Potreby VERSION 0.4.0 LANGUAGES CXX)

include(CTest)

option(POTREBY_BUILD_REFERENCE_CORE
       "Build the deterministic reference combat library and acceptance tests" ON)
option(POTREBY_BUILD_TOOLS
       "Build replay verification/export and headless tournament tools" ON)

# Exactly one default product target: the native tactical fighting game.
add_subdirectory(02-Current-Source/v0.4.0)

# Python quality gates are optional for local native-only builds, but CI and
# release workflows install Python and therefore execute every registered gate.
if(BUILD_TESTING AND NOT WIN32)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        set(POTREBY_PYTHON_TESTS
            "release-quality|tests|test_release_quality.py"
            "release-artifact-verifier|tools|test_verify_release.py"
            "ecosystem-calibration|tools|test_ecosystem_calibration.py"
            "repository-audit|tools|test_repository_audit.py"
        )
        foreach(test_spec IN LISTS POTREBY_PYTHON_TESTS)
            string(REPLACE "|" ";" test_parts "${test_spec}")
            list(GET test_parts 0 test_name)
            list(GET test_parts 1 test_directory)
            list(GET test_parts 2 test_pattern)
            add_test(
                NAME "potreby.${test_name}"
                COMMAND "${Python3_EXECUTABLE}" -m unittest discover
                        -s "${test_directory}" -p "${test_pattern}" -v
            )
            set_tests_properties("potreby.${test_name}" PROPERTIES
                WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
                TIMEOUT 60
            )
        endforeach()
    endif()
endif()

# CPack installs only the active native game; reference tools stay development-only.
set(CPACK_PACKAGE_NAME "Potreby")
set(CPACK_PACKAGE_VENDOR "Ivan-VHS")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Potreby native tactical fighting game")
if(WIN32)
    set(POTREBY_PACKAGE_ARCH "x64")
    set(CPACK_GENERATOR "ZIP")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|amd64|AMD64)$")
    set(POTREBY_PACKAGE_ARCH "x86_64")
    set(CPACK_GENERATOR "TGZ")
else()
    set(POTREBY_PACKAGE_ARCH "${CMAKE_SYSTEM_PROCESSOR}")
    set(CPACK_GENERATOR "TGZ")
endif()
set(CPACK_PACKAGE_FILE_NAME "Potreby-${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${POTREBY_PACKAGE_ARCH}")
# Keep the package layout compatible with the installer: bin/ and share/ at
# the archive root, without CPack's default top-level wrapper directory.
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY FALSE)
set(CPACK_PACKAGING_INSTALL_PREFIX "/")
if(WIN32)
    # Keep the Windows ZIP beside the configured build tree for CI upload.
    set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}")
endif()
include(CPack)
